#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
BYD 车机模拟器 — 双灯并排控制
================================
Python 后端 (bleak BLE + crypto) + pywebview UI
支持加密/明文双模式，左右灯独立连接，同步联动。

Usage:
  python car_simulator.py
"""

import asyncio, sys, struct, hashlib, hmac, os, threading, json, time, math
from pathlib import Path
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from cryptography.exceptions import InvalidSignature
from bleak import BleakClient, BleakScanner
import webview

# Debug log file
import logging
logging.basicConfig(filename='car_sim_debug.log', level=logging.DEBUG,
                    format='%(asctime)s %(message)s', force=True)
dbg = logging.getLogger('car_sim')

# ============================================================
# BLE UUIDs
# ============================================================
UUID_BASE = "-427d-ee7d-6974-7dc1fa381c06"
def mg1_char(u): return f"0000{u:04x}{UUID_BASE}"

CHAR1_WRITE       = mg1_char(0x0021)   # Event Service write (crypto)
CHAR3_NOTIFY      = mg1_char(0x0022)   # Event Service notify (crypto)
CHAR_RUN_MODE     = mg1_char(0x000F)
CHAR_PICKUP_DIR   = mg1_char(0x0010)
CHAR_COLOR_MODE   = mg1_char(0x0011)
CHAR_COLOR_HEX    = mg1_char(0x0012)
CHAR_AUTO_BRIGHT  = mg1_char(0x0013)
CHAR_MANUAL_BRIGHT= mg1_char(0x0014)
CHAR_SLEEP_SWITCH = mg1_char(0x0017)
CHAR_STATE2_SYNC  = mg1_char(0x0018)
CHAR_RACE_MODE    = mg1_char(0x0019)   # 协议: 00000019-427D-EE7D-6974-7DC1FA381C06
CHAR_FLICKER_FREQ = mg1_char(0x001A)   # 协议: 0000001A-427D-EE7D-6974-7DC1FA381C06
CHAR_CUSTOM_NAME  = mg1_char(0x000D)   # 自定义名称 (72B)
CHAR_SN_FACTORY   = mg1_char(0x3022)   # Factory SN channel (write+notify)

# JSON 描述符通道（Read 返回 JSON，含 values 字段）
JSON_SLEEP_SWITCH = mg1_char(0x1017)   # CHAR2: sleep_switch JSON
JSON_RUN_MODE     = mg1_char(0x100F)   # CHAR6: run_mode JSON
JSON_PICKUP_DIR   = mg1_char(0x1010)   # CHAR8: light_dir JSON
JSON_COLOR_MODE   = mg1_char(0x1011)   # CHAR10: color_mode JSON
JSON_COLOR_HEX    = mg1_char(0x1012)   # CHAR12: color_hex JSON
JSON_AUTO_BRIGHT  = mg1_char(0x1013)   # CHAR14: auto_bright_switch JSON
JSON_MANUAL_BRIGHT= mg1_char(0x1014)   # CHAR16: manual_bright_val JSON
JSON_RACE_MODE    = mg1_char(0x1019)   # Race Mode JSON
JSON_FLICKER_FREQ = mg1_char(0x101A)   # Flicker Frequency JSON

# JSON 通道列表（连接后主动读取，用于初始状态同步）
JSON_PARAM_CHANNELS = [
    (JSON_SLEEP_SWITCH, "sleep_switch"),
    (JSON_RUN_MODE, "run_mode"),
    (JSON_PICKUP_DIR, "light_dir"),
    (JSON_COLOR_MODE, "color_mode"),
    (JSON_COLOR_HEX, "color_hex"),
    (JSON_AUTO_BRIGHT, "auto_bright_switch"),
    (JSON_MANUAL_BRIGHT, "manual_bright_val"),
    (JSON_RACE_MODE, "race_mode"),
    (JSON_FLICKER_FREQ, "flicker_freq"),
]

# 参数通道UUID列表（用于订阅notify）
SYNC_PARAM_CHARS = [
    (CHAR_RUN_MODE, "run_mode"),
    (CHAR_PICKUP_DIR, "light_dir"),
    (CHAR_COLOR_MODE, "color_mode"),
    (CHAR_COLOR_HEX, "color_hex"),
    (CHAR_AUTO_BRIGHT, "auto_bright_switch"),
    (CHAR_MANUAL_BRIGHT, "manual_bright_val"),
    (CHAR_SLEEP_SWITCH, "sleep_switch"),
    (CHAR_RACE_MODE, "race_mode"),
    (CHAR_FLICKER_FREQ, "flicker_freq"),
    (CHAR_CUSTOM_NAME, "custom_name"),
]
MODEL_NUMBER_UUID = "00002a24-0000-1000-8000-00805f9b34fb"
FIRMWARE_REV_UUID = "00002a26-0000-1000-8000-00805f9b34fb"

# ModeGroup1 CHAR20 (0x1016) — 温度 ADC 测试通道（notify，2字节小端，未使用的只读描述符）
TEMP_ADC_CHAR_UUID = mg1_char(0x1016)

# Notify 日志增强：UUID → (短名, 服务名, 值格式化函数)
RUN_MODE_NAMES = {0: "常亮", 1: "呼吸", 2: "拾音", 3: "速度", 4: "星光", 5: "单色", 6: "渐变色"}
LIGHT_DIR_NAMES = {0: "底→顶", 1: "顶→底", 2: "中→两边", 3: "两边→中"}
COLOR_MODE_NAMES = {0: "流动", 1: "渐变", 2: "呼吸", 3: "篝火", 4: "星光", 5: "单色", 6: "渐变色"}
BRIGHT_MODE_NAMES = {0: "手动", 1: "自动"}
RACE_MODE_NAMES = {0: "关闭", 1: "开启"}
FLICKER_NAMES = {0: "关闭", 1: "慢", 2: "中", 3: "快"}
SLEEP_NAMES = {0: "关灯", 1: "开灯"}

def _fmt_enum(val, names):
    return f"{val}({names.get(val, '?')})"

NOTIFY_LABELS = {
    CHAR_RUN_MODE:     ("CHAR5",  "MG1-运行模式",   lambda d: _fmt_enum(d[0], RUN_MODE_NAMES) if d else "?"),
    CHAR_PICKUP_DIR:   ("CHAR7",  "MG1-光效方向",   lambda d: _fmt_enum(d[0], LIGHT_DIR_NAMES) if d else "?"),
    CHAR_COLOR_MODE:   ("CHAR9",  "MG1-灯效选择",   lambda d: _fmt_enum(d[0], COLOR_MODE_NAMES) if d else "?"),
    CHAR_COLOR_HEX:    ("CHAR11", "MG1-颜色调节",   lambda d: d.hex() if d else "?"),
    CHAR_AUTO_BRIGHT:  ("CHAR13", "MG1-自动亮度",   lambda d: _fmt_enum(d[0], BRIGHT_MODE_NAMES) if d else "?"),
    CHAR_MANUAL_BRIGHT:("CHAR15", "MG1-手动亮度",   lambda d: f"{d[0]}%" if d else "?"),
    CHAR_SLEEP_SWITCH: ("CHAR1",  "MS1-虚拟按键",   lambda d: _fmt_enum(d[0], SLEEP_NAMES) if d else "?"),
    CHAR_RACE_MODE:    ("CHAR5",  "MS1-竞速模式",   lambda d: _fmt_enum(d[0], RACE_MODE_NAMES) if d else "?"),
    CHAR_FLICKER_FREQ: ("CHAR6",  "MS1-闪烁频率",   lambda d: _fmt_enum(d[0], FLICKER_NAMES) if d else "?"),
    CHAR_CUSTOM_NAME:  ("CHAR1",  "ES-自定义名称",  lambda d: d.decode('utf-8', errors='replace').rstrip('\x00') if d else "?"),
}
# UUID → 短UUID号（0x0011 等）用于日志
_UUID_SHORT = {v: k for k, v in {
    0x000F: CHAR_RUN_MODE, 0x0010: CHAR_PICKUP_DIR, 0x0011: CHAR_COLOR_MODE,
    0x0012: CHAR_COLOR_HEX, 0x0013: CHAR_AUTO_BRIGHT, 0x0014: CHAR_MANUAL_BRIGHT,
    0x0017: CHAR_SLEEP_SWITCH, 0x0019: CHAR_RACE_MODE, 0x001A: CHAR_FLICKER_FREQ,
    0x000D: CHAR_CUSTOM_NAME,
}.items()}

# State2 解析辅助
STATE2_FLAG_NAMES = {0x00: "连接同步", 0x01: "全量同步", 0x02: "单参数响应"}

def _parse_state2_payload(data):
    """解析 State2 帧，返回人类可读字符串。"""
    if len(data) < 18:
        return f"[短帧 {len(data)}B] raw={data.hex()}"
    # 完整帧(>=30B): 固件 build_state2_sync_response_frame 固定 layout
    #   [0-2]=A9 CE 31 [3]=Ver [4]=BizID [5]=Flags [6]=Seq
    #   [7-8]=Opcode [9-10]=PayLen [11-28]=Payload(18B) [29-30]=CRC [31]=4E
    if len(data) >= 30 and data[0] == 0xA9 and data[1] == 0xCE and data[2] == 0x31:
        flags = data[5]
        seq = data[6]
        flag_name = STATE2_FLAG_NAMES.get(flags, f"0x{flags:02X}")
        p = data[11:29]
    else:
        # 裸 18B payload（MTU 降级时）
        flag_name = "raw18"
        seq = 0
        p = data[:18]
    if len(p) < 18:
        return f"[短payload {len(p)}B] flag={flag_name} seq={seq} raw={data.hex()}"
    # fill_state2_payload_from_runtime 布局:
    #   [0]=sleep [1]=color_mode [2]=run_mode [3]=light_dir
    #   [4]=auto_bright_switch [5]=auto_bright_val [6]=manual_bright_val
    #   [7-9]=custom_rgb [10-12]=grad_start [13-15]=grad_end
    #   [16]=race_mode [17]=flicker_freq
    sleep_sw   = p[0]
    color_mode = p[1]
    run_mode   = p[2]
    light_dir  = p[3]
    auto_sw    = p[4]
    auto_val   = p[5]
    bright     = p[6]
    custom_r, custom_g, custom_b = p[7], p[8], p[9]
    gs_r, gs_g, gs_b = p[10], p[11], p[12]
    ge_r, ge_g, ge_b = p[13], p[14], p[15]
    race       = p[16]
    flicker    = p[17]
    bright_str = f"{bright}%(自动)" if auto_sw else f"{bright}%(手动)"
    return (f"flag={flag_name} seq={seq} "
            f"sleep={_fmt_enum(sleep_sw, SLEEP_NAMES)} "
            f"mode={_fmt_enum(color_mode, COLOR_MODE_NAMES)} "
            f"run={_fmt_enum(run_mode, RUN_MODE_NAMES)} "
            f"dir={_fmt_enum(light_dir, LIGHT_DIR_NAMES)} "
            f"bright={bright_str} "
            f"race={_fmt_enum(race, RACE_MODE_NAMES)} "
            f"flicker={_fmt_enum(flicker, FLICKER_NAMES)} "
            f"custom=[{custom_r:02X}{custom_g:02X}{custom_b:02X}] "
            f"grad=[{gs_r:02X}{gs_g:02X}{gs_b:02X}]->[{ge_r:02X}{ge_g:02X}{ge_b:02X}]")

# Protocol
FRAME_HDR = bytes([0xA9, 0xCE, 0x31])
FRAME_TAIL = 0x4E
OP_GW_INIT=0x2001; OP_DEV_AUTH=0x2002; OP_AUTH_RESULT=0x2006; OP_DEV_PUSH=0x2010
FLAG_ENC=0x40
TLV_NONCE_GW=0x01; TLV_NONCE_DEV=0x02; TLV_SN=0x03; TLV_PID=0x04
TLV_PUB_DEV_EPH=0x06; TLV_SIG_DEV=0x07; TLV_PUB_GW_EPH=0x0D
TLV_SUITES=0x0F; TLV_AUTH_RESULT=0x10; TLV_IV=0x23; TLV_TAG=0x24; TLV_CIPHER=0x25
HKDF_INFO = b"veh-iot-handshake-v1"
EVENT_NAMES={0x03:"Click",0x04:"DblClick",0x05:"LongPress",0x06:"SlideUp",0x07:"SlideDn"}

# ============================================================
# Crypto
# ============================================================
def crc16_modbus(d):
    c=0xFFFF
    for b in d:
        c^=b
        for _ in range(8): c=((c>>1)^0xA001) if c&1 else c>>1
    return c

def build_tlv(t,v): return bytes([t,(len(v)>>8)&0xFF,len(v)&0xFF])+v

def build_frame(seq,op,flags,pay):
    hdr=bytes([0xA9,0xCE,0x31,0x10,0x02,flags,seq])+struct.pack(">HH",op,len(pay)+2)
    return hdr+pay+struct.pack(">H",crc16_modbus(pay))+bytes([0x4E])

def parse_frame(f):
    if len(f)<14 or f[:3]!=FRAME_HDR: return None
    op=struct.unpack(">H",f[7:9])[0]; pl=struct.unpack(">H",f[9:11])[0]
    tlv=f[11:11+pl-2]; tlvs={}; p=0
    while p+3<=len(tlv):
        t=tlv[p]; p+=1; l=struct.unpack(">H",tlv[p:p+2])[0]; p+=2
        if p+l>len(tlv): break
        tlvs[t]=tlv[p:p+l]; p+=l
    return {"seq":f[6],"opcode":op,"tlvs":tlvs}

def pkcs7_pad(d): p=16-len(d)%16; return d+bytes([p]*p)
def pkcs7_unpad(d): return d[:-d[-1]]
def ecb_enc(k,pt): return Cipher(algorithms.AES(k),modes.ECB()).encryptor().update(pkcs7_pad(pt))
def ecb_dec(k,ct): return pkcs7_unpad(Cipher(algorithms.AES(k),modes.ECB()).decryptor().update(ct))
def gcm_enc(k,pt,aad=b""):
    iv=os.urandom(12); ct=AESGCM(k).encrypt(iv,pt,aad or None); return iv,ct[-16:],ct[:-16]
def gcm_dec(k,iv,tag,ct,aad=b""): return AESGCM(k).decrypt(iv,ct+tag,aad or None)

def gen_keypair():
    priv=ec.generate_private_key(ec.SECP256R1())
    pub=priv.public_key().public_bytes(serialization.Encoding.X962,serialization.PublicFormat.UncompressedPoint)
    return priv,pub,os.urandom(16)

def verify_sig(gn,gp,dp,dn,sn,pid,sig):
    try:
        ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256R1(),bytes(dp)).verify(bytes(sig),gn+dn+gp+dp+sn+pid,ec.ECDSA(hashes.SHA256()))
        return True,None
    except Exception as e: return False,str(e)

def derive_key(gp,gn,dp,dn):
    sh=gp.exchange(ec.ECDH(),ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256R1(),bytes(dp)))
    s=hashlib.sha256(gn+dn).digest()
    return sh,hmac.new(hmac.new(s,sh,hashlib.sha256).digest(),HKDF_INFO+b"\x01",hashlib.sha256).digest()

# ============================================================
# Device connection
# ============================================================
class DeviceConn:
    def __init__(self, side, window):
        self.side = side
        self.window = window
        self.client = None
        self.session = None
        self.connected = False
        self.device_name = ""
        self.model_id = ""
        self.firmware_rev = ""
        self.sync_enabled = False
        self.last_forwarded = None  # Last payload forwarded TO the other side (prevents loop)
        self._confirm_events = {}   # param_name → {"event": Event, "matcher": fn}
        self._suppress_next_sync = {}  # param_name → True: skip next onStateSync after rollback
        self._last_write_time = 0  # Rate limit: last write timestamp
        self._sn_event = None
        self._sn_response = None
        self.sn_supported = False

    def _eval(self, code):
        try: self.window.evaluate_js(code)
        except: pass

    def _notify(self, fn, *args):
        a = []
        for x in args:
            if isinstance(x,str): a.append(json.dumps(x))
            elif isinstance(x,bool): a.append("true" if x else "false")
            elif isinstance(x,list): a.append(json.dumps(x))
            else: a.append(json.dumps(x))
        self._eval(f"{fn}({', '.join(a)})")

    def _on_disconnect(self, client):
        self._log(f"[BLE] Disconnected by remote (callback fired)")
        self.connected = False
        self._notify("onDisconnected", self.side)

    def notification_handler(self, sender, data):
        self._log(f"[NOTIFY] Received: {len(data)} bytes, sender={sender.uuid}")
        frm = parse_frame(data)
        if not frm:
            self._log(f"[NOTIFY] parse_frame returned None, raw={data.hex()[:40]}...")
            return
        op = frm["opcode"]
        self._log(f"[NOTIFY] Parsed: opcode=0x{op:04X}")
        if op == OP_DEV_AUTH:
            self._log(f"[HANDSHAKE] AUTH_RESP received: {len(data)} bytes, opcode=0x{op:04X}")
            self._log(f"[HANDSHAKE] Raw hex: {data.hex()}")
            self._log(f"[HANDSHAKE] TLV types present: {[f'0x{t:02X}' for t in frm['tlvs'].keys()]}")
            self.session["_auth_resp"] = frm
            self.session["_auth_event"].set()
        elif op == OP_DEV_PUSH:
            tlvs = frm["tlvs"]
            self._log(f"[EVENT] OP_DEV_PUSH: {len(data)} bytes, TLVs={[f'0x{t:02X}' for t in tlvs.keys()]}")
            if self.session.get("k_enc") and (data[5] if len(data)>5 else 0) & FLAG_ENC:
                if TLV_IV in tlvs and TLV_TAG in tlvs and TLV_CIPHER in tlvs:
                    try:
                        pt = gcm_dec(self.session["k_enc"],tlvs[TLV_IV],tlvs[TLV_TAG],tlvs[TLV_CIPHER])
                        evt_name = EVENT_NAMES.get(pt[0], f'0x{pt[0]:02X}')
                        evt_val = pt[1] if len(pt)>1 else 0
                        self._log(f"[EVENT] ← 触摸事件 | {evt_name} val={evt_val} | raw={pt.hex()}")
                        self._notify("onDeviceEvent",self.side,EVENT_NAMES.get(pt[0],f"0x{pt[0]:02X}"),pt[1] if len(pt)>1 else 0)
                    except Exception as e:
                        self._log(f"[EVENT] GCM decrypt ERROR: {e}")
                elif TLV_CIPHER in tlvs:
                    try:
                        pt = ecb_dec(self.session["k_enc"][:16],tlvs[TLV_CIPHER])
                        evt_name = EVENT_NAMES.get(pt[0], f'0x{pt[0]:02X}')
                        evt_val = pt[1] if len(pt)>1 else 0
                        self._log(f"[EVENT] ← 触摸事件(ECB) | {evt_name} val={evt_val} | raw={pt.hex()}")
                        self._notify("onDeviceEvent",self.side,EVENT_NAMES.get(pt[0],f"0x{pt[0]:02X}"),pt[1] if len(pt)>1 else 0)
                    except Exception as e:
                        self._log(f"[EVENT] ECB decrypt ERROR: {e}")

    def _on_state2_notify(self, sender, data):
        """Forward State2 notify to the other lamp (no parsing needed)."""
        parsed = _parse_state2_payload(data)
        self._log(f"[State2] ← {len(data)}B | {parsed}")
        self._log(f"[State2] raw={data.hex()}")
        # Sync relay: forward State2 to the other lamp.
        # Only forward if payload differs from what we last sent:
        # ✅ Different payload → new state change → forward
        # ❌ Same payload → Right's response or rapid same-color click → skip
        if self.sync_enabled and self._other_conn and self._other_conn.connected:
            other = self._other_conn
            if other.last_forwarded != data:
                other.last_forwarded = data
                other.write_state2_raw(data)

    def _on_param_notify(self, param_name, sender, data):
        """Parse single parameter channel notify and update UI."""
        if not data:
            return
        # 构建通用日志前缀（无论是否被 confirm 消费都打印）
        uuid_str = f"0x{sender.uuid}" if sender else "?"
        label_info = NOTIFY_LABELS.get(sender.uuid if sender else "", None)
        if label_info:
            short_name, svc_char, fmt_fn = label_info
            try:
                formatted = fmt_fn(data)
            except:
                formatted = data.hex()
            log_prefix = f"[NOTIFY] ← {svc_char} ({short_name}) uuid={uuid_str} | {formatted} | raw={data.hex()}"
        else:
            log_prefix = f"[NOTIFY] ← {param_name} uuid={uuid_str} | raw={data.hex()}"
        # Check one-shot confirm event (write_with_confirm pattern)
        ce_entry = self._confirm_events.get(param_name)
        if ce_entry:
            matcher = ce_entry.get("matcher")
            matched = not matcher or matcher(data)
            self._log(f"{log_prefix} [CONFIRM{'✓' if matched else '✗'}]")
            if matched:
                self._confirm_events.pop(param_name, None)
                try: ce_entry["event"].set()
                except: pass
            # 有 pending confirm 时，echo 不推送到 onStateSync（防回弹）
            # 匹配的 echo：confirm 已消费，UI 由 confirm 回调处理
            # 不匹配的 echo：旧操作的残留，跳过
            return
        # Skip onStateSync if this param was rolled back (prevent bounce)
        if self._suppress_next_sync.pop(param_name, False):
            self._log(f"{log_prefix} [SUPPRESSED]")
            return
        p = {}
        if param_name == "run_mode":
            p["run_mode"] = data[0]
        elif param_name == "light_dir":
            p["light_dir"] = data[0]
        elif param_name == "color_mode":
            p["color_mode"] = data[0]
        elif param_name == "auto_bright_switch":
            p["auto_bright_switch"] = data[0]
        elif param_name == "manual_bright_val":
            p["manual_bright_val"] = data[0]
        elif param_name == "sleep_switch":
            p["sleep_switch"] = data[0]
        elif param_name == "race_mode":
            p["race_mode"] = data[0]
        elif param_name == "flicker_freq":
            p["flicker_freq"] = data[0]
        elif param_name == "color_hex":
            # 18字节hex string，解析为9字节RGB
            try:
                hex_str = data.decode('ascii', errors='ignore').rstrip('\x00')
                if len(hex_str) >= 18:
                    rgb9 = bytes.fromhex(hex_str[:18])
                    p["custom_rgb"] = list(rgb9[0:3])
                    p["grad_start_rgb"] = list(rgb9[3:6])
                    p["grad_end_rgb"] = list(rgb9[6:9])
            except:
                pass
        elif param_name == "custom_name":
            try:
                name = data.decode('utf-8', errors='replace').rstrip('\x00')
                p["custom_name"] = name
            except:
                pass
        if p:
            self._log(f"{log_prefix}")
            self._notify("onStateSync", self.side, p)

    def _on_temp_adc_notify(self, sender, data):
        """Handle temperature ADC notify from ModeGroup1 CHAR20 (0x1016).
        2字节小端序，完整 12-bit ADC 值 (0-4095)。"""
        if data and len(data) >= 2:
            adc_val = data[0] | (data[1] << 8)  # 小端序
            self._log(f"[TEMP_ADC] ADC={adc_val} (0x{adc_val:04X}) raw={data.hex()}")

    def _on_sn_notify(self, sender, data):
        self._sn_response = data
        if self._sn_event:
            self._sn_event.set()
        self._log(f"[SN] CHAR5 notify: {len(data)}B {data.hex()}")

    async def sn_write(self, sn):
        self._sn_event = asyncio.Event()
        self._sn_response = None
        payload = bytes([0x01]) + sn.encode('ascii')
        await self.client.write_gatt_char(CHAR_SN_FACTORY, payload, response=True)
        try:
            await asyncio.wait_for(self._sn_event.wait(), timeout=5.0)
            r = self._sn_response[0] if self._sn_response and len(self._sn_response) > 0 else 0xFF
            return {"ok": r == 0, "result": r}
        except asyncio.TimeoutError:
            self._log("[SN] Write timeout")
            return {"ok": False, "error": "timeout"}

    async def sn_lock(self):
        self._sn_event = asyncio.Event()
        self._sn_response = None
        await self.client.write_gatt_char(CHAR_SN_FACTORY, bytes([0x02]), response=True)
        try:
            await asyncio.wait_for(self._sn_event.wait(), timeout=5.0)
            r = self._sn_response[0] if self._sn_response and len(self._sn_response) > 0 else 0xFF
            return {"ok": r == 0, "result": r}
        except asyncio.TimeoutError:
            self._log("[SN] Lock timeout")
            return {"ok": False, "error": "timeout"}

    async def sn_query(self):
        self._sn_event = asyncio.Event()
        self._sn_response = None
        await self.client.write_gatt_char(CHAR_SN_FACTORY, bytes([0x03]), response=True)
        try:
            await asyncio.wait_for(self._sn_event.wait(), timeout=5.0)
            d = self._sn_response
            if not d:
                return {"ok": False, "error": "no response"}
            if len(d) >= 28:
                result = d[0]
                lock_flag = d[1]
                sn_len = d[2]
                sn = d[3:3+25].decode('ascii', errors='replace').rstrip(chr(0))
                return {"ok": result == 0, "result": result, "lock_flag": lock_flag, "sn_len": sn_len, "sn": sn}
            if len(d) == 1:
                return {"ok": False, "result": d[0]}
            return {"ok": False, "error": f"unexpected len {len(d)}", "raw": d.hex()}
        except asyncio.TimeoutError:
            self._log("[SN] Query timeout")
            return {"ok": False, "error": "timeout"}

    def write_state2_raw(self, data):
        """Write raw State2 frame to this device's CHAR3."""
        if self.client and self.client.is_connected:
            asyncio.run_coroutine_threadsafe(
                self.client.write_gatt_char(CHAR_STATE2_SYNC, data, response=True), self._loop)

    async def _do_connect(self, addr, mode, loop):
        self._loop = loop
        self.session = {"k_enc": None, "_auth_event": asyncio.Event(), "_auth_resp": None}
        try:
            self._log(f"[1] Connecting to {addr}...")
            async with BleakClient(addr, disconnected_callback=self._on_disconnect) as client:
                self.client = client
                self.connected = True
                self._log(f"[2] Connected! MTU={client.mtu_size}")
                # 等待 GATT 服务稳定（设备刚重启/OTA 后尤其需要）
                await asyncio.sleep(1.0)

                # DEBUG: dump all discovered characteristics
                for svc in client.services:
                    for char in svc.characteristics:
                        self._log(f"[DUMP] svc={svc.uuid} char={char.uuid} handle=0x{char.handle:04X} props={char.properties}")

                # 握手前只订阅 Event Service CHAR3 notify（加密事件通道），不订阅其他通道
                await client.start_notify(CHAR3_NOTIFY, self.notification_handler)
                self._log(f"[3] Subscribed to CHAR3 notify")
                # 等待 notify 订阅底层生效
                await asyncio.sleep(1.0)

                if mode == "encrypted":
                    self._log(f"[4] Starting handshake (max 3 retries)...")
                    await self._do_handshake()
                    self._log(f"[5] Handshake complete!")
                    await asyncio.sleep(0.5)

                # 握手成功后，再订阅其他通道：State2、参数、温度、SN
                # Subscribe to State2 CHAR3 notify
                try:
                    await client.start_notify(CHAR_STATE2_SYNC, self._on_state2_notify)
                    self._log(f"[6] Subscribed to State2 notify")
                except Exception as e:
                    self._log(f"[6] State2 subscribe failed: {e}")
                await asyncio.sleep(0.3)

                # Subscribe to 6 parameter channel notify
                for uuid, name in SYNC_PARAM_CHARS:
                    try:
                        char = client.services.get_characteristic(uuid)
                        handle_str = f"0x{char.handle:04X}" if char else "NOT_FOUND"
                        self._log(f"[6] {name} resolve: uuid={uuid} handle={handle_str}")
                        def make_handler(n):
                            return lambda s, d: self._on_param_notify(n, s, d)
                        await client.start_notify(uuid, make_handler(name))
                        self._log(f"[6] Subscribed to {name} notify")
                    except Exception as e:
                        self._log(f"[6] {name} subscribe failed: {e}")
                await asyncio.sleep(0.3)

                # Subscribe to temperature ADC notify (ModeGroup1 CHAR20, 0x1016)
                try:
                    await client.start_notify(TEMP_ADC_CHAR_UUID, self._on_temp_adc_notify)
                    self._log(f"[6] Subscribed to temp ADC notify (MG1 CHAR20/0x1016)")
                except Exception as e:
                    self._log(f"[6] temp ADC subscribe failed: {e}")
                await asyncio.sleep(0.3)

                try:
                    await client.start_notify(CHAR_SN_FACTORY, self._on_sn_notify)
                    self.sn_supported = True
                    self._log(f"[SN] Subscribed to factory CHAR5 notify")
                except Exception as e:
                    self.sn_supported = False
                    self._log(f"[SN] Factory channel unavailable: {e}")
                await asyncio.sleep(0.3)

                # Read Model ID
                try:
                    md = await client.read_gatt_char(MODEL_NUMBER_UUID)
                    self.model_id = md.decode('utf-8',errors='replace').strip('\x00')
                    self._log(f"[7] Model ID: {self.model_id}")
                except Exception as e:
                    self._log(f"[7] Model ID read failed: {e}")
                    self.model_id = ""

                # Read Firmware Revision
                try:
                    fw = await client.read_gatt_char(FIRMWARE_REV_UUID)
                    self.firmware_rev = fw.decode('utf-8',errors='replace').strip('\x00')
                    self._log(f"[7] Firmware Rev: {self.firmware_rev}")
                except Exception as e:
                    self._log(f"[7] Firmware Rev read failed: {e}")
                    self.firmware_rev = ""

                self.device_name = self.model_id or addr
                self._log(f"[8] Ready! Device: {self.device_name}")
                self._notify("onConnected", self.side, self.device_name, self.model_id, self.firmware_rev)

                # 读取自定义名称
                try:
                    name_data = await client.read_gatt_char(CHAR_CUSTOM_NAME)
                    name = name_data.decode('utf-8', errors='replace').rstrip('\x00')
                    self._notify("onStateSync", self.side, {"custom_name": name})
                except Exception as e:
                    dbg.info(f"read custom_name failed: {e}")

                # 读取 JSON 通道获取初始状态
                await self._read_initial_state(client)

                # Stay connected (same as ble_gcm_test.py)
                while client.is_connected:
                    await asyncio.sleep(3)

            # Context manager exited = disconnected
            self.connected = False
            self._log("Disconnected")
            self._notify("onDisconnected", self.side)

        except Exception as e:
            self._log(f"FAILED: {e}")
            self.connected = False
            self._notify("onDisconnected", self.side)

    def _log(self, msg):
        """Log to file and send to UI log."""
        dbg.info(f"[{self.side}] {msg}")
        self._notify("onDeviceEvent", self.side, msg, "")

    async def _read_initial_state(self, client):
        """连接后主动读取设备初始状态，更新 UI。"""
        state = {}
        for uuid, param_name in JSON_PARAM_CHANNELS:
            try:
                data = await client.read_gatt_char(uuid)
                json_str = data.decode('utf-8', errors='replace').strip('\x00')
                self._log(f"[INIT] {param_name} JSON: {json_str}")
                try:
                    obj = json.loads(json_str)
                    values = obj.get("values", "")
                    if param_name == "sleep_switch":
                        state["sleep_switch"] = int(values) if values else 0
                    elif param_name == "run_mode":
                        state["run_mode"] = int(values) if values else 0
                    elif param_name == "light_dir":
                        state["light_dir"] = int(values) if values else 0
                    elif param_name == "color_mode":
                        state["color_mode"] = int(values) if values else 0
                    elif param_name == "color_hex":
                        if len(values) >= 18:
                            rgb9 = bytes.fromhex(values[:18])
                            state["custom_rgb"] = list(rgb9[0:3])
                            state["grad_start_rgb"] = list(rgb9[3:6])
                            state["grad_end_rgb"] = list(rgb9[6:9])
                    elif param_name == "auto_bright_switch":
                        state["auto_bright_switch"] = int(values) if values else 0
                    elif param_name == "manual_bright_val":
                        state["manual_bright_val"] = int(values) if values else 0
                    elif param_name == "race_mode":
                        state["race_mode"] = int(values) if values else 0
                    elif param_name == "flicker_freq":
                        state["flicker_freq"] = int(values) if values else 0
                except json.JSONDecodeError as e:
                    self._log(f"[INIT] JSON parse failed for {param_name}: {e}")
            except Exception as e:
                self._log(f"[INIT] Read {param_name} failed: {e}")
        if state:
            self._log(f"[INIT] Initial state: {state}")
            self._notify("onStateSync", self.side, state)

    async def _do_handshake(self):
        gw_priv, gw_pub, gw_nonce = gen_keypair()
        self._log(f"[HANDSHAKE] GW Nonce: {gw_nonce.hex()}")
        self._log(f"[HANDSHAKE] GW PubKey: {gw_pub[:8].hex()}...{gw_pub[-8:].hex()}")
        tlv = build_tlv(TLV_NONCE_GW, gw_nonce) + build_tlv(TLV_PUB_GW_EPH, gw_pub) + build_tlv(TLV_SUITES, bytes([0x01]))
        frame = build_frame(0, OP_GW_INIT, 0x00, tlv)
        max_attempts = 3
        for attempt in range(1, max_attempts + 1):
            self.session["_auth_event"] = asyncio.Event()
            self.session["_auth_resp"] = None
            self._log(f"[HANDSHAKE] Sending GW_INIT (attempt {attempt}/{max_attempts})")
            self._log(f"[HANDSHAKE] GW_INIT frame: {frame.hex()}")
            self._log(f"[HANDSHAKE] Waiting for AUTH_RESP (timeout=5s, attempt {attempt}/{max_attempts})...")
            try:
                await self.client.write_gatt_char(CHAR1_WRITE, frame, response=True)
                await asyncio.wait_for(self.session["_auth_event"].wait(), timeout=5)
                break
            except (asyncio.TimeoutError, Exception) as e:
                if attempt < max_attempts:
                    self._log(f"[HANDSHAKE] Attempt {attempt} failed: {type(e).__name__}, retrying...")
                    await asyncio.sleep(0.5)
                else:
                    raise TimeoutError(f"Handshake failed after {max_attempts} attempts")
        frm = self.session["_auth_resp"]; tlvs = frm["tlvs"]
        self._log(f"[HANDSHAKE] Parsing AUTH_RESP TLVs...")
        dn=tlvs.get(TLV_NONCE_DEV); dp=tlvs.get(TLV_PUB_DEV_EPH)
        sn=tlvs.get(TLV_SN); pid=tlvs.get(TLV_PID); sig=tlvs.get(TLV_SIG_DEV)
        self._log(f"[HANDSHAKE] Nonce_DEV: {'found' if dn else 'MISSING'} ({dn.hex() if dn else 'N/A'})")
        self._log(f"[HANDSHAKE] PUB_DEV_EPH: {'found' if dp else 'MISSING'} ({dp[:8].hex()+'...' if dp else 'N/A'})")
        self._log(f"[HANDSHAKE] SN: {'found' if sn else 'MISSING'} ({sn.decode() if sn else 'N/A'})")
        self._log(f"[HANDSHAKE] PID: {'found' if pid else 'MISSING'} ({pid.hex() if pid else 'N/A'})")
        self._log(f"[HANDSHAKE] SIG_DEV: {'found' if sig else 'MISSING'} ({len(sig)} bytes)" if sig else f"[HANDSHAKE] SIG_DEV: MISSING")
        if not dn or not dp: raise ValueError("Missing TLVs")
        if sig and sn and pid:
            ok, err = verify_sig(gw_nonce,gw_pub,dp,dn,sn,pid,sig)
            self._log(f"[HANDSHAKE] Signature verify: {'OK' if ok else 'FAILED'} ({err})")
            if not ok: self._log(f"[WARNING] Signature verification failed!")
        else:
            self._log(f"[HANDSHAKE] Signature verification skipped (missing sig/sn/pid)")
        _,k_enc = derive_key(gw_priv,gw_nonce,dp,dn)
        self.session["k_enc"] = k_enc
        self._log(f"[HANDSHAKE] Session key derived: {k_enc[:8].hex()}...")
        auth_frame = build_frame(0, OP_AUTH_RESULT, 0x00, build_tlv(TLV_AUTH_RESULT,bytes([0x01])))
        self._log(f"[HANDSHAKE] Sending AUTH_RESULT (0x2006): {auth_frame.hex()}")
        await self.client.write_gatt_char(CHAR1_WRITE, auth_frame, response=True)
        self._log(f"[HANDSHAKE] Handshake complete!")

    async def _do_write(self, char_uuid, data):
        if not self.client or not self.client.is_connected:
            dbg.error(f"[{self.side}] WRITE FAIL: not connected")
            return
        try:
            await self.client.write_gatt_char(char_uuid, data, response=True)
            dbg.info(f"[{self.side}] WRITE OK: {char_uuid[-4:]} = {data.hex()}")
        except Exception as e:
            dbg.error(f"[{self.side}] WRITE ERR: {char_uuid[-4:]} - {e}")

    def _write_now(self, char_uuid, data):
        """Synchronous write for CLI mode."""
        if self.client and self.client.is_connected:
            import asyncio
            loop = asyncio.get_event_loop()
            loop.run_until_complete(self.client.write_gatt_char(char_uuid, data, response=True))

    async def _do_disconnect(self):
        self._log(f"[BLE] Initiating disconnect (k_enc={'set' if self.session.get('k_enc') else 'not set'}, connected={self.connected})")
        try:
            if self.client and self.client.is_connected: await self.client.disconnect()
        except Exception as e:
            self._log(f"[BLE] Disconnect error: {e}")
        self.connected = False
        self._notify("onDisconnected", self.side)
        self._log(f"[BLE] Disconnect complete")

