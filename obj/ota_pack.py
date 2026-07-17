#!/usr/bin/env python3
"""
ota_pack.py — BYD OTA 升级包打包（真 A/B 双分区）

用法: cd obj && python ota_pack.py

前提: 已执行构建，APP_A.bin / APP_B.bin / APP_A.bin.tmp / APP_B.bin.tmp 已生成

打包前校验:
  1. 裸镜像 (.bin.tmp) 存在
  2. OTA 镜像 (.bin) 存在
  3. magic = 0x42594441 ("BYDA") at offset 0x10
  4. link_base: A=0x4000, B=0x22000 at offset 0x14
  5. MD5_A ≠ MD5_B
  6. ModelID 与 devinfo_service.c 一致
  7. zip 根目录文件集合精确等于 3 个预期文件
  8. Config.xml 回读校验: ModelID / FileName / MD5 全匹配

输出: ota升级包/{version}_{side}.zip
"""

import os
import sys
import struct
import hashlib
import shutil
import zipfile
import re
import xml.etree.ElementTree as ET

# ============================================================
# 常量
# ============================================================
OTA_MAGIC = 0x42594441
MAGIC_OFFSET = 0x10
LINK_BASE_OFFSET = 0x14

SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJ_ROOT = os.path.dirname(SCRIPT_DIR)
CONFIG_H = os.path.join(PROJ_ROOT, "HAL", "include", "CONFIG.h")
DEVINFO_C = os.path.join(PROJ_ROOT, "Profile", "devinfo_service.c")
OUTPUT_BASE = os.path.join(PROJ_ROOT, "ota升级包")


def parse_config(config_path):
    """从 CONFIG.h 提取版本号和左右侧"""
    version = None
    right_side = None

    with open(config_path, 'r', encoding='utf-8', errors='ignore') as f:
        for line in f:
            m = re.search(r'#define\s+BYD_FIRMWARE_VERSION\s+"([^"]+)"', line)
            if m:
                version = m.group(1)
            m = re.search(r'#define\s+BYD_AMBIENT_RIGHT_SIDE\s+(\d+)', line)
            if m:
                right_side = int(m.group(1))

    if not version:
        print("错误: 未找到 BYD_FIRMWARE_VERSION")
        sys.exit(1)
    if right_side is None:
        print("错误: 未找到 BYD_AMBIENT_RIGHT_SIDE")
        sys.exit(1)

    side = "RIGHT" if right_side == 1 else "LEFT"
    return version, side, right_side


def parse_model_id(devinfo_path, right_side):
    """从 devinfo_service.c 提取 ModelID，并与推导值比对"""
    # 推导值
    expected = "0x167501" if right_side == 1 else "0x780B73"

    # 从源码提取
    found_model = None
    in_right_block = None

    with open(devinfo_path, 'r', encoding='utf-8', errors='ignore') as f:
        for line in f:
            # 检测 #if (BYD_AMBIENT_RIGHT_SIDE) 分支
            if re.search(r'#if\s*\(?\s*BYD_AMBIENT_RIGHT_SIDE\s*\)?', line):
                in_right_block = True
            elif re.search(r'#else', line) and in_right_block is True:
                in_right_block = False
            elif re.search(r'#endif', line) and in_right_block is not None:
                in_right_block = None

            # 提取 ModelNumber 值
            m = re.search(r'devInfoModelNumber\[\]\s*=\s*"(0x[0-9a-fA-F]+)"', line)
            if m:
                if in_right_block == (right_side == 1):
                    found_model = m.group(1)

    if not found_model:
        print(f"警告: 未能从 devinfo_service.c 提取 ModelID，使用推导值 {expected}")
        return expected

    # 一致性校验
    if found_model.lower() != expected.lower():
        print(f"错误: ModelID 不一致")
        print(f"  devinfo_service.c: {found_model}")
        print(f"  推导值 (side={'RIGHT' if right_side else 'LEFT'}): {expected}")
        print(f"  可能原因: devinfo_service.c 修改了型号但脚本未同步")
        sys.exit(1)

    return found_model


def read_uint32_le(filepath, offset):
    """从文件指定偏移读 4 字节小端整数"""
    with open(filepath, 'rb') as f:
        f.seek(offset)
        data = f.read(4)
        if len(data) < 4:
            return None
        return struct.unpack('<I', data)[0]


