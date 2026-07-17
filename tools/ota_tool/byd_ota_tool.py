#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
BYD 拾音氛围灯 OTA 升级工具
============================
模拟 BYD 车机端 OTA 流程，通过 BLE 对设备进行固件升级。

协议：BYD SICAR OTA V2.1（FE FE 帧格式）
传输：BLE GATT OTA Service (0x3004)
  - CHAR1 (0x200C): Write — Host→设备
  - CHAR2 (0x200D): Notify — 设备→Host

Usage:
  python byd_ota_tool.py
"""

import asyncio, struct, sys, os, time, threading, json, math
from pathlib import Path
import webview
import logging

logging.basicConfig(filename='byd_ota_debug.log', level=logging.DEBUG,
                    format='%(asctime)s %(message)s', force=True)
dbg = logging.getLogger('byd_ota')

# BLE
from bleak import BleakClient, BleakScanner

# ============================================================
# BYD OTA Protocol Constants
# ============================================================
BYD_HDR = bytes([0xFE, 0xFE])
BYD_PROTO_VER = 0x01
BYD_FRAME_OVERHEAD = 8  # hdr(2) + ver(1) + msg(1) + crc(2) + len(2)
BYD_DATA_META_LEN = 6   # frame_no(2) + addr(4)

# Message codes
BYD_MSG_START  = 0x11
BYD_MSG_DATA   = 0x12
BYD_MSG_REPORT = 0x13

# Result codes
RESULT_CODES = {
    0x00: "OK",
    0x01: "设备忙",
    0x02: "信号弱",
    0x03: "已是最新版本",
    0x04: "电量低",
    0x05: "超时",
    0x06: "整包CRC校验失败",
    0x07: "包格式不支持",
    0x08: "包类型不匹配",
    0x09: "内存不足",
    0x0A: "安装失败",
    0x0B: "帧CRC校验错误",
    0x0C: "帧过大",
    0x0D: "CRC字节不足",
    0x0F: "OTA已在进行中",
    0x10: "远端断开",
    0x11: "远端电量低",
    0x12: "数据/长度无效",
    0x13: "身份不匹配",
    0x7F: "设备内部错误",
    0x80: "Session未就绪",
}

# BLE UUIDs
UUID_BASE = "-427d-ee7d-6974-7dc1fa381c06"
OTA_CHAR1_WRITE  = f"0000200c{UUID_BASE}"  # Host → 设备
OTA_CHAR2_NOTIFY = f"0000200d{UUID_BASE}"  # 设备 → Host
OTA_CHAR3_CAP    = f"0000200f{UUID_BASE}"  # OTA Capability (Read)
OTA_CHAR4_STATUS = f"00002013{UUID_BASE}"  # OTA Status (Read)
OTA_CHAR5_PART   = f"00002010{UUID_BASE}"  # Current Partition (Read)

# OTA parameters
IMAGE_SIZE = 120 * 1024  # 120KB
STREAM_SKIP_BYTES = 0x4000  # 跳过 bin 文件前 16KB
MAX_DATA_CHUNK = 495  # 509 - 8 - 6
DEFAULT_CHUNK_SIZE = 244  # BLE 5.x DLE 默认 MTU-3

# ============================================================
# CRC16-CCITT (与固件一致: poly=0x1021, init=0x0000)
# ============================================================
def _build_crc16_table():
    table = []
    for i in range(256):
        crc = i << 8
        for _ in range(8):
            if crc & 0x8000:
                crc = (crc << 1) ^ 0x1021
            else:
                crc <<= 1
            crc &= 0xFFFF
        table.append(crc)
    return table

CRC16_TABLE = _build_crc16_table()

def frame_crc16(data: bytes) -> int:
    """帧级 CRC16: 计算时 [4][5] 置零"""
    crc = 0x0000
    for i, b in enumerate(data):
        if i == 4 or i == 5:
            b = 0
        crc = ((crc >> 8) & 0xFF) ^ CRC16_TABLE[(crc ^ b) & 0xFF]
    return crc & 0xFFFF

def pkg_crc16(data: bytes, init: int = 0x0000) -> int:
    """包级 CRC16: 累积计算"""
    crc = init
    for b in data:
        crc = ((crc >> 8) & 0xFF) ^ CRC16_TABLE[(crc ^ b) & 0xFF]
    return crc & 0xFFFF

def put_be16(val: int) -> bytes:
    return struct.pack('>H', val & 0xFFFF)

def get_be16(data: bytes) -> int:
    return struct.unpack('>H', data)[0]

# ============================================================
# Frame Builder
# ============================================================
def build_frame(msg: int, payload: bytes) -> bytes:
    """构建 BYD OTA 帧: FE FE + ver + msg + CRC16 + len + payload"""
    length = len(payload)
    # 构建帧（CRC 字段先填零）
    frm = bytearray(BYD_FRAME_OVERHEAD + length)
    frm[0] = 0xFE
    frm[1] = 0xFE
    frm[2] = BYD_PROTO_VER
    frm[3] = msg
    frm[4] = 0  # CRC high (placeholder)
    frm[5] = 0  # CRC low (placeholder)
    frm[6] = (length >> 8) & 0xFF
    frm[7] = length & 0xFF
    frm[8:8+length] = payload
    # 计算 CRC
    crc = frame_crc16(bytes(frm))
    frm[4] = (crc >> 8) & 0xFF
    frm[5] = crc & 0xFF
    return bytes(frm)

def build_start_payload(version: str, chunk_size: int, total_frames: int, pkg_crc: int) -> bytes:
    """构建 START 命令 payload: ver[16] + chunk[2] + total_frames[2] + pkg_crc[2]"""
    ver_bytes = version.encode('ascii')[:16].ljust(16, b'\x00')
    return ver_bytes + put_be16(chunk_size) + put_be16(total_frames) + put_be16(pkg_crc)

def build_data_payload(frame_no: int, data: bytes) -> bytes:
    """构建 DATA 命令 payload: frame_no[2] + addr[4] + data[N]"""
    return put_be16(frame_no) + b'\x00\x00\x00\x00' + data

def build_report_payload() -> bytes:
    """构建 REPORT 命令 payload: 1 字节占位"""
    return b'\x00'

# ============================================================
# OTA Engine
# ============================================================
class OtaEngine:
    def __init__(self):
        self.client = None
        self.loop = None
        self.connected = False
        self.device_name = ""
        self.notify_data = None
        self.notify_event = None
        self.progress_cb = None
        self.log_cb = None

    def _log(self, msg):
        dbg.info(msg)
        if self.log_cb:
            self.log_cb(msg)

    def _progress(self, pct, msg=""):
        if self.progress_cb:
            self.progress_cb(pct, msg)

    def _on_notify(self, sender, data):
        """OTA CHAR2 Notify 回调"""
        self._log(f"[OTA] ← Notify: {data.hex()}")
        self.notify_data = data
        if self.notify_event:
            self.notify_event.set()

    async def _send_only(self, frame: bytes):
        """发送一帧，不等应答（用于 REPORT 触发重启）"""
        self._log(f"[OTA] → Send: {frame[:8].hex()}... ({len(frame)} bytes)")
        await self.client.write_gatt_char(OTA_CHAR1_WRITE, frame, response=True)

    async def _send_and_wait(self, frame: bytes, timeout=10.0) -> bytes:
        """发送一帧并等待应答（先创建 event 再发帧，避免 notify 先于 event 到达）"""
        self.notify_event = asyncio.Event()
        self.notify_data = None
        self._log(f"[OTA] → Send: {frame[:8].hex()}... ({len(frame)} bytes)")
        await self.client.write_gatt_char(OTA_CHAR1_WRITE, frame, response=True)
        try:
            await asyncio.wait_for(self.notify_event.wait(), timeout)
            return self.notify_data
        except asyncio.TimeoutError:
            self._log("[OTA] ⚠ 等待应答超时")
            return None

    async def connect(self, addr: str) -> dict:
        """连接 BLE 设备"""
        self._log(f"[BLE] 连接 {addr}...")
        try:
            self.client = BleakClient(addr, disconnected_callback=self._on_disconnect)
            await self.client.connect(timeout=10)
            self.connected = True
            mtu = self.client.mtu_size
            self._log(f"[BLE] 已连接 MTU={mtu}")

            # 订阅 OTA CHAR2 Notify
            await self.client.start_notify(OTA_CHAR2_NOTIFY, self._on_notify)
            self._log("[BLE] 已订阅 OTA Notify")

            # 读取设备信息
            info = {}
            try:
                cap = await self.client.read_gatt_char(OTA_CHAR3_CAP)
                info['capability'] = cap[0]
            except: pass
            try:
                part = await self.client.read_gatt_char(OTA_CHAR5_PART)
                info['partition'] = part[0]
            except: pass
            try:
                status = await self.client.read_gatt_char(OTA_CHAR4_STATUS)
                info['ota_status'] = status[0]
            except: pass

            return {"ok": True, "mtu": mtu, "info": info}
        except Exception as e:
            self._log(f"[BLE] 连接失败: {e}")
            return {"ok": False, "error": str(e)}

    def _on_disconnect(self, client):
        self.connected = False
        self._log("[BLE] 断开连接")

    async def disconnect(self):
        if self.client and self.client.is_connected:
            await self.client.disconnect()
        self.connected = False

    async def ota_upgrade(self, bin_path: str, version: str = "1.0.0.0",
                          chunk_size: int = DEFAULT_CHUNK_SIZE) -> dict:
        """
        执行完整的 OTA 升级流程:
        1. 读取 bin 文件
        2. 计算包级 CRC
        3. 发送 START
        4. 逐帧发送 DATA
        5. 发送 REPORT 触发重启
        """
        if not self.connected:
            return {"ok": False, "error": "未连接"}

        # 1. 读取 bin 文件
        self._log(f"[OTA] 读取固件: {bin_path}")
        try:
            fw_data = Path(bin_path).read_bytes()
        except Exception as e:
            return {"ok": False, "error": f"读取文件失败: {e}"}

        fw_size = len(fw_data)
        self._log(f"[OTA] 固件大小: {fw_size} bytes ({fw_size/1024:.1f} KB)")

        # 2. 固件端有 stream skip 逻辑（自动跳过前 0x4000），工具侧直接发完整 bin
        effective_data = fw_data
        effective_size = len(effective_data)

        # 3. 分帧
        if chunk_size > MAX_DATA_CHUNK:
            chunk_size = MAX_DATA_CHUNK
        total_frames = math.ceil(effective_size / chunk_size)
        self._log(f"[OTA] 分帧: {total_frames} 帧, 每帧 {chunk_size} bytes")

        if total_frames > 512:
            return {"ok": False, "error": f"帧数太多 ({total_frames} > 512)"}

        # 4. 计算包级 CRC（必须和发送的 DATA payload 一致：补齐到 chunk_size）
        pkg_crc = 0x0000
        for i in range(total_frames):
            start = i * chunk_size
            end = min(start + chunk_size, effective_size)
            chunk = effective_data[start:end]
            # 发送时补齐到 chunk_size，CRC 也按补齐后计算
            if len(chunk) < chunk_size:
                chunk = chunk + b'\x00' * (chunk_size - len(chunk))
            pkg_crc = pkg_crc16(chunk, pkg_crc)
        self._log(f"[OTA] 包级 CRC16: 0x{pkg_crc:04X}")

        # 5. 发送 START
        self._progress(0, "发送 START...")
        start_payload = build_start_payload(version, chunk_size, total_frames, pkg_crc)
        start_frame = build_frame(BYD_MSG_START, start_payload)

        resp = await self._send_and_wait(start_frame, timeout=30)

        if resp is None:
            return {"ok": False, "error": "START 应答超时"}
        if len(resp) < 9:
            return {"ok": False, "error": f"START 应答太短: {resp.hex()}"}

        result_code = resp[8]
        result_msg = RESULT_CODES.get(result_code, f"未知(0x{result_code:02X})")
        self._log(f"[OTA] START 应答: 0x{result_code:02X} ({result_msg})")

        if result_code != 0x00:
            return {"ok": False, "error": f"START 失败: {result_msg} (0x{result_code:02X})"}

        # 6. 逐帧发送 DATA
        self._log("[OTA] 开始传输数据帧...")
        for i in range(total_frames):
            start = i * chunk_size
            end = min(start + chunk_size, effective_size)
            chunk = effective_data[start:end]
            # 补齐
            if len(chunk) < chunk_size:
                chunk = chunk + b'\x00' * (chunk_size - len(chunk))

            data_payload = build_data_payload(i, chunk)
            data_frame = build_frame(BYD_MSG_DATA, data_payload)

            resp = await self._send_and_wait(data_frame, timeout=5)

            if resp is None:
                return {"ok": False, "error": f"DATA frame#{i} 应答超时"}
            if len(resp) < 11:
                return {"ok": False, "error": f"DATA frame#{i} 应答太短"}

            rc = resp[8]
            ack_frame = get_be16(resp[9:11])
            rc_msg = RESULT_CODES.get(rc, f"未知(0x{rc:02X})")

            if rc != 0x00:
                self._log(f"[OTA] ✗ DATA frame#{i} 失败: {rc_msg} (0x{rc:02X})")
                return {"ok": False, "error": f"DATA frame#{i} 失败: {rc_msg}"}

            pct = int((i + 1) / total_frames * 100)
            self._progress(pct, f"传输中 {i+1}/{total_frames} ({pct}%)")
            if (i + 1) % 10 == 0 or i == total_frames - 1:
                self._log(f"[OTA] DATA frame#{i} OK (ack={ack_frame}) [{pct}%]")

        # 7. 发送 REPORT 触发重启
        self._progress(100, "传输完成，发送 REPORT...")
        self._log("[OTA] 所有帧传输完成，发送 REPORT 触发重启")

        report_frame = build_frame(BYD_MSG_REPORT, build_report_payload())
        await self._send_only(report_frame)

        # 设备收到 REPORT 后直接 reboot，不回复
        # 等待 BLE 断开（设备重启会导致断连）
        self._log("[OTA] 等待设备重启...")
        for _ in range(50):  # 最多等 5 秒
            if not self.client.is_connected:
                break
            await asyncio.sleep(0.1)

        if self.client.is_connected:
            self._log("[OTA] 设备未自动断开，可能 REPORT 未触发重启")
            return {"ok": True, "warning": "设备未自动断开，可能需要手动重启"}
        else:
            self._log("[OTA] ✓ 设备已断开，OTA 完成，等待设备重启...")
            self.connected = False
            return {"ok": True, "message": "OTA 完成，设备正在重启"}

# ============================================================
# Backend (pywebview API)
# ============================================================
class Backend:
    def __init__(self, window):
        self.window = window
        self.ota = OtaEngine()
        self.loop = None
        self._setup_callbacks()

    def _setup_callbacks(self):
        self.ota.log_cb = lambda msg: self._eval(f'addLog({json.dumps(msg)})')
        self.ota.progress_cb = lambda pct, msg: self._eval(
            f'updateProgress({pct}, {json.dumps(msg)})')

    def _eval(self, code):
        try:
            self.window.evaluate_js(code)
        except: pass

    def _run_async(self, coro):
        if self.loop:
            return asyncio.run_coroutine_threadsafe(coro, self.loop).result(timeout=120)
        return None

    def scan(self):
        """扫描 BLE 设备（异步，结果通过 JS 回调）"""
        async def _scan():
            try:
                self._eval('addLog("正在扫描...", "log-info")')
                devs = await BleakScanner.discover(timeout=8, return_adv=True)
                result = [{"name": d.name or "(无名)", "address": d.address,
                           "rssi": getattr(a, 'rssi', 0)} for d, a in devs.values()]
                result.sort(key=lambda x: x.get("rssi", 0), reverse=True)
                self._eval(f'onScanResult({json.dumps(result)})')
            except Exception as e:
                self._eval(f'onScanError({json.dumps(str(e))})')

        asyncio.run_coroutine_threadsafe(_scan(), self.loop)
        return {"ok": True}

    def connect(self, addr):
        """连接设备（异步）"""
        async def _connect():
            try:
                r = await self.ota.connect(addr)
                self._eval(f'onConnectResult({json.dumps(r)})')
            except Exception as e:
                self._eval(f'onConnectResult({json.dumps({"ok": False, "error": str(e)})})')
        asyncio.run_coroutine_threadsafe(_connect(), self.loop)
        return {"ok": True}

    def disconnect(self):
        """断开连接"""
        async def _disconnect():
            await self.ota.disconnect()
            self._eval('setConnStatus(false, "已断开")')
            self._eval('addLog("已断开", "log-info")')
        asyncio.run_coroutine_threadsafe(_disconnect(), self.loop)
        return {"ok": True}

    def start_ota(self, bin_path, version, chunk_size):
        """开始 OTA 升级（异步）"""
        try:
            chunk = int(chunk_size) if chunk_size else DEFAULT_CHUNK_SIZE
        except:
            chunk = DEFAULT_CHUNK_SIZE
        async def _ota():
            try:
                r = await self.ota.ota_upgrade(bin_path, version, chunk)
                self._eval(f'onOtaResult({json.dumps(r)})')
            except Exception as e:
                self._eval(f'onOtaResult({json.dumps({"ok": False, "error": str(e)})})')
        asyncio.run_coroutine_threadsafe(_ota(), self.loop)
        return {"ok": True}

    def select_file(self):
        """选择固件文件"""
        try:
            # Windows: 文件对话框可能被主窗口挡住
            self.window.minimize()
            import time; time.sleep(0.2)
            result = self.window.create_file_dialog(webview.OPEN_DIALOG)
            self.window.restore()
            if result and len(result) > 0:
                path = result[0]
                # 用 json.dumps 确保路径中反斜杠正确转义
                self._eval(f'addLog("选择文件: " + {json.dumps(path)}, "log-info")')
                return {"ok": True, "path": path}
            return {"ok": False, "error": "未选择文件"}
        except Exception as e:
            self.window.restore()
            self._eval(f'addLog("文件选择异常: {e}", "log-err")')
            return {"ok": False, "error": str(e)}

# ============================================================
# HTML UI
# ============================================================
HTML = """
<!DOCTYPE html>
<html>
<head>
<meta charset="utf-8">
<style>
* { margin: 0; padding: 0; box-sizing: border-box; }
body { font-family: 'Microsoft YaHei', sans-serif; background: #1a1a2e; color: #eee; padding: 20px; }
h1 { text-align: center; color: #4ade80; margin-bottom: 20px; font-size: 20px; }
.card { background: #16213e; border-radius: 12px; padding: 16px; margin-bottom: 16px; }
.card h2 { color: #4ade80; font-size: 14px; margin-bottom: 12px; }
.row { display: flex; gap: 8px; margin-bottom: 8px; align-items: center; }
.row label { min-width: 70px; font-size: 13px; color: #aaa; }
input, select { background: #0f3460; border: 1px solid #333; color: #eee; padding: 8px 12px;
  border-radius: 6px; font-size: 13px; flex: 1; }
input:focus { outline: none; border-color: #4ade80; }
button { background: #4ade80; color: #111; border: none; padding: 8px 16px;
  border-radius: 6px; cursor: pointer; font-size: 13px; font-weight: bold; }
button:hover { background: #22c55e; }
button:disabled { background: #333; color: #666; cursor: not-allowed; }
button.danger { background: #ef4444; color: #fff; }
button.danger:hover { background: #dc2626; }
#deviceList { max-height: 120px; overflow-y: auto; }
.device-item { padding: 6px 10px; cursor: pointer; border-radius: 4px; font-size: 12px; }
.device-item:hover { background: #0f3460; }
.device-item.selected { background: #4ade80; color: #111; }
.progress-bar { width: 100%; height: 24px; background: #0f3460; border-radius: 12px; overflow: hidden; position: relative; }
.progress-fill { height: 100%; background: linear-gradient(90deg, #4ade80, #22c55e);
  transition: width 0.3s; display: flex; align-items: center; justify-content: center; }
.progress-text { font-size: 11px; color: #111; font-weight: bold; position: absolute;
  width: 100%; text-align: center; line-height: 24px; }
#logBox { background: #0a0a1a; border-radius: 8px; padding: 10px; height: 200px;
  overflow-y: auto; font-family: 'Consolas', monospace; font-size: 11px; line-height: 1.5; }
.log-ok { color: #4ade80; }
.log-err { color: #ef4444; }
.log-info { color: #60a5fa; }
.status { padding: 6px 12px; border-radius: 6px; font-size: 12px; display: inline-block; }
.status-ok { background: #166534; color: #4ade80; }
.status-err { background: #7f1d1d; color: #ef4444; }
.status-warn { background: #78350f; color: #fbbf24; }
</style>
</head>
<body>
<h1>🚗 BYD 拾音氛围灯 OTA 升级工具</h1>

<div class="card">
  <h2>📡 设备连接</h2>
  <div class="row">
    <button onclick="doScan()" id="btnScan">扫描设备</button>
    <button onclick="doConnect()" id="btnConnect" disabled>连接</button>
    <button onclick="doDisconnect()" id="btnDisconnect" class="danger" disabled>断开</button>
    <span id="connStatus" class="status status-warn">未连接</span>
  </div>
  <div id="deviceList"></div>
</div>

<div class="card">
  <h2>📦 固件升级</h2>
  <div class="row">
    <label>固件文件:</label>
    <input type="text" id="fwPath" placeholder="选择 .bin 固件文件" readonly>
    <button onclick="doSelectFile()">浏览</button>
  </div>
  <div class="row">
    <label>版本号:</label>
    <input type="text" id="fwVersion" value="1.7.3.20260622" placeholder="如 1.7.3.20260622">
  </div>
  <div class="row">
    <label>分片大小:</label>
    <input type="number" id="chunkSize" value="244" min="1" max="495">
    <button onclick="doOta()" id="btnOta" disabled>开始升级</button>
  </div>
  <div class="row" style="margin-top:12px">
    <div class="progress-bar">
      <div class="progress-fill" id="progressFill" style="width:0%"></div>
      <div class="progress-text" id="progressText">就绪</div>
    </div>
  </div>
</div>

<div class="card">
  <h2>📋 日志 <button onclick="clearLog()" style="float:right;font-size:11px;padding:4px 10px;margin-left:6px;">🗑 清除</button><button onclick="copyLog()" style="float:right;font-size:11px;padding:4px 10px;">📋 复制</button></h2>
  <div id="logBox"></div>
</div>

<script>
let selectedAddr = null;
let isUpgrading = false;

function addLog(msg, cls) {
  const box = document.getElementById('logBox');
  const line = document.createElement('div');
  line.className = cls || '';
  line.textContent = msg;
  box.appendChild(line);
  box.scrollTop = box.scrollHeight;
}

function updateProgress(pct, msg) {
  document.getElementById('progressFill').style.width = pct + '%';
  document.getElementById('progressText').textContent = msg || pct + '%';
}

function setConnStatus(ok, msg) {
  const el = document.getElementById('connStatus');
  el.className = 'status ' + (ok ? 'status-ok' : 'status-warn');
  el.textContent = msg;
  document.getElementById('btnConnect').disabled = ok;
  document.getElementById('btnDisconnect').disabled = !ok;
  document.getElementById('btnOta').disabled = !ok;
}

function onScanResult(devices) {
  document.getElementById('btnScan').disabled = false;
  const list = document.getElementById('deviceList');
  list.innerHTML = '';
  if (devices.length > 0) {
    devices.forEach(d => {
      const div = document.createElement('div');
      div.className = 'device-item';
      const rssi = d.rssi || 0;
      const sig = rssi > -60 ? '🟢' : rssi > -80 ? '🟡' : '🔴';
      div.textContent = sig + ' ' + d.name + '  (' + d.address + ')  ' + rssi + 'dBm';
      div.onclick = () => {
        document.querySelectorAll('.device-item').forEach(el => el.classList.remove('selected'));
        div.classList.add('selected');
        selectedAddr = d.address;
        document.getElementById('btnConnect').disabled = false;
      };
      list.appendChild(div);
    });
    addLog('找到 ' + devices.length + ' 个设备', 'log-ok');
  } else {
    addLog('未找到设备', 'log-err');
  }
}
function onScanError(err) {
  document.getElementById('btnScan').disabled = false;
  addLog('扫描失败: ' + err, 'log-err');
}
function onConnectResult(r) {
  if (r.ok) {
    setConnStatus(true, '已连接 (MTU=' + r.mtu + ')');
    addLog('连接成功 MTU=' + r.mtu, 'log-ok');
    if (r.info) addLog('设备信息: ' + JSON.stringify(r.info), 'log-info');
  } else {
    setConnStatus(false, '连接失败');
    addLog('连接失败: ' + r.error, 'log-err');
  }
}
function onOtaResult(r) {
  if (r.ok) {
    addLog('✓ ' + (r.message || 'OTA 完成'), 'log-ok');
  } else {
    addLog('✗ OTA 失败: ' + r.error, 'log-err');
  }
  isUpgrading = false;
  document.getElementById('btnOta').disabled = false;
}

async function doScan() {
  document.getElementById('btnScan').disabled = true;
  await pywebview.api.scan();
}

async function doConnect() {
  if (!selectedAddr) return;
  document.getElementById('btnConnect').disabled = true;
  addLog('连接 ' + selectedAddr + '...', 'log-info');
  await pywebview.api.connect(selectedAddr);
}

async function doDisconnect() {
  await pywebview.api.disconnect();
  setConnStatus(false, '已断开');
  addLog('已断开', 'log-info');
}

function clearLog() {
  document.getElementById('logBox').innerHTML = '';
}

function copyLog() {
  const box = document.getElementById('logBox');
  const text = box.innerText;
  navigator.clipboard.writeText(text).then(() => {
    addLog('已复制到剪贴板', 'log-ok');
  }).catch(() => {
    // fallback
    const ta = document.createElement('textarea');
    ta.value = text;
    document.body.appendChild(ta);
    ta.select();
    document.execCommand('copy');
    document.body.removeChild(ta);
    addLog('已复制到剪贴板', 'log-ok');
  });
}

async function doSelectFile() {
  const r = await pywebview.api.select_file();
  if (r && r.ok) {
    document.getElementById('fwPath').value = r.path;
    addLog('选择固件: ' + r.path, 'log-info');
  } else {
    addLog('未选择文件', 'log-err');
  }
}

async function doOta() {
  const path = document.getElementById('fwPath').value;
  if (!path) { addLog('请先选择固件文件', 'log-err'); return; }
  if (isUpgrading) return;
  isUpgrading = true;
  document.getElementById('btnOta').disabled = true;
  const ver = document.getElementById('fwVersion').value || '1.0.0.0';
  const chunk = document.getElementById('chunkSize').value || '244';
  addLog('=== 开始 OTA 升级 ===', 'log-info');
  addLog('固件: ' + path, 'log-info');
  addLog('版本: ' + ver + ' 分片: ' + chunk, 'log-info');
  await pywebview.api.start_ota(path, ver, chunk);
}
</script>
</body>
</html>
"""

# ============================================================
# Main
# ============================================================
def main():
    ui_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'byd_ota_tool.html')
    # 写出 HTML
    with open(ui_path, 'w', encoding='utf-8') as f:
        f.write(HTML)

    window = webview.create_window(
        "BYD 拾音氛围灯 OTA 升级工具",
        url=ui_path,
        width=720,
        height=680,
        resizable=True,
        min_size=(600, 500)
    )
    backend = Backend(window)

    def on_loaded():
        if sys.platform == 'win32':
            asyncio.set_event_loop_policy(asyncio.WindowsSelectorEventLoopPolicy())
        backend.loop = asyncio.new_event_loop()
        asyncio.set_event_loop(backend.loop)
        threading.Thread(target=backend.loop.run_forever, daemon=True).start()

    window.events.loaded += on_loaded
    window.expose(backend.scan)
    window.expose(backend.connect)
    window.expose(backend.disconnect)
    window.expose(backend.start_ota)
    window.expose(backend.select_file)

    webview.start(debug=False)

if __name__ == '__main__':
    main()