# ============================================================
# Backend
# ============================================================
class Backend:
    def __init__(self, window):
        self.window = window
        self.loop = asyncio.new_event_loop()
        self.mode = "encrypted"
        self.conns = {"L": None, "R": None}
        threading.Thread(target=self.loop.run_forever, daemon=True).start()

    def test(self, msg="hello"):
        dbg.info(f"Backend.test called: {msg}")
        return f"echo: {msg}"
        self.loop = asyncio.new_event_loop()
        self.mode = "encrypted"
        self.conns = {"L": None, "R": None}
        threading.Thread(target=self.loop.run_forever, daemon=True).start()

    def _get_conn(self, side):
        return self.conns.get(side)

    def set_mode(self, m): self.mode = m

    def _eval(self, code):
        try: self.window.evaluate_js(code)
        except: pass

    def scan(self, side):
        dbg.info(f"scan({side}) called")
        async def _scan():
            try:
                dbg.info(f"scan({side}) starting BleakScanner.discover...")
                devs = await BleakScanner.discover(timeout=5, return_adv=True)
                result = [{"name":d.name or "","address":d.address,"rssi":getattr(a,'rssi',0)} for d,a in devs.values()]
                result.sort(key=lambda x:x.get("rssi",0), reverse=True)
                dbg.info(f"scan({side}) found {len(result)} devices")
                args = json.dumps(result)
                self._eval(f"onScanResult('{side}', {args})")
            except Exception as e:
                dbg.error(f"scan({side}) error: {e}")
                self._eval(f"onScanResult('{side}', [])")
        asyncio.run_coroutine_threadsafe(_scan(), self.loop)

    def connect_by_addr(self, side, addr):
        conn = DeviceConn(side, self.window)
        # Link L↔R for sync relay
        other = "R" if side == "L" else "L"
        if self.conns.get(other):
            conn._other_conn = self.conns[other]
            self.conns[other]._other_conn = conn
        else:
            conn._other_conn = None
        self.conns[side] = conn
        asyncio.run_coroutine_threadsafe(conn._do_connect(addr, self.mode, self.loop), self.loop)

    def disconnect(self, side):
        conn = self._get_conn(side)
        if conn: asyncio.run_coroutine_threadsafe(conn._do_disconnect(), self.loop)

    def _write(self, side, char, data):
        conn = self._get_conn(side)
        if not conn:
            dbg.error(f"_write FAIL: no conn for side={side}")
            return
        if not conn.connected:
            dbg.error(f"_write FAIL: not connected side={side}")
            return
        dbg.info(f"_write: side={side} char={char[-4:]} data={data.hex()} loop_running={self.loop.is_running()}")
        try:
            future = asyncio.run_coroutine_threadsafe(conn._do_write(char, data), self.loop)
            # Check for exceptions
            try:
                future.result(timeout=5)
            except Exception as e:
                dbg.error(f"_write coroutine error: {e}")
        except Exception as e:
            dbg.error(f"_write EXCEPTION: {e}")

    def _write_with_confirm(self, side, char, data, param_name, timeout=0.5, max_retries=3, matcher=None):
        """Write BLE CHAR and wait for notify confirmation with retry.
        timeout: per-attempt echo wait (default 500ms)
        max_retries: total attempts including first (default 3 = 1 original + 2 retries)
        matcher: optional fn(raw_data) → bool. If provided, confirm only fires
                 when matcher returns True for the notify payload.
        """
        conn = self._get_conn(side)
        if not conn:
            return {"ok": False, "error": "not connected"}
        if not conn.connected:
            return {"ok": False, "error": "not connected"}

        for attempt in range(max_retries):
            # Rate limit: minimum 200ms between writes
            now = time.time()
            elapsed = now - conn._last_write_time if hasattr(conn, '_last_write_time') else 999
            if elapsed < 0.2:
                time.sleep(0.2 - elapsed)
            conn._last_write_time = time.time()

            # Create confirm event
            confirm_event = asyncio.Event()
            conn._confirm_events[param_name] = {"event": confirm_event, "matcher": matcher}
            dbg.info(f"[{side}] WRITE+CONFIRM: {param_name} = {data.hex()} char={char[-4:]} attempt={attempt+1}/{max_retries}")

            # Write to BLE
            try:
                future = asyncio.run_coroutine_threadsafe(conn._do_write(char, data), self.loop)
                future.result(timeout=5)
            except Exception as e:
                conn._confirm_events.pop(param_name, None)
                dbg.error(f"[{side}] WRITE FAIL: {param_name} = {data.hex()} - {e}")
                return {"ok": False, "error": str(e)}

            # Wait for notify confirm
            try:
                wait_future = asyncio.run_coroutine_threadsafe(
                    asyncio.wait_for(confirm_event.wait(), timeout), self.loop)
                wait_future.result(timeout + 0.5)
                dbg.info(f"[{side}] CONFIRM OK: {param_name} attempt={attempt+1}")
                return {"ok": True}
            except Exception:
                conn._confirm_events.pop(param_name, None)
                if attempt < max_retries - 1:
                    dbg.warning(f"[{side}] CONFIRM TIMEOUT: {param_name} attempt={attempt+1}, retrying in 200ms...")
                    time.sleep(0.2)
                else:
                    conn._suppress_next_sync[param_name] = True
                    dbg.warning(f"[{side}] CONFIRM TIMEOUT: {param_name} = {data.hex()} all {max_retries} attempts failed")
                    return {"ok": False, "error": f"{param_name} notify timeout"}

    def set_sleep_switch(self, side, on):
        dbg.info(f"set_sleep_switch({side}, {on})")
        v = int(on) & 1
        return self._write_with_confirm(side, CHAR_SLEEP_SWITCH, bytes([v]), "sleep_switch",
                                         matcher=lambda d, v=v: d[0] == v)
    def set_color_mode(self, side, m):
        dbg.info(f"set_color_mode({side}, {m})")
        v = int(m) & 7
        return self._write_with_confirm(side, CHAR_COLOR_MODE, bytes([v]), "color_mode",
                                         matcher=lambda d, v=v: d[0] == v)
    def set_run_mode(self, side, m):
        dbg.info(f"set_run_mode({side}, {m})")
        v = min(int(m) & 3, 2)
        return self._write_with_confirm(side, CHAR_RUN_MODE, bytes([v]), "run_mode",
                                         matcher=lambda d, v=v: d[0] == v)
    def set_pickup_dir(self, side, d):
        dbg.info(f"set_pickup_dir({side}, {d})")
        v = int(d) & 7
        return self._write_with_confirm(side, CHAR_PICKUP_DIR, bytes([v]), "light_dir",
                                         matcher=lambda d, v=v: d[0] == v)
    def set_brightness(self, side, v):
        dbg.info(f"set_brightness({side}, {v})")
        v = min(100, max(0, int(v)))
        return self._write_with_confirm(side, CHAR_MANUAL_BRIGHT, bytes([v]), "manual_bright_val",
                                         matcher=lambda d, v=v: d[0] == v)
    def set_auto_brightness(self, side, on):
        dbg.info(f"set_auto_brightness({side}, {on})")
        v = int(on) & 1
        return self._write_with_confirm(side, CHAR_AUTO_BRIGHT, bytes([v]), "auto_bright_switch",
                                         matcher=lambda d, v=v: d[0] == v)
    def set_custom_color(self, side, r, g, b):
        dbg.info(f"set_custom_color({side}, {r},{g},{b})")
        rgb9 = bytes([int(r),int(g),int(b),int(r),int(g),int(b),int(r),int(g),int(b)])
        sent_hex = rgb9.hex().encode('ascii')
        return self._write_with_confirm(side, CHAR_COLOR_HEX, sent_hex, "color_hex",
                                         matcher=lambda d, s=sent_hex: d[:len(s)] == s)
    def set_gradient_color(self, side, sr, sg, sb, er, eg, eb):
        dbg.info(f"set_gradient_color({side}, {sr},{sg},{sb},{er},{eg},{eb})")
        rgb9 = bytes([int(sr),int(sg),int(sb),int(sr),int(sg),int(sb),int(er),int(eg),int(eb)])
        sent_hex = rgb9.hex().encode('ascii')
        return self._write_with_confirm(side, CHAR_COLOR_HEX, sent_hex, "color_hex",
                                         matcher=lambda d, s=sent_hex: d[:len(s)] == s)
    def set_custom_name(self, side, name):
        dbg.info(f"set_custom_name({side}, {name})")
        encoded = name.encode('utf-8')[:71]
        self._write(side, CHAR_CUSTOM_NAME, encoded)  # CHAR1 不支持 notify，用普通写入
        return {"ok": True}
    def read_custom_name(self, side):
        dbg.info(f"read_custom_name({side})")
        conn = self._get_conn(side)
        if conn and conn.client and conn.client.is_connected:
            async def _read():
                try:
                    data = await conn.client.read_gatt_char(CHAR_CUSTOM_NAME)
                    name = data.decode('utf-8', errors='replace').rstrip('\x00')
                    self._notify("onStateSync", side, {"custom_name": name})
                except Exception as e:
                    dbg.info(f"read_custom_name failed: {e}")
            asyncio.run_coroutine_threadsafe(_read(), conn._loop)
    def sn_write(self, side, sn):
        dbg.info(f"sn_write({side}, {sn})")
        conn = self._get_conn(side)
        if not conn:
            return {"ok": False, "error": "not connected"}
        try:
            future = asyncio.run_coroutine_threadsafe(conn.sn_write(sn), conn._loop)
            return future.result(timeout=7)
        except Exception as e:
            return {"ok": False, "error": str(e)}
    def sn_lock(self, side):
        dbg.info(f"sn_lock({side})")
        conn = self._get_conn(side)
        if not conn:
            return {"ok": False, "error": "not connected"}
        try:
            future = asyncio.run_coroutine_threadsafe(conn.sn_lock(), conn._loop)
            return future.result(timeout=7)
        except Exception as e:
            return {"ok": False, "error": str(e)}
    def sn_query(self, side):
        dbg.info(f"sn_query({side})")
        conn = self._get_conn(side)
        if not conn:
            return {"ok": False, "error": "not connected"}
        try:
            future = asyncio.run_coroutine_threadsafe(conn.sn_query(), conn._loop)
            return future.result(timeout=7)
        except Exception as e:
            return {"ok": False, "error": str(e)}
    def set_virtual_button(self, side, on):
        dbg.info(f"set_virtual_button({side}, {on})")
        v = int(on) & 1
        return self._write_with_confirm(side, CHAR_SLEEP_SWITCH, bytes([v]), "sleep_switch",
                                         matcher=lambda d, v=v: d[0] == v)
    def set_sync(self, side, on):
        dbg.info(f"set_sync({side}, {on})")
        conn = self._get_conn(side)
        if conn:
            conn.sync_enabled = bool(int(on))
            if int(on) and conn.client and conn.client.is_connected:
                # 车机同步逻辑：Read 0x0018 → 设备发 State2 Notify → _on_state2_notify 转发
                async def _trigger():
                    try:
                        await conn.client.read_gatt_char(CHAR_STATE2_SYNC)
                        dbg.info(f"set_sync: read 0x0018 triggered on {side}")
                    except Exception as e:
                        dbg.info(f"set_sync read failed: {e}")
                asyncio.run_coroutine_threadsafe(_trigger(), conn._loop)
    def set_race_mode(self, side, on):
        dbg.info(f"set_race_mode({side}, {on})")
        v = int(on) & 1
        return self._write_with_confirm(side, CHAR_RACE_MODE, bytes([v]), "race_mode",
                                         matcher=lambda d, v=v: d[0] == v)
    def set_flicker_freq(self, side, freq):
        dbg.info(f"set_flicker_freq({side}, {freq})")
        v = int(freq) & 3
        return self._write_with_confirm(side, CHAR_FLICKER_FREQ, bytes([v]), "flicker_freq",
                                         matcher=lambda d, v=v: d[0] == v)

    # ---- OTA 子功能 ----
    def ota_select_file(self):
        """打开文件选择对话框"""
        try:
            self.window.minimize()
            time.sleep(0.2)
            result = self.window.create_file_dialog(webview.OPEN_DIALOG,
                file_types=('固件文件 (*.bin)', '所有文件 (*.*)'))
            self.window.restore()
            if result and len(result) > 0:
                return {"ok": True, "path": result[0]}
            return {"ok": False, "error": "未选择文件"}
        except Exception as e:
            self.window.restore()
            return {"ok": False, "error": str(e)}

    def ota_start(self, side, bin_path, version, chunk_size):
        """对指定侧灯执行 OTA 升级（复用已有 BLE 连接）"""
        conn = self._get_conn(side)
        if not conn or not conn.connected:
            return {"ok": False, "error": f"{side} 灯未连接"}
        try:
            chunk = int(chunk_size) if chunk_size else 488
        except:
            chunk = 488

        async def _ota():
            ota = OtaEngine()
            ota.log_cb = lambda msg: self._eval(f'onOtaLog({json.dumps(msg)})')
            ota.progress_cb = lambda pct, msg: self._eval(f'onOtaProgress({pct}, {json.dumps(msg)})')
            try:
                # 复用车机模拟器的 BLE 连接
                r = await ota.attach(conn.client)
                if not r["ok"]:
                    self._eval(f'onOtaResult({json.dumps(r)})')
                    return
                r = await ota.ota_upgrade(bin_path, version, chunk)
                self._eval(f'onOtaResult({json.dumps(r)})')
            except Exception as e:
                self._eval(f'onOtaResult({json.dumps({"ok": False, "error": str(e)})})')
            finally:
                await ota.detach()

        asyncio.run_coroutine_threadsafe(_ota(), self.loop)
        return {"ok": True}

    def ota_select_dir(self):
        """选择输出目录"""
        try:
            self.window.minimize()
            import time; time.sleep(0.2)
            result = self.window.create_file_dialog(webview.FOLDER_DIALOG)
            self.window.restore()
            if result and len(result) > 0:
                return {"ok": True, "path": result[0]}
            return {"ok": False, "error": "未选择目录"}
        except Exception as e:
            self.window.restore()
            return {"ok": False, "error": str(e)}

    def ota_pack(self, bin_path, version, side, output_dir=None):
        """OTA 打包：CRC32 patch + zip 打包"""
        import zipfile
        FIRMWARE_START = 0x4000
        FW_SIZE_OFFSET = 0x4008
        CRC_OFFSET     = 0x400C
        OTA_CHUNK_SIZE = 488

        def crc32(data):
            table = []
            for i in range(256):
                c = i
                for _ in range(8):
                    c = (c >> 1) ^ 0xEDB88320 if c & 1 else c >> 1
                table.append(c)
            v = 0xFFFFFFFF
            for b in data:
                v = table[(v ^ b) & 0xFF] ^ (v >> 8)
            return v ^ 0xFFFFFFFF

        try:
            model_id = "0x167501" if side == "RIGHT" else "0x780B73"
            with open(bin_path, 'rb') as f:
                bin_data = bytearray(f.read())

            fw_size = len(bin_data) - FIRMWARE_START
            rem = fw_size % OTA_CHUNK_SIZE
            if rem != 0:
                fw_size += OTA_CHUNK_SIZE - rem

            # CRC32 patch
            alloc = FIRMWARE_START + fw_size
            new_bin = bytearray(alloc)
            new_bin[:len(bin_data)] = bin_data
            fw = bytearray(new_bin[FIRMWARE_START:])
            # 清零 CRC+size 区域（offset 8-15），与 patch_crc32.py / ota_crc.c 一致
            for i in range(8, 16):
                if i < len(fw): fw[i] = 0
            crc_val = crc32(fw[:fw_size])
            struct.pack_into('<I', new_bin, CRC_OFFSET, crc_val)
            struct.pack_into('<I', new_bin, FW_SIZE_OFFSET, fw_size)
            with open(bin_path, 'wb') as f:
                f.write(new_bin)

            # MD5
            md5 = hashlib.md5(new_bin).hexdigest()

            # zip
            out_dir = output_dir if output_dir else os.path.dirname(bin_path)
            dn = f"{version}_{side}"
            td = os.path.join(out_dir, dn)
            zp = os.path.join(out_dir, f"{dn}.zip")
            os.makedirs(td, exist_ok=True)
            with open(os.path.join(td, f"{version}_A.bin"), 'wb') as f: f.write(new_bin)
            with open(os.path.join(td, f"{version}_B.bin"), 'wb') as f: f.write(new_bin)
            with open(os.path.join(td, "Config.xml"), 'w', encoding='utf-8') as f:
                f.write(f'<Configure>\n  <ModelID Used=\"true\">{model_id}</ModelID>\n  <MD5 Used=\"true\" FileName=\"{version}_A.bin\">{md5}</MD5>\n  <MD5 Used=\"true\" FileName=\"{version}_B.bin\">{md5}</MD5>\n</Configure>\n')
            if os.path.exists(zp): os.remove(zp)
            with zipfile.ZipFile(zp, 'w', zipfile.ZIP_DEFLATED) as zf:
                for fn in os.listdir(td):
                    zf.write(os.path.join(td, fn), fn)
            import shutil
            shutil.rmtree(td)

            return {"ok": True, "zip": os.path.basename(zp), "crc": f"0x{crc_val:08X}", "md5": md5, "fw_size": fw_size, "path": zp}
        except Exception as e:
            return {"ok": False, "error": str(e)}

