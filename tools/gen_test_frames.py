#!/usr/bin/env python3
"""精确计算 BYD 触摸安全协议的 CRC-16 和帧数据."""

def crc16_modbus(data: bytes) -> int:
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc

def be16(v: int) -> bytes:
    return bytes([(v >> 8) & 0xFF, v & 0xFF])

def build_frame(seq: int, opcode: int, payload: bytes) -> bytes:
    pay_crc_len = len(payload) + 2  # payload + 2-byte CRC
    frame_len = 11 + pay_crc_len + 1
    frame = bytearray(frame_len)
    frame[0]  = 0xA9  # SOF0
    frame[1]  = 0xCE  # SOF1
    frame[2]  = 0x31  # SOF2
    frame[3]  = 0x10  # Ver 1.0
    frame[4]  = 0x02  # BizID = Auth
    frame[5]  = 0x00  # Flags
    frame[6]  = seq
    frame[7:9]   = be16(opcode)
    frame[9:11]  = be16(pay_crc_len)
    frame[11:11+len(payload)] = payload
    crc = crc16_modbus(bytes(frame[11:11+len(payload)]))
    frame[11+len(payload):11+len(payload)+2] = be16(crc)
    frame[-1] = 0x4E  # EOF
    return bytes(frame)

# ============================================================
# 测试帧 1: GW_QUERY_CAP (0x2000) - 18 字节
# ============================================================
# Payload: 0F 00 01 01  (TLV: Type=0x0F, Len=0x0001, Val=0x01)
print("=" * 60)
print("测试帧 1: GW_QUERY_CAP (0x2000)")
print("=" * 60)

QUERY_PAYLOAD = bytes([0x0F, 0x00, 0x01, 0x01])
f1 = build_frame(seq=0x01, opcode=0x2000, payload=QUERY_PAYLOAD)
crc1 = crc16_modbus(QUERY_PAYLOAD)
print(f"帧长度: {len(f1)} 字节")
print(f"CRC-16(Modbus): 0x{crc1:04X} ({crc1:#06d})")
print(f"CRC-16 字节序(大端): {crc1 >> 8:02X} {crc1 & 0xFF:02X}")
print(f"Hex 字符串:")
print(f"  {f1.hex().upper()}")
print()
print("逐字节解析:")
for i in range(len(f1)):
    field = ""
    if i == 0: field = "SOF[0]"
    elif i == 1: field = "SOF[1]"
    elif i == 2: field = "SOF[2]"
    elif i == 3: field = "Ver"
    elif i == 4: field = "BizID"
    elif i == 5: field = "Flags"
    elif i == 6: field = "SeqID"
    elif i == 7: field = "Opcode[0]"
    elif i == 8: field = "Opcode[1]"
    elif i == 9: field = "PayLen[0]"
    elif i == 10: field = "PayLen[1]"
    elif i == 11: field = "Payload[0]=Type"
    elif i == 12: field = "Payload[1]=LenHi"
    elif i == 13: field = "Payload[2]=LenLo"
    elif i == 14: field = "Payload[3]=Val"
    elif i == 15: field = "CRC[0]"
    elif i == 16: field = "CRC[1]"
    elif i == 17: field = "EOF"
    print(f"  [{i:2d}] 0x{f1[i]:02X}  {field}")

print()
print(f"Opcode = 0x{f1[7]:02X}{f1[8]:02X} = 0x{ (f1[7]<<8)|f1[8] :04X}  (应为 0x2000)")
print(f"PayLen = 0x{f1[9]:02X}{f1[10]:02X} = { (f1[9]<<8)|f1[10] }  (应为 6 = 4B payload + 2B CRC)")
print(f"CRC    = 0x{f1[15]:02X}{f1[16]:02X} = 0x{ (f1[15]<<8)|f1[16] :04X}  (应为 0x3D80)")
print(f"EOF    = 0x{f1[17]:02X}  (应为 0x4E)")

# ============================================================
# 测试帧 2: GW_INIT_CHL (0x2001) - 69 字节
# ============================================================
print()
print("=" * 60)
print("测试帧 2: GW_INIT_CHL (0x2001) - 完整版")
print("=" * 60)

# Nonce_GW: 16 字节随机数 (示例值)
nonce_gw = bytes([
    0x91, 0x52, 0x1B, 0x46, 0x37, 0x26, 0x77, 0xE7,
    0x7E, 0x79, 0x06, 0xAE, 0x87, 0x63, 0xBF, 0x6D
])
# PUB_GW_EPH: 33 字节压缩公钥 (示例 secp256r1 点, Y 奇偶性 = 奇数 → 前缀 0x03)
pub_gw_eph = bytes([
    0x03,
    0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47,
    0xF8, 0xBC, 0xE6, 0xE1, 0x39, 0xA6, 0x75, 0x30,
    0x85, 0xA3, 0xAC, 0x77, 0xFB, 0x14, 0x4A, 0x25,
    0x3C, 0xA4, 0x0B, 0xFC, 0x18, 0x0B, 0xD0, 0xE5
])
# Suites: 0x01 (AES-256-GCM)
suites = bytes([0x01])

# 构建 TLV payload
init_payload = bytearray()
init_payload.append(0x01)           # T=0x01 Nonce_GW
init_payload.extend(be16(len(nonce_gw)))  # L=16
init_payload.extend(nonce_gw)

