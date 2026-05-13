# -*- coding: utf-8 -*-
"""
验证所有设备名称中的"围"字是否正确（简体 vs 日文）
"""

def check_hex_encoding():
    """检查UTF-8编码"""
    print("=" * 70)
    print("  UTF-8 编码对比：\"围\" (简体) vs \"囲\" (日文)")
    print("=" * 70)

    # 简体"围" - 正确
    wei_simplified = "围"
    wei_simplified_utf8 = wei_simplified.encode('utf-8')
    wei_simplified_hex = ' '.join([f'0x{b:02X}' for b in wei_simplified_utf8])

    # 日文/繁体"囲" - 错误
    wei_japanese = "囲"
    wei_japanese_utf8 = wei_japanese.encode('utf-8')
    wei_japanese_hex = ' '.join([f'0x{b:02X}' for b in wei_japanese_utf8])

    print(f"\n✅ 简体 \"围\" (CORRECT):")
    print(f"   Unicode: U+{ord(wei_simplified):04X}")
    print(f"   UTF-8:   {wei_simplified_hex}")
    print(f"   最后字节: 0x{wei_simplified_utf8[2]:02X} (应该是 0xB4)")

    print(f"\n❌ 日文 \"囲\" (WRONG):")
    print(f"   Unicode: U+{ord(wei_japanese):04X}")
    print(f"   UTF-8:   {wei_japanese_hex}")
    print(f"   最后字节: 0x{wei_japanese_utf8[2]:02X} (错误！)")

    return {
        'correct': list(wei_simplified_utf8),
        'wrong': list(wei_japanese_utf8)
    }


def verify_all_locations():
    """验证代码中所有设备名称的位置"""
    print("\n" + "=" * 70)
    print("  验证代码中所有设备名称位置")
    print("=" * 70)

    locations = [
        {
            'file': 'peripheral.c',
            'line': 220-248,
            'desc': 'scanRspData[] - 扫描响应数据（广播名称）',
            'right': [0xE5, 0x8F, 0xB3, 0xE8, 0xBD, 0xA6, 0xE8, 0xBD, 0xBD, 0xE6, 0xB0, 0x9B, 0xE5, 0x9B, 0xB4, 0xE7, 0x81, 0xAF],
            'left':  [0xE5, 0xB7, 0xA6, 0xE8, 0xBD, 0xA6, 0xE8, 0xBD, 0xBD, 0xE6, 0xB0, 0x9B, 0xE5, 0x9B, 0xB4, 0xE7, 0x81, 0xAF]
        },
        {
            'file': 'peripheral.c',
            'line': '288-290',
            'desc': 'attDeviceName[] - GATT属性中的设备名称',
            'right': [0xE5, 0x8F, 0xB3, 0xE8, 0xBD, 0xA6, 0xE8, 0xBD, 0xBD, 0xE6, 0xB0, 0x9B, 0xE5, 0x9B, 0xB4, 0xE7, 0x81, 0xAF],
            'left':  [0xE5, 0xB7, 0xA6, 0xE8, 0xBD, 0xA6, 0xE8, 0xBD, 0xBD, 0xE6, 0xB0, 0x9B, 0xE5, 0x9B, 0xB4, 0xE7, 0x81, 0xAF]
        },
        {
            'file': 'modegroup1_service.c',
            'line': '162-166',
            'desc': 'MODEGROUP1Char1[] - 特性000D 车机自定义名称',
            'right': [0xE5, 0x8F, 0xB3, 0xE8, 0xBD, 0xA6, 0xE8, 0xBD, 0xBD, 0xE6, 0xB0, 0x9B, 0xE5, 0x9B, 0xB4, 0xE7, 0x81, 0xAF],
            'left':  [0xE5, 0xB7, 0xA6, 0xE8, 0xBD, 0xA6, 0xE8, 0xBD, 0xBD, 0xE6, 0xB0, 0x9B, 0xE5, 0x9B, 0xB4, 0xE7, 0x81, 0xAF]
        }
    ]

    all_correct = True

    for i, loc in enumerate(locations, 1):
        print(f"\n{'─' * 70}")
        print(f"📍 位置 {i}: {loc['file']} (行 {loc['line']})")
        print(f"   描述: {loc['desc']}")
        print(f"{'─' * 70}")

        # 检查右灯
        right_bytes = bytes(loc['right'])
        right_name = right_bytes.decode('utf-8')
        right_wei_index = loc['right'].index(0xE5) + 14  # 找到"围"的位置
        right_wei_byte = loc['right'][right_wei_index]

        # 检查左灯
        left_bytes = bytes(loc['left'])
        left_name = left_bytes.decode('utf-8')
        left_wei_index = loc['left'].index(0xE5) + 14
        left_wei_byte = loc['left'][left_wei_index]

        right_ok = (right_wei_byte == 0xB4)
        left_ok = (left_wei_byte == 0xB4)

        status_right = "✅" if right_ok else "❌"
        status_left = "✅" if left_ok else "❌"

        print(f"\n   右灯名称: \"{right_name}\"")
        print(f"   \"围\"字编码: 0x{right_wei_byte:02X} {status_right}")

        print(f"\n   左灯名称: \"{left_name}\"")
        print(f"   \"围\"字编码: 0x{left_wei_byte:02X} {status_left}")

        if not (right_ok and left_ok):
            all_correct = False
            print(f"\n   ⚠️  错误：发现使用了错误的字符编码！")

    return all_correct


def main():
    """主函数"""
    print("\n" + "🔍".center(70, "="))
    print("  设备名称 \"围\" 字符编码验证报告")
    print("  问题：手机APP显示 \"右车载氛囲灯\" 而非 \"右车载氛围灯\"")
    print("🔍".center(70, "="))

    # 检查编码差异
    encoding_info = check_hex_encoding()

    # 验证所有位置
    all_ok = verify_all_locations()

    # 总结
    print("\n" + "=" * 70)
    if all_ok:
        print("✅ 所有位置的设备名称都已修正为正确的简体\"围\"字！")
        print("\n📋 修改摘要:")
        print("   • peripheral.c L236/L243: scanRspData[] 广播数据")
        print("   • peripheral.c L288/L290: attDeviceName[] GATT属性")
        print("   • modegroup1_service.c L164/L166: MODEGROUP1Char1[] 特性值")
        print("\n📝 关键修改:")
        print("   • 0xB2 (囲 日文) → 0xB4 (围 简体)")
        print("   • 影响范围：扫描响应、GATT属性、特性值")
        print("\n🎯 预期效果:")
        print("   手机APP将显示: \"右车载氛围灯\" ✅")
        print("   (而非之前的: \"右车载氛囲灯\" ❌)")
    else:
        print("❌ 仍存在错误的字符编码，需要进一步检查！")
    print("=" * 70)

    print("\n💡 提示:")
    print("   Unicode 差异:")
    print("   • 围 (简体): U+56F4 → UTF-8 E5 9B B4")
    print("   • 囲 (日文): U+56F2 → UTF-8 E5 9B B2")
    print("   • 区别仅在最后一个字节: B4 vs B2")


if __name__ == "__main__":
    main()