# ============================================================
# BYD OTA Protocol (from byd_ota_tool.py)
# ============================================================
OTA_CHAR1_WRITE  = f"0000200c{UUID_BASE}"
OTA_CHAR2_NOTIFY = f"0000200d{UUID_BASE}"

BYD_HDR = bytes([0xFE, 0xFE])
BYD_PROTO_VER = 0x01
BYD_FRAME_OVERHEAD = 8
BYD_MSG_START  = 0x11
BYD_MSG_DATA   = 0x12
BYD_MSG_REPORT = 0x13
MAX_DATA_CHUNK = 495

OTA_RESULT_CODES = {
    0x00: "OK", 0x06: "整包CRC校验失败", 0x0A: "安装失败",
    0x0B: "帧CRC校验错误", 0x0C: "帧过大", 0x0F: "OTA已在进行中",
    0x7F: "设备内部错误",
}

def _ota_build_crc16_table():
    table = []
    for i in range(256):
        crc = i << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) if crc & 0x8000 else (crc << 1)
            crc &= 0xFFFF
        table.append(crc)
    return table

_OTA_CRC16_TABLE = _ota_build_crc16_table()

def ota_frame_crc16(data):
    crc = 0x0000
    for i, b in enumerate(data):
        if i == 4 or i == 5: b = 0
        crc = ((crc >> 8) & 0xFF) ^ _OTA_CRC16_TABLE[(crc ^ b) & 0xFF]
    return crc & 0xFFFF