init_payload.append(0x0D)           # T=0x0D PUB_GW_EPH
init_payload.extend(be16(len(pub_gw_eph)))  # L=33
init_payload.extend(pub_gw_eph)

init_payload.append(0x0F)           # T=0x0F Suites
init_payload.extend(be16(len(suites)))     # L=1
init_payload.extend(suites)

f2 = build_frame(seq=0x02, opcode=0x2001, payload=bytes(init_payload))
crc2 = crc16_modbus(bytes(init_payload))
print(f"帧长度: {len(f2)} 字节")
print(f"Payload 长度: {len(init_payload)} 字节")
print(f"CRC-16(Modbus): 0x{crc2:04X}")
print()
print("Payload 分解:")
pos = 0
print(f"  TLV 1: Type=0x{init_payload[pos]:02X} (Nonc GW)")
pos += 1; ll = (init_payload[pos]<<8)|init_payload[pos+1]; pos+=2
print(f"         Len={ll} ({ll} 字节)")
print(f"         Nonce_GW: {bytes(init_payload[pos:pos+ll]).hex().upper()}")
pos += ll
print(f"  TLV 2: Type=0x{init_payload[pos]:02X} (PUB GW EPH)")
pos += 1; ll = (init_payload[pos]<<8)|init_payload[pos+1]; pos+=2
print(f"         Len={ll} ({ll} 字节)")
print(f"         PUB_GW_EPH: {bytes(init_payload[pos:pos+ll]).hex().upper()}")
pos += ll
print(f"  TLV 3: Type=0x{init_payload[pos]:02X} (Suites)")
pos += 1; ll = (init_payload[pos]<<8)|init_payload[pos+1]; pos+=2
print(f"         Len={ll}")
print(f"         Suites=0x{init_payload[pos]:02X}")
print()
print(f"Opcode = 0x{f2[7]:02X}{f2[8]:02X} = 0x{ (f2[7]<<8)|f2[8] :04X}  (应为 0x2001)")
print(f"PayLen = 0x{f2[9]:02X}{f2[10]:02X} = { (f2[9]<<8)|f2[10] }")
print(f"  (应为 {len(init_payload)+2} = {len(init_payload)}B payload + 2B CRC)")
print()
print(f"Hex 字符串 (完整 69 字节):")
print(f"  {f2.hex().upper()}")

# ============================================================
# 测试帧 3: GW_INIT_CHL 无 Suites TLV (最小版) - 36 字节
# ============================================================
print()
print("=" * 60)
print("测试帧 3: GW_INIT_CHL (0x2001) - 最小版 无Suites - 36 字节")
print("=" * 60)

minimal_payload = bytearray()
minimal_payload.append(0x01)           # T=0x01 Nonce_GW
minimal_payload.extend(be16(len(nonce_gw)))  # L=16
minimal_payload.extend(nonce_gw)
minimal_payload.append(0x0D)           # T=0x0D PUB_GW_EPH
minimal_payload.extend(be16(len(pub_gw_eph)))  # L=33
minimal_payload.extend(pub_gw_eph)

f3 = build_frame(seq=0x02, opcode=0x2001, payload=bytes(minimal_payload))
crc3 = crc16_modbus(bytes(minimal_payload))
print(f"帧长度: {len(f3)} 字节")
print(f"CRC-16(Modbus): 0x{crc3:04X}")
print()
print(f"Hex 字符串:")
print(f"  {f3.hex().upper()}")

# ============================================================
# 测试帧 4: GW_INIT_CHL 仅 Nonce (无公钥) - 28 字节
# ============================================================
print()
print("=" * 60)
print("测试帧 4: GW_INIT_CHL (0x2001) - 仅 Nonce_GW - 28 字节")
print("  (无 PUB_GW_EPH 和 Suites, 用于快速测试解析逻辑)")
print("=" * 60)

nonce_only_payload = bytearray()
nonce_only_payload.append(0x01)
nonce_only_payload.extend(be16(16))
nonce_only_payload.extend(nonce_gw)

f4 = build_frame(seq=0x02, opcode=0x2001, payload=bytes(nonce_only_payload))
crc4 = crc16_modbus(bytes(nonce_only_payload))
print(f"帧长度: {len(f4)} 字节")
print(f"CRC-16(Modbus): 0x{crc4:04X}")
print(f"Hex 字符串:")
print(f"  {f4.hex().upper()}")
print()
print(f"Opcode = 0x{f4[7]:02X}{f4[8]:02X} = 0x{ (f4[7]<<8)|f4[8] :04X}  (应为 0x2001)")
print(f"PayLen = 0x{f4[9]:02X}{f4[10]:02X} = { (f4[9]<<8)|f4[10] }  (应为 18 = 16B Nonce + 2B CRC)")

# ============================================================
# 验证 CRC 计算
# ============================================================
print()
print("=" * 60)
print("CRC 验证 (已知值对比)")
print("=" * 60)
test_data = bytes([0x0F, 0x00, 0x01, 0x01])
expected_crc = 0x3D80
calc_crc = crc16_modbus(test_data)
print(f"测试数据: {test_data.hex().upper()}")
print(f"计算 CRC: 0x{calc_crc:04X}")
print(f"期望 CRC: 0x{expected_crc:04X}")
print(f"匹配: {'✅ YES' if calc_crc == expected_crc else '❌ NO'}")
