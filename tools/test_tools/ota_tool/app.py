#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
OTA 打包工具 — pywebview GUI
用法: python app.py
打包: pyinstaller --onefile --windowed --add-data "ui.html;." app.py
"""

import os, sys, struct, hashlib, zipfile, threading, json
from pathlib import Path

# ============================================================
# CRC32
# ============================================================
def crc32_byte(data: bytes) -> int:
    crc = 0xFFFFFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ 0xEDB88320 if crc & 1 else crc >> 1
    return crc ^ 0xFFFFFFFF

# ============================================================
# 打包逻辑
# ============================================================
FIRMWARE_START = 0x4000
FW_SIZE_OFFSET = 0x4008
CRC_OFFSET     = 0x400C
OTA_CHUNK_SIZE = 488

def pack_ota(bin_path: str, version: str, side: str) -> dict:
    """执行 OTA 打包，返回结果 dict"""
    try:
        bin_path = os.path.abspath(bin_path)
        model_id = "0x167501" if side == "RIGHT" else "0x780B73"

        # 读取 bin
        with open(bin_path, 'rb') as f:
            bin_data = bytearray(f.read())

        if len(bin_data) < FIRMWARE_START + 1024:
            return {"ok": False, "msg": "bin 文件太小"}

        # CRC32 patch
        fw_size = len(bin_data) - FIRMWARE_START
        remainder = fw_size % OTA_CHUNK_SIZE
        if remainder != 0:
            fw_size += OTA_CHUNK_SIZE - remainder

        # 检查是否已 patch
        need_patch = False
        if len(bin_data) >= CRC_OFFSET + 4:
            embedded_crc = struct.unpack_from('<I', bin_data, CRC_OFFSET)[0]
            embedded_fw = struct.unpack_from('<I', bin_data, FW_SIZE_OFFSET)[0]
            if embedded_crc == 0xFFFFFFFF or embedded_fw == 0:
                need_patch = True
            else:
                # 验证 CRC
                fv = bytearray(bin_data[FIRMWARE_START:FIRMWARE_START + embedded_fw])
                rem = len(fv) % OTA_CHUNK_SIZE
                if rem: fv.extend(b'\x00' * (OTA_CHUNK_SIZE - rem))
                for i in range(8, 16):
                    if i < len(fv): fv[i] = 0
                if crc32_byte(fv) != embedded_crc:
                    need_patch = True
        else:
            need_patch = True

        if need_patch:
            # 补零到 chunk 对齐
            alloc_size = FIRMWARE_START + fw_size
            new_bin = bytearray(alloc_size)
            new_bin[:len(bin_data)] = bin_data

            # 清零 CRC+size 区域
            fw = new_bin[FIRMWARE_START:]
            for i in range(8, 16):
                if i < len(fw): fw[i] = 0

            crc_value = crc32_byte(fw[:fw_size])
            struct.pack_into('<I', new_bin, CRC_OFFSET, crc_value)
            struct.pack_into('<I', new_bin, FW_SIZE_OFFSET, fw_size)

            with open(bin_path, 'wb') as f:
                f.write(new_bin)
            bin_data = new_bin
        else:
            crc_value = embedded_crc

        # 计算 MD5
        md5 = hashlib.md5(bin_data).hexdigest()

        # 打包 zip
        output_dir = os.path.dirname(bin_path)
        dir_name = f"{version}_{side}"
        tmp_dir = os.path.join(output_dir, dir_name)
        zip_path = os.path.join(output_dir, f"{dir_name}.zip")

        os.makedirs(tmp_dir, exist_ok=True)
        with open(os.path.join(tmp_dir, f"{version}_A.bin"), 'wb') as f:
            f.write(bin_data)
        with open(os.path.join(tmp_dir, f"{version}_B.bin"), 'wb') as f:
            f.write(bin_data)

        config_xml = f"""<Configure>
  <ModelID Used="true">{model_id}</ModelID>
  <MD5 Used="true" FileName="{version}_A.bin">{md5}</MD5>
  <MD5 Used="true" FileName="{version}_B.bin">{md5}</MD5>
</Configure>"""
        with open(os.path.join(tmp_dir, "Config.xml"), 'w', encoding='utf-8') as f:
            f.write(config_xml)

        if os.path.exists(zip_path):
            os.remove(zip_path)
        with zipfile.ZipFile(zip_path, 'w', zipfile.ZIP_DEFLATED) as zf:
            for fn in os.listdir(tmp_dir):
                zf.write(os.path.join(tmp_dir, fn), fn)

        # 清理
        import shutil
        shutil.rmtree(tmp_dir)

        return {
            "ok": True,
            "zip": os.path.basename(zip_path),
            "zip_path": zip_path,
            "version": version,
            "side": side,
            "model_id": model_id,
            "crc": f"0x{crc_value:08X}",
            "md5": md5,
            "fw_size": fw_size,
            "bin_size": len(bin_data),
        }

    except Exception as e:
        return {"ok": False, "msg": str(e)}

# ============================================================
# pywebview API
# ============================================================
class API:
    def __init__(self, window):
        self.window = window

    def select_bin(self):
        result = self.window.create_file_dialog(
            webview.OPEN_DIALOG,
            file_types=('BIN Files (*.bin)',),
            allow_multiple=False
        )
        if result and len(result) > 0:
            return result[0]
        return None

    def pack(self, bin_path, version, side):
        if not bin_path:
            return {"ok": False, "msg": "请选择 bin 文件"}
        if not version:
            return {"ok": False, "msg": "请输入版本号"}
        return pack_ota(bin_path, version, side)

# ============================================================
# 启动
# ============================================================
import webview

def main():
    # 找到 ui.html（支持 PyInstaller 打包）
    if getattr(sys, 'frozen', False):
        base = sys._MEIPASS
    else:
        base = os.path.dirname(os.path.abspath(__file__))
    html_path = os.path.join(base, 'ui.html')

    window = webview.create_window(
        'OTA 打包工具',
        url=html_path,
        width=520,
        height=580,
        resizable=False,
    )
    api = API(window)
    window.expose(api.select_bin, api.pack)
    webview.start(debug=False)

if __name__ == '__main__':
    main()