def ota_pkg_crc16(data, init=0x0000):
    crc = init
    for b in data:
        crc = ((crc >> 8) & 0xFF) ^ _OTA_CRC16_TABLE[(crc ^ b) & 0xFF]
    return crc & 0xFFFF

def ota_build_frame(msg, payload):
    length = len(payload)
    frm = bytearray(BYD_FRAME_OVERHEAD + length)
    frm[0] = 0xFE; frm[1] = 0xFE; frm[2] = BYD_PROTO_VER; frm[3] = msg
    frm[6] = (length >> 8) & 0xFF; frm[7] = length & 0xFF
    frm[8:8+length] = payload
    crc = ota_frame_crc16(bytes(frm))
    frm[4] = (crc >> 8) & 0xFF; frm[5] = crc & 0xFF
    return bytes(frm)

class OtaEngine:
    def __init__(self):
        self.client = None
        self.connected = False
        self.notify_data = None
        self.notify_event = None
        self.log_cb = None
        self.progress_cb = None
        self._attached = False  # 是否复用外部连接

    def _log(self, msg):
        dbg.info(msg)
        if self.log_cb: self.log_cb(msg)

    def _progress(self, pct, msg=""):
        if self.progress_cb: self.progress_cb(pct, msg)

    def _on_notify(self, sender, data):
        self._log(f"[OTA] ← Notify: {data.hex()}")
        self.notify_data = data
        if self.notify_event: self.notify_event.set()

    async def attach(self, client):
        """复用车机模拟器已有的 BLE 连接"""
        self.client = client
        self.connected = client.is_connected
        self._attached = True
        if not self.connected:
            return {"ok": False, "error": "BLE 连接已断开"}
        try:
            await self.client.start_notify(OTA_CHAR2_NOTIFY, self._on_notify)
            self._log(f"[OTA] 复用连接 MTU={self.client.mtu_size}")
            return {"ok": True, "mtu": self.client.mtu_size}
        except Exception as e:
            self._log(f"[OTA] 订阅 OTA Notify 失败: {e}")
            return {"ok": False, "error": str(e)}

    async def detach(self):
        """取消 OTA Notify 订阅，不断开连接"""
        if self.client and self._attached:
            try:
                await self.client.stop_notify(OTA_CHAR2_NOTIFY)
            except:
                pass
            self._attached = False

    async def _send_and_wait(self, frame, timeout=10.0):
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

    async def _send_only(self, frame):
        self._log(f"[OTA] → Send: {frame[:8].hex()}... ({len(frame)} bytes)")
        await self.client.write_gatt_char(OTA_CHAR1_WRITE, frame, response=True)

    async def ota_upgrade(self, bin_path, version="1.0.0.0", chunk_size=488):
        if not self.connected:
            return {"ok": False, "error": "未连接"}
        self._log(f"[OTA] 读取固件: {bin_path}")
        try:
            fw_data = Path(bin_path).read_bytes()
        except Exception as e:
            return {"ok": False, "error": f"读取文件失败: {e}"}
        fw_size = len(fw_data)
        self._log(f"[OTA] 固件大小: {fw_size} bytes ({fw_size/1024:.1f} KB)")
        if fw_size > 120 * 1024:
            return {"ok": False, "error": f"固件过大 ({fw_size} > 122880)"}

        if chunk_size > MAX_DATA_CHUNK: chunk_size = MAX_DATA_CHUNK
        total_frames = math.ceil(fw_size / chunk_size)
        self._log(f"[OTA] 分帧: {total_frames} 帧, 每帧 {chunk_size} bytes")

        pkg_crc = 0x0000
        for i in range(total_frames):
            start = i * chunk_size
            end = min(start + chunk_size, fw_size)
            chunk = fw_data[start:end]
            # 与 BYD 原厂一致：最后一帧不补零，按实际长度计算 CRC
            pkg_crc = ota_pkg_crc16(chunk, pkg_crc)
        self._log(f"[OTA] 包级 CRC16: 0x{pkg_crc:04X}")

        self._progress(0, "发送 START...")
        ver_bytes = version.encode('ascii')[:16].ljust(16, b'\x00')
        start_payload = ver_bytes + struct.pack('>H', chunk_size) + struct.pack('>H', total_frames) + struct.pack('>H', pkg_crc)
        start_frame = ota_build_frame(BYD_MSG_START, start_payload)
        resp = await self._send_and_wait(start_frame, timeout=30)
        if resp is None: return {"ok": False, "error": "START 应答超时"}
        if len(resp) < 9: return {"ok": False, "error": f"START 应答太短: {resp.hex()}"}
        rc = resp[8]
        rc_msg = OTA_RESULT_CODES.get(rc, f"未知(0x{rc:02X})")
        self._log(f"[OTA] START 应答: 0x{rc:02X} ({rc_msg})")
        if rc != 0x00: return {"ok": False, "error": f"START 失败: {rc_msg}"}

        self._log("[OTA] 开始传输数据帧...")
        for i in range(total_frames):
            start = i * chunk_size
            end = min(start + chunk_size, fw_size)
            chunk = fw_data[start:end]
            # 与 BYD 原厂一致：最后一帧不补零，按实际长度发送
            data_payload = struct.pack('>H', i) + b'\x00\x00\x00\x00' + chunk
            data_frame = ota_build_frame(BYD_MSG_DATA, data_payload)
            resp = await self._send_and_wait(data_frame, timeout=5)
            if resp is None: return {"ok": False, "error": f"DATA frame#{i} 应答超时"}
            if len(resp) < 11: return {"ok": False, "error": f"DATA frame#{i} 应答太短"}
            rc = resp[8]
            if rc != 0x00:
                rc_msg = OTA_RESULT_CODES.get(rc, f"未知(0x{rc:02X})")
                return {"ok": False, "error": f"DATA frame#{i} 失败: {rc_msg}"}
            pct = int((i + 1) / total_frames * 100)
            self._progress(pct, f"传输中 {i+1}/{total_frames} ({pct}%)")
            if (i + 1) % 10 == 0 or i == total_frames - 1:
                self._log(f"[OTA] DATA frame#{i} OK [{pct}%]")

        self._progress(100, "传输完成，发送 REPORT...")
        self._log("[OTA] 所有帧传输完成，发送 REPORT 触发重启")
        report_frame = ota_build_frame(BYD_MSG_REPORT, b'\x00')
        await self._send_only(report_frame)

        self._log("[OTA] 等待设备重启...")
        for _ in range(50):
            if not self.client.is_connected: break
            await asyncio.sleep(0.1)

        if self.client.is_connected:
            self._log("[OTA] 设备未自动断开")
            return {"ok": True, "warning": "设备未自动断开，可能需要手动重启"}
        else:
            self._log("[OTA] ✓ 设备已断开，OTA 完成")
            self.connected = False
            return {"ok": True, "message": "OTA 完成，设备正在重启"}