def md5_file(filepath):
    """计算文件 MD5"""
    h = hashlib.md5()
    with open(filepath, 'rb') as f:
        while True:
            chunk = f.read(8192)
            if not chunk:
                break
            h.update(chunk)
    return h.hexdigest()


def validate_bin(bin_path, expected_magic, expected_link_base, label):
    """校验裸镜像的 magic 和 link_base"""
    if not os.path.exists(bin_path):
        print(f"错误: {label} 不存在: {bin_path}")
        return False

    fsize = os.path.getsize(bin_path)
    if fsize < LINK_BASE_OFFSET + 4:
        print(f"错误: {label} 文件太小 ({fsize} bytes)")
        return False

    magic = read_uint32_le(bin_path, MAGIC_OFFSET)
    link_base = read_uint32_le(bin_path, LINK_BASE_OFFSET)

    print(f"  {label}: magic=0x{magic:08X} link_base=0x{link_base:08X}")

    if magic != expected_magic:
        print(f"  错误: magic 不匹配 (期望 0x{expected_magic:08X})")
        return False

    if link_base != expected_link_base:
        print(f"  错误: link_base 不匹配 (期望 0x{expected_link_base:08X})")
        return False

    return True


def validate_config_xml(xml_path, expected_model_id, expected_name_a, expected_md5_a,
                        expected_name_b, expected_md5_b):
    """回读 Config.xml 校验所有字段"""
    try:
        tree = ET.parse(xml_path)
        root = tree.getroot()
    except ET.ParseError as e:
        print(f"  错误: Config.xml 解析失败: {e}")
        return False

    # 校验 ModelID
    model_elem = root.find('ModelID')
    if model_elem is None or model_elem.text.strip() != expected_model_id:
        actual = model_elem.text.strip() if model_elem is not None else "(缺失)"
        print(f"  错误: Config.xml ModelID={actual} (期望 {expected_model_id})")
        return False

    # 校验 MD5 节点
    md5_elems = root.findall('MD5')
    if len(md5_elems) != 2:
        print(f"  错误: Config.xml MD5 节点数量={len(md5_elems)} (期望 2)")
        return False

    checks = [
        (expected_name_a, expected_md5_a),
        (expected_name_b, expected_md5_b),
    ]
    for expected_name, expected_md5 in checks:
        found = False
        for elem in md5_elems:
            fname = elem.get('FileName', '')
            md5_val = elem.text.strip() if elem.text else ''
            if fname == expected_name:
                found = True
                if md5_val != expected_md5:
                    print(f"  错误: Config.xml {fname} MD5={md5_val}")
                    print(f"        实际文件 MD5={expected_md5}")
                    return False
                break
        if not found:
            print(f"  错误: Config.xml 缺少 FileName={expected_name} 的 MD5 节点")
            return False

    return True


