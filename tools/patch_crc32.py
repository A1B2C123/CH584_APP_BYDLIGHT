#!/usr/bin/env python3
"""
patch_crc32.py — 裸镜像 CRC32 + 镜像分区绑定 header 嵌入

用法: python patch_crc32.py <bin_file> --link-base <hex>

功能:
  1. 对裸镜像写 magic + link_base + reserved (file offset 0x10~0x1B)
  2. 计算固件区域 CRC32 (header 参与计算, fw_size/crc32 区域视为 0)
  3. 写 fw_size + CRC32 (file offset 0x08~0x0F)

裸镜像 (.bin.tmp) 布局:
  file offset 0x00 = 分区起始地址 (0x4000 或 0x22000)
  file offset 0x00~0x07: 向量表
  file offset 0x08~0x0B: fw_size      — 本脚本填入
  file offset 0x0C~0x0F: crc32        — 本脚本填入
  file offset 0x10~0x13: magic        — 本脚本填入 (0x42594441)
  file offset 0x14~0x17: link_base    — 本脚本填入
  file offset 0x18~0x1B: reserved     — 本脚本填入 (0)
  file offset 0x1C~    : 固件代码

注意:
  - --link-base 为必填参数，不允许推断
  - header (magic/link_base/reserved) 参与 CRC32 计算
  - CRC32 仅跳过 offset 0x08~0x0F (fw_size + crc32 自身)
  - 此脚本操作裸镜像 (.bin.tmp)，不操作 OTA 镜像 (.bin)

CRC32 算法: 标准多项式 0x04C11DB7（反射），与 ota_crc.c 中的查表法一致
"""

import sys
import struct
import argparse

# 裸镜像中固件从 file offset 0 开始
FIRMWARE_START   = 0x0000
FW_SIZE_OFFSET   = 0x0008       # 固件大小偏移
CRC_OFFSET       = 0x000C       # CRC32 偏移
MAGIC_OFFSET     = 0x0010       # magic 偏移
LINK_BASE_OFFSET = 0x0014       # link_base 偏移
RESERVED_OFFSET  = 0x0018       # reserved 偏移
OTA_MAGIC        = 0x42594441   # "BYDA"
IMAGE_SIZE       = 120 * 1024   # 120KB
OTA_CHUNK_SIZE   = 488          # OTA DATA 帧最大 payload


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
    parser = argparse.ArgumentParser(
        description="裸镜像 CRC32 + 镜像分区绑定 header 嵌入")
    parser.add_argument("bin_file", help="裸镜像文件 (.bin.tmp)")
    parser.add_argument("--link-base", required=True, type=lambda x: int(x, 0),
                        help="镜像链接基址 (0x4000 或 0x22000)，必填")
    args = parser.parse_args()

    link_base = args.link_base
    if link_base not in (0x4000, 0x22000):
        print(f"错误: --link-base 必须是 0x4000 或 0x22000, 收到 0x{link_base:X}")
        sys.exit(1)

    bin_path = args.bin_file

    # 读取裸镜像
    with open(bin_path, 'rb') as f:
        bin_data = bytearray(f.read())

    # 裸镜像从 offset 0 开始就是固件
    fw_size = len(bin_data) - FIRMWARE_START

    # 检查文件大小
    if fw_size < 1024:
        print(f"错误: bin 文件太小 ({len(bin_data)} bytes), 最少需要 1024 bytes")
        sys.exit(1)

    # 检查偏移在文件范围内
    if RESERVED_OFFSET + 4 > len(bin_data):
        print(f"错误: reserved 偏移 0x{RESERVED_OFFSET:X} 超出文件范围 (大小 {len(bin_data)})")
        sys.exit(1)

    # bin 文件必须补零到 chunk 对齐（OTA 最后一帧会被填充到 chunk_size）
    remainder = fw_size % OTA_CHUNK_SIZE
    if remainder != 0:
        pad_bytes = OTA_CHUNK_SIZE - remainder
        bin_data.extend(b'\x00' * pad_bytes)
        fw_size += pad_bytes
        print(f"  bin padded to chunk-aligned: +{pad_bytes} bytes (total {len(bin_data)})")

    # ① 写 header: magic + link_base + reserved
    struct.pack_into('<I', bin_data, MAGIC_OFFSET, OTA_MAGIC)
    struct.pack_into('<I', bin_data, LINK_BASE_OFFSET, link_base)
    struct.pack_into('<I', bin_data, RESERVED_OFFSET, 0)
    print(f"  header: magic=0x{OTA_MAGIC:08X} link_base=0x{link_base:08X}")

    # ② 计算固件区域的 CRC32（header 参与计算，仅 fw_size/crc32 区域清零）
    firmware = bytearray(bin_data[FIRMWARE_START:])

    # 将 CRC + size 区域清零（offset 8-15），与设备端一致
    for off in range(FW_SIZE_OFFSET, CRC_OFFSET + 4):
        if off < len(firmware):
            firmware[off] = 0

    crc_value = crc32_byte(firmware)

    # ③ 写入 CRC32 和固件大小（小端序）
    struct.pack_into('<I', bin_data, CRC_OFFSET, crc_value)
    struct.pack_into('<I', bin_data, FW_SIZE_OFFSET, fw_size)

    # 回写文件
    with open(bin_path, 'wb') as f:
        f.write(bin_data)

    print(f"  link_base: 0x{link_base:08X}")
    print(f"  magic:     0x{OTA_MAGIC:08X} at offset 0x{MAGIC_OFFSET:X}")
    print(f"  CRC32:     0x{crc_value:08X} at offset 0x{CRC_OFFSET:X}")
    print(f"  fw_size:   {fw_size} bytes at offset 0x{FW_SIZE_OFFSET:X}")
    print(f"  bin size:  {len(bin_data)} bytes")


if __name__ == '__main__':
    main()