# ============================================================
# Main
# ============================================================
def main():
    ui_path = os.path.join(os.path.dirname(os.path.abspath(__file__)), "car_simulator_ui.html")
    if not os.path.exists(ui_path):
        print(f"ERROR: {ui_path}"); sys.exit(1)

    window = webview.create_window("BYD 车机模拟器", url=ui_path, width=960, height=720,
                                    resizable=True, min_size=(700,500))
    backend = Backend(window)

    # Expose bound methods directly (same pattern as verified working version)
    window.expose(backend.test)
    window.expose(backend.set_mode)
    window.expose(backend.scan)
    window.expose(backend.connect_by_addr)
    window.expose(backend.disconnect)
    window.expose(backend.set_sleep_switch)
    window.expose(backend.set_color_mode)
    window.expose(backend.set_run_mode)
    window.expose(backend.set_pickup_dir)
    window.expose(backend.set_brightness)
    window.expose(backend.set_auto_brightness)
    window.expose(backend.set_custom_color)
    window.expose(backend.set_gradient_color)
    window.expose(backend.set_virtual_button)
    window.expose(backend.set_sync)
    window.expose(backend.set_race_mode)
    window.expose(backend.set_flicker_freq)
    window.expose(backend.set_custom_name)
    window.expose(backend.read_custom_name)
    window.expose(backend.ota_select_file)
    window.expose(backend.ota_select_dir)
    window.expose(backend.ota_start)
    window.expose(backend.ota_pack)
    window.expose(backend.sn_write)
    window.expose(backend.sn_lock)
    window.expose(backend.sn_query)

    webview.start(debug=False)

