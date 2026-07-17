#!/usr/bin/env python3
"""
generate_test_packages.py — 生成 OTA 错误包测试集

用法: cd obj/test_error_packages && python generate_test_packages.py

从 APP_A.bin / APP_B.bin 生成各种异常包，用于验收清单 7.1~7.3 测试。

生成内容：
  01_wrong_side.bin        — 同侧包（A 运行时发 A 包）
  02_truncated.bin         — 截断包（只保留前 50%）
  03_all_zeros.bin         — 全零包
  04_wrong_magic.bin       — 错误 magic（0xDEADBEEF）
  05_wrong_link_base.bin   — 错误 link_base（0x12345678）
  06_old_format.bin        — 旧格式（无 header，全零填充）
  07_half_ff.bin           — 前半段 0xFF + 后半段正常
  08_swapped_ab.bin        — A 内容写到 B 偏移（裸镜像拼接错误）

每种包附带 README.txt 说明测试方法和预期结果。
"""

import os
import struct
import shutil

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
OBJ_DIR = os.path.dirname(SCRIPT_DIR)
OUTPUT_DIR = SCRIPT_DIR

MAGIC_OFFSET = 0x10
LINK_BASE_OFFSET = 0x14


def crc32_byte(data):
    """逐字节 CRC32（与 ota_crc.c / patch_crc32.py 一致）"""
    crc = 0xFFFFFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xEDB88320
            else:
                crc >>= 1
    return crc ^ 0xFFFFFFFF


def read_bin(path):
    with open(path, 'rb') as f:
        return bytearray(f.read())


def write_bin(path, data):
    with open(path, 'wb') as f:
        f.write(data)