def main():
    print("=== BYD OTA 打包 ===\n")

    # ============================================================
    # Step 1: 读取版本号、左右侧、ModelID
    # ============================================================
    version, side, right_side = parse_config(CONFIG_H)
    model_id = parse_model_id(DEVINFO_C, right_side)

    print(f"  版本:    {version}")
    print(f"  侧:      {side}")
    print(f"  ModelID: {model_id}")

    # ============================================================
    # Step 2: 文件路径
    # ============================================================
    bin_a_ota = os.path.join(SCRIPT_DIR, "APP_A.bin")
    bin_b_ota = os.path.join(SCRIPT_DIR, "APP_B.bin")
    bin_a_raw = os.path.join(SCRIPT_DIR, "APP_A.bin.tmp")
    bin_b_raw = os.path.join(SCRIPT_DIR, "APP_B.bin.tmp")

    # ============================================================
    # Step 3: 校验裸镜像 header
    # ============================================================
    print("\n=== Header 校验（裸镜像） ===")

    ok = True
    if not validate_bin(bin_a_raw, OTA_MAGIC, 0x4000, "APP_A.bin.tmp"):
        ok = False
    if not validate_bin(bin_b_raw, OTA_MAGIC, 0x22000, "APP_B.bin.tmp"):
        ok = False

    if not ok:
        sys.exit(1)

    print("  magic + link_base 校验通过")

    # ============================================================
    # Step 4: 检查 OTA 镜像存在
    # ============================================================
    for path, label in [(bin_a_ota, "APP_A.bin"), (bin_b_ota, "APP_B.bin")]:
        if not os.path.exists(path):
            print(f"\n错误: OTA 镜像不存在: {path}")
            sys.exit(1)

    size_a = os.path.getsize(bin_a_ota)
    size_b = os.path.getsize(bin_b_ota)
    print(f"\n  APP_A.bin: {size_a} bytes")
    print(f"  APP_B.bin: {size_b} bytes")

    # ============================================================
    # Step 5: 校验 MD5 不同
    # ============================================================
    md5_a = md5_file(bin_a_ota)
    md5_b = md5_file(bin_b_ota)

    print(f"\n=== MD5 校验 ===")
    print(f"  A: {md5_a}")
    print(f"  B: {md5_b}")

    if md5_a == md5_b:
        print("  错误: APP_A.bin 和 APP_B.bin 的 MD5 相同")
        print("    可能原因: 两个包是同一份固件（链接基址相同）")
        sys.exit(1)

    print("  MD5 不同校验通过")

    # ============================================================
    # Step 6: 准备打包目录
    # ============================================================
    name_a = f"{version}_A.bin"
    name_b = f"{version}_B.bin"
    dir_name = f"{version}_{side}"
    pack_dir = os.path.join(OUTPUT_BASE, dir_name)
    zip_file = os.path.join(OUTPUT_BASE, f"{dir_name}.zip")

    os.makedirs(pack_dir, exist_ok=True)

    shutil.copy2(bin_a_ota, os.path.join(pack_dir, name_a))
    shutil.copy2(bin_b_ota, os.path.join(pack_dir, name_b))

    # ============================================================
    # Step 7: 生成 Config.xml
    # ============================================================
    config_xml = f"""<Configure>
  <ModelID Used="true">{model_id}</ModelID>
  <MD5 Used="true" FileName="{name_a}">{md5_a}</MD5>
  <MD5 Used="true" FileName="{name_b}">{md5_b}</MD5>
</Configure>"""

    config_path = os.path.join(pack_dir, "Config.xml")
    with open(config_path, 'w', encoding='utf-8') as f:
        f.write(config_xml)

    print(f"\n=== Config.xml ===")
    print(config_xml)

    # ============================================================
    # Step 8: Config.xml 回读校验
    # ============================================================
    print(f"\n=== Config.xml 回读校验 ===")
    if not validate_config_xml(config_path, model_id, name_a, md5_a, name_b, md5_b):
        shutil.rmtree(pack_dir, ignore_errors=True)
        sys.exit(1)
    print("  ModelID / FileName / MD5 全匹配")

    # ============================================================
    # Step 9: 打包 zip（文件在根目录）
    # ============================================================
    if os.path.exists(zip_file):
        os.remove(zip_file)

    with zipfile.ZipFile(zip_file, 'w', zipfile.ZIP_DEFLATED) as zf:
        for fname in [name_a, name_b, "Config.xml"]:
            fpath = os.path.join(pack_dir, fname)
            zf.write(fpath, fname)

    # ============================================================
    # Step 10: 验证 zip 内容（精确文件集合）
    # ============================================================
    expected_files = {name_a, name_b, "Config.xml"}

    print(f"\n=== zip 校验 ===")
    with zipfile.ZipFile(zip_file, 'r') as zf:
        actual_files = set(zf.namelist())
        print(f"  预期: {sorted(expected_files)}")
        print(f"  实际: {sorted(actual_files)}")

        # 检查无子目录
        for n in actual_files:
            if '/' in n or '\\' in n:
                print(f"  错误: zip 内包含子目录: {n}")
                sys.exit(1)

        # 精确文件集合校验
        if actual_files != expected_files:
            extra = actual_files - expected_files
            missing = expected_files - actual_files
            if extra:
                print(f"  错误: zip 内多余文件: {extra}")
            if missing:
                print(f"  错误: zip 内缺少文件: {missing}")
            sys.exit(1)

    print("  文件集合精确匹配")

    # 清理临时目录
    shutil.rmtree(pack_dir, ignore_errors=True)

    zip_size = os.path.getsize(zip_file)
    print(f"\n=== 完成 ===")
    print(f"  输出: {zip_file}")
    print(f"  大小: {zip_size} bytes")
    print(f"")
    print(f"  包内容:")
    print(f"    {name_a} (link_base=0x4000, md5={md5_a})")
    print(f"    {name_b} (link_base=0x22000, md5={md5_b})")
    print(f"    Config.xml (ModelID={model_id})")


if __name__ == '__main__':
    main()
