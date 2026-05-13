#!/usr/bin/env python3
"""
验证中文设备名称的UTF-8编码
============================
确保设备名称符合BLE GAP规范（<=21字节）
"""

def verify_device_name():
    print("#" * 80)
    print("#  Chinese Device Name Verification")
    print("#" * 80)

    # 定义名称（UTF-8编码）- 更新为新名称
    name_left = "左车载氛围灯"
    name_right = "右车载氛围灯"

    # 转换为bytes
    bytes_left = name_left.encode('utf-8')
    bytes_right = name_right.encode('utf-8')

    # 转义序列格式（用于C代码）
    hex_left = '\\x' + '\\x'.join('%02x' % b for b in bytes_left)
    hex_right = '\\x' + '\\x'.join('%02x' % b for b in bytes_right)

    print("\n" + "=" * 70)
    print("[LEFT SIDE] Device Name")
    print("=" * 70)
    print("Chinese:    %s" % name_left)
    print("Characters: %d" % len(name_left))
    print("UTF-8:      %s" % bytes_left.hex())
    print("Bytes:      %d" % len(bytes_left))
    print("C escape:   \"%s\"" % hex_left)
    print("Limit:      21 bytes")
    print("Status:     [%s]" % ("OK - within limit" if len(bytes_left) <= 21 else "EXCEEDED!"))

    print("\n" + "=" * 70)
    print("[RIGHT SIDE] Device Name")
    print("=" * 70)
    print("Chinese:    %s" % name_right)
    print("Characters: %d" % len(name_right))
    print("UTF-8:      %s" % bytes_right.hex())
    print("Bytes:      %d" % len(bytes_right))
    print("C escape:   \"%s\"" % hex_right)
    print("Limit:      21 bytes")
    print("Status:     [%s]" % ("OK - within limit" if len(bytes_right) <= 21 else "EXCEEDED!"))

    # 验证每个汉字的编码
    print("\n" + "=" * 70)
    print("[CHARACTER ENCODING DETAILS]")
    print("=" * 70)

    print("\nLeft side (%s):" % name_left)
    for i, char in enumerate(name_left):
        char_bytes = char.encode('utf-8')
        print("  [%d] '%s' -> UTF-8: %s (%d bytes)" % (i+1, char, char_bytes.hex(), len(char_bytes)))

    print("\nRight side (%s):" % name_right)
    for i, char in enumerate(name_right):
        char_bytes = char.encode('utf-8')
        print("  [%d] '%s' -> UTF-8: %s (%d bytes)" % (i+1, char, char_bytes.hex(), len(char_bytes)))

    # 总结
    print("\n" + "=" * 70)
    print("[SUMMARY]")
    print("=" * 70)

    all_ok = (len(bytes_left) <= 21) and (len(bytes_right) <= 21)

    if all_ok:
        print("[OK] Both device names are valid!")
        print("\nConfiguration:")
        print("  BYD_AMBIENT_RIGHT_SIDE = 0  -->  %s (%d bytes)" % (name_left, len(bytes_left)))
        print("  BYD_AMBIENT_RIGHT_SIDE = 1  -->  %s (%d bytes)" % (name_right, len(bytes_right)))
        print("\nC Code (peripheral.c):")
        print("""
#if (BYD_AMBIENT_RIGHT_SIDE)
static uint8_t attDeviceName[GAP_DEVICE_NAME_LEN] = "%s";
#else
static uint8_t attDeviceName[GAP_DEVICE_NAME_LEN] = "%s";
#endif
""" % (hex_left, hex_right))

        print("\nExpected display on car machine:")
        print("  Left device:  %s" % name_left)
        print("  Right device: %s" % name_right)

    else:
        print("[ERROR] Device name exceeds 21-byte limit!")

    return all_ok

if __name__ == "__main__":
    import sys
    try:
        ok = verify_device_name()
        exit(0 if ok else 1)
    except Exception as e:
        print("\n[ERROR] %s" % e)
        import traceback
        traceback.print_exc()
        exit(1)