def main():
    # 读取原始 OTA 镜像
    bin_a = read_bin(os.path.join(OBJ_DIR, "APP_A.bin"))
    bin_b = read_bin(os.path.join(OBJ_DIR, "APP_B.bin"))

    print(f"APP_A.bin: {len(bin_a)} bytes")
    print(f"APP_B.bin: {len(bin_b)} bytes")
    print()

    # ============================================================
    # 01: 同侧包（A 运行时发 A 包）
    # ============================================================
    write_bin(os.path.join(OUTPUT_DIR, "01_wrong_side.bin"), bin_a)
    print("01_wrong_side.bin — 同侧包")
    print("  测试: 设备运行 A，OTA 工具发 APP_A.bin")
    print("  预期: 设备拒绝（目标分区必须是对侧）")
    print()

    # ============================================================
    # 02: 截断包（前 50%）
    # ============================================================
    half = len(bin_a) // 2
    truncated = bin_a[:half]
    write_bin(os.path.join(OUTPUT_DIR, "02_truncated.bin"), truncated)
    print("02_truncated.bin — 截断包")
    print(f"  测试: 发送截断到 {half} bytes 的包")
    print("  预期: CRC32 校验失败，拒绝安装")
    print()

    # ============================================================
    # 03: 全零包
    # ============================================================
    zeros = bytearray(len(bin_a))
    write_bin(os.path.join(OUTPUT_DIR, "03_all_zeros.bin"), zeros)
    print("03_all_zeros.bin — 全零包")
    print("  测试: 发送全零包")
    print("  预期: JAL 校验失败（首字节不是 0x6F），拒绝安装")
    print()

    # ============================================================
    # 04: 错误 magic（0xDEADBEEF）
    # ============================================================
    bad_magic = bytearray(bin_a)
    struct.pack_into('<I', bad_magic, 0x4000 + MAGIC_OFFSET, 0xDEADBEEF)
    write_bin(os.path.join(OUTPUT_DIR, "04_wrong_magic.bin"), bad_magic)
    print("04_wrong_magic.bin — 错误 magic")
    print(f"  测试: magic 改为 0xDEADBEEF (原始 0x42594441)")
    print("  预期: link_base 校验失败（magic 不匹配），拒绝安装")
    print()

    # ============================================================
    # 05: 错误 link_base（0x12345678）
    # ============================================================
    bad_link = bytearray(bin_a)
    struct.pack_into('<I', bad_link, 0x4000 + LINK_BASE_OFFSET, 0x12345678)
    write_bin(os.path.join(OUTPUT_DIR, "05_wrong_link_base.bin"), bad_link)
    print("05_wrong_link_base.bin — 错误 link_base")
    print(f"  测试: link_base 改为 0x12345678 (A 应为 0x4000)")
    print("  预期: link_base 校验失败（不匹配目标分区），拒绝安装")
    print()

    # ============================================================
    # 06: 旧格式（无 header，前 16KB 全零 + 固件无 magic/link_base）
    # ============================================================
    old_format = bytearray(bin_a)
    # 清除 magic 和 link_base（模拟旧固件没有这些字段）
    for i in range(0x4000 + MAGIC_OFFSET, 0x4000 + MAGIC_OFFSET + 8):
        old_format[i] = 0x00
    write_bin(os.path.join(OUTPUT_DIR, "06_old_format.bin"), old_format)
    print("06_old_format.bin — 旧格式（无 header）")
    print("  测试: magic=0x00000000, link_base=0x00000000")
    print("  预期: link_base 校验失败（magic 不匹配），拒绝安装")
    print()

    # ============================================================
    # 07: 前半段 0xFF + 后半段正常
    # ============================================================
    half_ff = bytearray(len(bin_a))
    for i in range(len(bin_a) // 2):
        half_ff[i] = 0xFF
    half_ff[len(bin_a) // 2:] = bin_a[len(bin_a) // 2:]
    write_bin(os.path.join(OUTPUT_DIR, "07_half_ff.bin"), half_ff)
    print("07_half_ff.bin — 前半段 0xFF + 后半段正常")
    print("  测试: 向量表和 header 区域被 0xFF 覆盖")
    print("  预期: JAL 校验失败或 CRC32 失败，拒绝安装")
    print()

    # ============================================================
    # 08: A 内容写到 B 偏移（裸镜像拼接错误）
    # ============================================================
    # 这是一个 OTA 镜像，前 16KB 零 + A 的裸镜像内容
    # 但 link_base 被改为 0x22000（伪装成 B 包）
    # 实际内容是 A 的代码（地址基于 0x4000）
    swapped = bytearray(bin_a)
    struct.pack_into('<I', swapped, 0x4000 + LINK_BASE_OFFSET, 0x00022000)
    # 注意：CRC32 不匹配了，因为改了 link_base 但没重算 CRC
    write_bin(os.path.join(OUTPUT_DIR, "08_swapped_ab.bin"), swapped)
    print("08_swapped_ab.bin — A 内容伪装成 B 包")
    print("  测试: 内容是 A（地址基于 0x4000），但 link_base 改为 0x22000")
    print("  预期: CRC32 校验失败（改了 header 没重算 CRC），拒绝安装")
    print()

    # ============================================================
    # 09: 错误 magic + 重算 CRC（CRC 正确，magic 错误）
    # ============================================================
    bad_magic_crc = bytearray(bin_a)
    struct.pack_into('<I', bad_magic_crc, 0x4000 + MAGIC_OFFSET, 0xDEADBEEF)
    # 重算 CRC32（与 patch_crc32.py 逻辑一致）
    fw_start = 0x4000
    fw_data = bytearray(bad_magic_crc[fw_start:])
    for off in range(8, 16):
        fw_data[off] = 0
    crc = crc32_byte(fw_data)
    struct.pack_into('<I', bad_magic_crc, 0x4000 + 0x0C, crc)
    write_bin(os.path.join(OUTPUT_DIR, "09_wrong_magic_crc_ok.bin"), bad_magic_crc)
    print("09_wrong_magic_crc_ok.bin — 错误 magic + CRC 正确")
    print(f"  测试: magic=0xDEADBEEF, CRC32 重算后正确")
    print("  预期: CRC32 通过，link_base 校验失败（magic 不匹配），拒绝安装")
    print()

    # ============================================================
    # 10: 错误 link_base + 重算 CRC（CRC 正确，link_base 错误）
    # ============================================================
    bad_link_crc = bytearray(bin_a)
    struct.pack_into('<I', bad_link_crc, 0x4000 + LINK_BASE_OFFSET, 0x12345678)
    # 重算 CRC32
    fw_data = bytearray(bad_link_crc[fw_start:])
    for off in range(8, 16):
        fw_data[off] = 0
    crc = crc32_byte(fw_data)
    struct.pack_into('<I', bad_link_crc, 0x4000 + 0x0C, crc)
    write_bin(os.path.join(OUTPUT_DIR, "10_wrong_link_base_crc_ok.bin"), bad_link_crc)
    print("10_wrong_link_base_crc_ok.bin — 错误 link_base + CRC 正确")
    print(f"  测试: link_base=0x12345678, CRC32 重算后正确")
    print("  预期: CRC32 通过，link_base 校验失败（不匹配目标分区），拒绝安装")
    print()

    # ============================================================
    # 生成 README
    # ============================================================
    readme = """OTA 错误包测试集
================

用于 ota_final_acceptance_checklist.md 第 7 章验收。

测试方法：
  1. 确保设备正常运行（A 或 B）
  2. 用 OTA 工具发送对应的错误包
  3. 观察设备日志，确认拒绝行为

包清单：

| 文件 | 场景 | 预期结果 | 验收章节 |
|------|------|---------|---------|
| 01_wrong_side.bin | 同侧包（A→A） | 设备拒绝（目标必须是对侧） | 7.1 |
| 02_truncated.bin | 截断包 | CRC32 失败，拒绝 | 7.2 |
| 03_all_zeros.bin | 全零包 | JAL 校验失败，拒绝 | 7.2 |
| 04_wrong_magic.bin | 错误 magic | link_base 校验失败，拒绝 | 7.2 |
| 05_wrong_link_base.bin | 错误 link_base | link_base 不匹配，拒绝 | 7.2 |
| 06_old_format.bin | 旧格式（无 header） | magic 不匹配，拒绝 | 7.3 |
| 07_half_ff.bin | 前半段损坏 | JAL/CRC 失败，拒绝 | 7.2 |
| 08_swapped_ab.bin | A 内容伪装 B | CRC32 失败，拒绝 | 7.2 |

通过标准：
  - 所有错误包必须被拒绝
  - 设备不得因错误包进入异常状态
  - 拒绝后设备应继续正常运行
"""
    with open(os.path.join(OUTPUT_DIR, "README.txt"), 'w', encoding='utf-8') as f:
        f.write(readme)

    print("README.txt — 测试说明")
    print()
    print(f"共生成 8 个错误包 + README.txt，目录: {OUTPUT_DIR}")


if __name__ == '__main__':
    main()
