#!/usr/bin/env python3
"""
patch_crc32.py — Post-build CRC32 嵌入脚本

用法: python patch_crc32.py <bin_file>

功能:
  1. 读取 .bin 文件（含 0x4000 零填充前缀）
  2. 计算固件区域（0x4000 起）的 CRC32
  3. 将 CRC32 写入 bin 文件偏移 0x4008（.ota_crc section）

CRC32 算法: 标准多项式 0x04C11DB7（反射），与 ota_crc.c 中的查表法一致
"""

import sys
import struct

# 地址常量（与 ota_crc.h 一致，编译器可能重排变量顺序，以 .map 为准）
FIRMWARE_START = 0x4000       # Image A 起始偏移
FW_SIZE_OFFSET = 0x4008       # 固件大小偏移（.ota_crc section）
CRC_OFFSET     = 0x400C       # CRC32 偏移（.ota_crc section）
IMAGE_SIZE     = 120 * 1024   # 120KB，与 IMAGE_SIZE 一致
OTA_CHUNK_SIZE = 488          # OTA DATA 帧最大 payload（与 BYD_MAX_DATA_CHUNK 一致）


def crc32_byte(data: bytes) -> int:
    """逐字节 CRC32 计算（与 ota_crc.c 查表法结果一致）"""
    crc = 0xFFFFFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xEDB88320
            else:
                crc >>= 1
    return crc ^ 0xFFFFFFFF


def main():
    if len(sys.argv) != 2:
        print(f"用法: {sys.argv[0]} <bin_file>")
        sys.exit(1)

    bin_path = sys.argv[1]

    # 读取 bin 文件
    with open(bin_path, 'rb') as f:
        bin_data = bytearray(f.read())

    # 检查文件大小
    min_size = FIRMWARE_START + 1024  # 至少有 1KB 固件数据
    if len(bin_data) < min_size:
        print(f"错误: bin 文件太小 ({len(bin_data)} bytes), 最少需要 {min_size} bytes")
        sys.exit(1)

    # 检查 CRC_OFFSET 在文件范围内
    if CRC_OFFSET + 4 > len(bin_data):
        print(f"错误: CRC 偏移 0x{CRC_OFFSET:X} 超出文件范围 (大小 {len(bin_data)})")
        sys.exit(1)

    # bin 文件必须补零到 chunk 对齐（OTA 最后一帧会被填充到 chunk_size）
    # 如果不补零，OTA 垃圾填充字节会写入 Flash，导致 CRC 不匹配
    fw_size = len(bin_data) - FIRMWARE_START
    remainder = fw_size % OTA_CHUNK_SIZE
    if remainder != 0:
        pad_bytes = OTA_CHUNK_SIZE - remainder
        bin_data.extend(b'\x00' * pad_bytes)
        fw_size += pad_bytes
        print(f"  bin padded to chunk-aligned: +{pad_bytes} bytes (total {len(bin_data)})")

    # 计算固件区域的 CRC32（仅固件实际大小，不含 OTA 垃圾填充）
    firmware = bytearray(bin_data[FIRMWARE_START:])

    # 将 CRC + size 区域清零（offset 8-15），与设备端跳过该区域一致
    for off in range(8, 16):
        if off < len(firmware):
            firmware[off] = 0

    crc_value = crc32_byte(firmware)

    # 写入 CRC32 和固件大小到 bin 文件（小端序）
    struct.pack_into('<I', bin_data, CRC_OFFSET, crc_value)
    struct.pack_into('<I', bin_data, FW_SIZE_OFFSET, fw_size)

    # 回写文件（已补零到 IMAGE_SIZE）
    with open(bin_path, 'wb') as f:
        f.write(bin_data)

    print(f"CRC32 patched: 0x{crc_value:08X} at offset 0x{CRC_OFFSET:X}")
    print(f"  CRC 范围: 0x{FIRMWARE_START:X} ~ 0x{FIRMWARE_START + IMAGE_SIZE:X} ({IMAGE_SIZE} bytes)")
    print(f"  bin size: {len(bin_data)} bytes")


if __name__ == '__main__':
    main()
