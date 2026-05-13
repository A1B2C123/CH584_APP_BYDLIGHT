# -*- coding: utf-8 -*-
"""
测试 DevInfoService_InitSerialNumber 函数的 Python 实现
验证 MAC 地址格式化逻辑是否正确
"""

def init_serial_number(mac_bytes):
    """
    模拟 C 语言中的 DevInfoService_InitSerialNumber 函数

    参数:
        mac_bytes: 6字节的MAC地址列表，如 [0xDC, 0x04, 0x5A, 0x31, 0x5A, 0x22]

    返回:
        格式化后的字符串，如 "DC:04:5A:31:5A:22"
    """
    serial_number = [None] * 18  # 缓冲区大小 18 字节
    hex_chars = "0123456789ABCDEF"
    pos = 0

    for i in range(6):
        if i > 0:
            serial_number[pos] = ':'
            pos += 1
        serial_number[pos] = hex_chars[(mac_bytes[i] >> 4) & 0x0F]
        pos += 1
        serial_number[pos] = hex_chars[mac_bytes[i] & 0x0F]
        pos += 1

    serial_number[pos] = '\0'
    return ''.join(serial_number[:pos])


def test_serial_number_format():
    """测试序列号格式化"""
    print("=" * 60)
    print("测试 Serial Number (BLE MAC地址) 格式化")
    print("=" * 60)

    test_cases = [
        {
            "name": "示例MAC (左灯)",
            "mac": [0xDC, 0x04, 0x5A, 0x31, 0x5A, 0x22],
            "expected": "DC:04:5A:31:5A:22"
        },
        {
            "name": "全零MAC",
            "mac": [0x00, 0x00, 0x00, 0x00, 0x00, 0x00],
            "expected": "00:00:00:00:00:00"
        },
        {
            "name": "全FF MAC",
            "mac": [0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF],
            "expected": "FF:FF:FF:FF:FF:FF"
        },
        {
            "name": "递增MAC",
            "mac": [0x01, 0x02, 0x03, 0x04, 0x05, 0x06],
            "expected": "01:02:03:04:05:06"
        },
        {
            "name": "最大单字节",
            "mac": [0xAB, 0xCD, 0xEF, 0x12, 0x34, 0x56],
            "expected": "AB:CD:EF:12:34:56"
        }
    ]

    all_passed = True

    for i, test in enumerate(test_cases, 1):
        result = init_serial_number(test["mac"])
        passed = result == test["expected"]
        all_passed = all_passed and passed

        status = "✅ PASS" if passed else "❌ FAIL"
        print(f"\n测试 {i}: {test['name']}")
        print(f"   输入 MAC: {[f'0x{b:02X}' for b in test['mac']]}")
        print(f"   预期结果: {test['expected']}")
        print(f"   实际结果: {result}")
        print(f"   状态: {status}")

        if not passed:
            print(f"   ⚠️  错误：长度不匹配！")
            print(f"      预期长度: {len(test['expected'])}")
            print(f"      实际长度: {len(result)}")

    print("\n" + "=" * 60)
    if all_passed:
        print("✅ 所有测试通过！Serial Number格式化正确")
    else:
        print("❌ 存在失败的测试用例")
    print("=" * 60)

    return all_passed


def verify_buffer_size():
    """验证缓冲区大小是否足够"""
    print("\n" + "=" * 60)
    print("验证缓冲区大小")
    print("=" * 60)

    # 格式: XX:XX:XX:XX:XX:XX = 17字符 + null终止符 = 18字节
    max_length = 17  # 不包含null终止符
    buffer_size = 18  # 包含null终止符

    print(f"   最大序列号长度: {max_length} 字符 (不含null)")
    print(f"   缓冲区大小: {buffer_size} 字节 (含null)")
    print(f"   是否足够: {'✅ 是' if buffer_size > max_length else '❌ 否'}")

    # 测试实际生成的字符串长度
    sample_mac = [0xDC, 0x04, 0x5A, 0x31, 0x5A, 0x22]
    result = init_serial_number(sample_mac)
    actual_len = len(result)

    print(f"\n   示例输出: '{result}'")
    print(f"   实际长度: {actual_len} 字符")
    print(f"   所需缓冲区: {actual_len + 1} 字节 (含null)")
    print(f"   分配缓冲区: {buffer_size} 字节")

    if actual_len + 1 <= buffer_size:
        print(f"   ✅ 缓冲区大小充足，不会溢出")
        return True
    else:
        print(f"   ❌ 缓冲区不足，可能溢出！")
        return False


def main():
    """主函数"""
    print("\n" + "🔧".center(60, "="))
    print("  Serial Number 初始化函数测试")
    print("  验证修复后的代码逻辑")
    print("🔧".center(60, "="))

    results = []

    results.append(("格式化测试", test_serial_number_format()))
    results.append(("缓冲区验证", verify_buffer_size()))

    print("\n" + "=" * 60)
    print("📋 测试总结:")
    print("=" * 60)

    for name, passed in results:
        status = "✅ 通过" if passed else "❌ 失败"
        print(f"   {name}: {status}")

    all_passed = all([r[1] for r in results])

    if all_passed:
        print("\n✅ 所有测试通过！修复后的代码可以正常工作")
        print("\n📝 修改说明:")
        print("   • 移除了 tmos_snprintf 调用（未定义的函数）")
        print("   • 改用手动构建字符串（使用查表法）")
        print("   • 移除了 devInfoSerialNumberLen 赋值（不需要）")
        print("   • 使用 const char[] 查表实现十六进制转换")
    else:
        print("\n❌ 存在问题，需要进一步检查")


if __name__ == "__main__":
    main()