# ============================================================
# CLI test mode (no GUI)
# ============================================================
class DummyWindow:
    """Mock window for CLI mode."""
    def evaluate_js(self, code):
        pass  # Silent in CLI mode

def cli_main():
    """CLI test mode: scan, connect, and control lights from command line."""
    import argparse
    parser = argparse.ArgumentParser(description="BYD Car Simulator CLI")
    parser.add_argument("--cli", action="store_true", help="Run in CLI mode")
    parser.add_argument("--mode", default="plaintext", choices=["encrypted","plaintext"], help="BLE mode")
    args = parser.parse_args()

    print("=" * 50)
    print("BYD Car Simulator - CLI Mode")
    print("=" * 50)

    window = DummyWindow()
    backend = Backend(window)
    backend.mode = args.mode

    async def run():
        # Step 1: Scan
        print("\n[Scanning for devices...]")
        devs = await BleakScanner.discover(timeout=5, return_adv=True)
        devices = []
        for d, a in devs.values():
            devices.append({"name": d.name or "", "address": d.address, "rssi": getattr(a, 'rssi', 0)})
        devices.sort(key=lambda x: x.get("rssi", 0), reverse=True)

        if not devices:
            print("No devices found!")
            return

        # Show all devices
        print(f"\nFound {len(devices)} devices:")
        for i, d in enumerate(devices):
            name = d['name'] or '(unknown)'
            print(f"  [{i}] {name:30s} {d['address']:20s} RSSI={d.get('rssi','?')}")

        # Filter ambient lights
        lights = [d for d in devices if '氛围灯' in d.get('name','')]
        if lights:
            print(f"\nAmbient lights found: {len(lights)}")
            for d in lights:
                print(f"  {d['name']} @ {d['address']}")
        else:
            print("\nNo ambient lights found in scan results.")

        # Step 2: Connect to first light found (or user selection)
        target = lights[0] if lights else devices[0]
        side = "L"
        print(f"\n[Connecting to {target['name']} ({target['address']}) as {side}...]")

        conn = DeviceConn(side, window)
        backend.conns[side] = conn

        # Start connection in background task
        connect_task = asyncio.ensure_future(conn._do_connect(target['address'], args.mode, backend.loop))

        # Wait for connection to be ready
        for _ in range(50):
            await asyncio.sleep(0.2)
            if conn.connected and conn.model_id:
                break

        if not conn.connected:
            print("Connection failed!")
            return

        # Step 3: Interactive commands
        print("\n[Connected! Type 'help' for commands, 'quit' to exit]")
        loop = asyncio.get_event_loop()

        while conn.connected:
            try:
                cmd = await loop.run_in_executor(None, lambda: input("\n> ").strip())
            except (EOFError, KeyboardInterrupt):
                break

            if not cmd:
                continue
            elif cmd == "quit" or cmd == "q":
                break
            elif cmd == "help" or cmd == "h":
                print("Commands:")
                print("  sleep <0|1>       - Set sleep switch")
                print("  mode <0|1|2>      - Set run mode (0=const,1=breath,2=pickup)")
                print("  color <1-7>       - Set color mode")
                print("  bright <0-100>    - Set brightness")
                print("  rgb <R> <G> <B>   - Set custom color")
                print("  grad <R1 G1 B1 R2 G2 B2> - Set gradient")
                print("  status            - Show connection status")
                print("  quit              - Exit")
            elif cmd == "status":
                print(f"  Side: {side}, Connected: {conn.connected}, Model: {conn.model_id}")
            elif cmd.startswith("sleep "):
                try:
                    v = int(cmd.split()[1])
                    await conn.client.write_gatt_char(CHAR_SLEEP_SWITCH, bytes([v & 1]), response=True)
                    print(f"  sleep_switch = {v & 1}")
                except Exception as e: print(f"  Error: {e}")
            elif cmd.startswith("mode "):
                try:
                    v = int(cmd.split()[1])
                    v = min(v & 3, 2)
                    await conn.client.write_gatt_char(CHAR_RUN_MODE, bytes([v]), response=True)
                    print(f"  run_mode = {v}")
                except Exception as e: print(f"  Error: {e}")
            elif cmd.startswith("color "):
                try:
                    v = int(cmd.split()[1])
                    await conn.client.write_gatt_char(CHAR_COLOR_MODE, bytes([v & 7]), response=True)
                    print(f"  color_mode = {v & 7}")
                except Exception as e: print(f"  Error: {e}")
            elif cmd.startswith("bright "):
                try:
                    v = min(100, max(0, int(cmd.split()[1])))
                    await conn.client.write_gatt_char(CHAR_MANUAL_BRIGHT, bytes([v]), response=True)
                    print(f"  brightness = {v}")
                except Exception as e: print(f"  Error: {e}")
            elif cmd.startswith("rgb "):
                try:
                    parts = cmd.split()
                    r, g, b = int(parts[1]), int(parts[2]), int(parts[3])
                    await conn.client.write_gatt_char(CHAR_COLOR_MODE, bytes([6]), response=True)
                    rgb9 = bytes([r,g,b,r,g,b,r,g,b])
                    await conn.client.write_gatt_char(CHAR_COLOR_HEX, rgb9.hex().encode('ascii'), response=True)
                    print(f"  custom_color = ({r},{g},{b}), mode=6")
                except Exception as e: print(f"  Error: {e}")
            elif cmd.startswith("grad "):
                try:
                    parts = cmd.split()
                    r1,g1,b1 = int(parts[1]),int(parts[2]),int(parts[3])
                    r2,g2,b2 = int(parts[4]),int(parts[5]),int(parts[6])
                    await conn.client.write_gatt_char(CHAR_COLOR_MODE, bytes([7]), response=True)
                    rgb9 = bytes([r1,g1,b1,r1,g1,b1,r2,g2,b2])
                    await conn.client.write_gatt_char(CHAR_COLOR_HEX, rgb9.hex().encode('ascii'), response=True)
                    print(f"  gradient = ({r1},{g1},{b1}) → ({r2},{g2},{b2})")
                except Exception as e: print(f"  Error: {e}")
            else:
                print(f"  Unknown command: {cmd}")

        # Cleanup
        connect_task.cancel()
        try: await connect_task
        except: pass
        print("\nDisconnected.")

    asyncio.run(run())

if __name__ == "__main__":
    import sys
    if "--cli" in sys.argv:
        cli_main()
    else:
        main()
