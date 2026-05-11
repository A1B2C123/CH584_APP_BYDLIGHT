#!/usr/bin/env python3
"""
Generate correct BLE test frames for BYD LED encryption handshake.
Uses BIG-ENDIAN byte order as per protocol specification.
"""

def crc16_modbus(data):
    """Calculate CRC16-Modbus (same as device implementation)"""
    crc = 0xFFFF
    for byte in data:
        crc ^= byte
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc & 0xFFFF

def build_frame(seq, opcode, flags, payload):
    """
    Build a complete frame with header, payload, CRC and tail.

    Frame format (BIG-ENDIAN for multi-byte fields):
      Offset 0-2:   Header (A9 CE 31)
      Offset 3:     Version (0x10)
      Offset 4:     BizID (0x02)
      Offset 5:     Flags
      Offset 6:     SeqID
      Offset 7-8:   Opcode (BIG-ENDIAN)
      Offset 9-10:  Payload Length (BIG-ENDIAN, includes 2-byte CRC)
      Offset 11+:   Payload data
      ...           CRC16 (BIG-ENDIAN)
      Last:         Tail (0x4E)
    """
    pay_crc_len = len(payload) + 2  # payload + 2-byte CRC
    frame_len = 11 + pay_crc_len + 1  # header(11) + payload+crc + tail(1)

    frame = bytearray(frame_len)

    # Header
    frame[0] = 0xA9
    frame[1] = 0xCE
    frame[2] = 0x31

    # Version
    frame[3] = 0x10

    # BizID (authentication)
    frame[4] = 0x02

    # Flags
    frame[5] = flags

    # SeqID
    frame[6] = seq & 0xFF

    # Opcode (BIG-ENDIAN) ✅
    frame[7] = (opcode >> 8) & 0xFF   # High byte first
    frame[8] = opcode & 0xFF          # Low byte second

    # Payload Length (BIG-ENDIAN) ✅
    frame[9] = (pay_crc_len >> 8) & 0xFF  # High byte first
    frame[10] = pay_crc_len & 0xFF         # Low byte second

    # Payload
    if payload:
        frame[11:11+len(payload)] = payload

    # CRC16 (BIG-ENDIAN) ✅
    crc = crc16_modbus(payload)
    crc_offset = 11 + len(payload)
    frame[crc_offset] = (crc >> 8) & 0xFF     # High byte first
    frame[crc_offset + 1] = crc & 0xFF        # Low byte second

    # Tail
    frame[-1] = 0x4E

    return bytes(frame)


# ============================================================
# FRAME A: QUERY_CAP (查询设备能力)
# Opcode: 0x2000
# ============================================================
print("=" * 70)
print("FRAME A: QUERY_CAP (查询设备能力)")
print("=" * 70)

# Payload: Suites TLV
# Type=0x0F, Length=0x0001(BE), Value=0x01(AES-256-GCM)
payload_a = bytes([0x0F, 0x00, 0x01, 0x01])

frame_a = build_frame(
    seq=1,
    opcode=0x2000,  # QUERY_CAP
    flags=0x00,
    payload=payload_a
)

print(f"Length: {len(frame_a)} bytes")
print(f"Hex (copy this to nRF Connect):")
print(f"  {frame_a.hex().upper()}")
print()

# Verify fields
print("Field verification:")
print(f"  [0-2]  Header:    {frame_a[0]:02X} {frame_a[1]:02X} {frame_a[2]:02X}  (expect: A9 CE 31)")
print(f"  [3]    Ver:       {frame_a[3]:02X}                    (expect: 10)")
print(f"  [4]    BizID:     {frame_a[4]:02X}                    (expect: 02)")
print(f"  [5]    Flags:     {frame_a[5]:02X}                    (expect: 00)")
print(f"  [6]    SeqID:     {frame_a[6]:02X}                    (expect: 01)")
print(f"  [7-8]  Opcode:    {frame_a[7]:02X} {frame_a[8]:02X}  (expect: 20 00, value=0x{(frame_a[7]<<8)|frame_a[8]:04X})")
print(f"  [9-10] PayLen:    {frame_a[9]:02X} {frame_a[10]:02X} (expect: 00 04, value={((frame_a[9]<<8)|frame_a[10])})")
print(f"  [11+]  Payload:   {frame_a[11:-3].hex().upper()}")
print(f"  [-3:-1] CRC:      {frame_a[-3]:02X} {frame_a[-2]:02X}")
print(f"  [-1]   Tail:      {frame_a[-1]:02X}                    (expect: 4E)")
print()


# ============================================================
# FRAME B: GW_INIT_CHL (网关初始化信道) ⭐ 核心测试帧
# Opcode: 0x2001
# ============================================================
print("=" * 70)
print("FRAME B: GW_INIT_CHL (网关初始化信道) ⭐")
print("=" * 70)

import os

# Nonce_GW: 16 bytes random (fixed for testing)
nonce_gw = bytes([
    0x91, 0x52, 0x1B, 0x46,
    0x37, 0x26, 0x77, 0xE7,
    0x7E, 0x90, 0x6A, 0xE8,
    0x76, 0x3B, 0xF6, 0xD9
])

# PUB_GW_EPH: P-256 compressed public key (33 bytes)
# This is the generator point G of secp256r1 (for testing)
pub_gw_eph = bytes([
    0x03,  # Compressed, Y is even
    0x6B, 0x17, 0xD1, 0xF2, 0xE1, 0x2C, 0x42, 0x47,
    0xF8, 0xBC, 0xE6, 0xE1, 0x39, 0xA6, 0x75, 0x30,
    0x85, 0xA3, 0xAC, 0x77, 0xFB, 0x14, 0x4A, 0x25,
    0x3C, 0xA4, 0x0B, 0xFC, 0x18, 0x0B, 0x5D, 0x0E
])

# Build TLV payload for GW_INIT_CHL
payload_b = bytearray()

# TLV 1: Nonce_GW (Type=0x01, Len=16 BE, Value=16 bytes)
payload_b.append(0x01)                    # Type
payload_b.extend([0x00, 0x10])            # Length (BE): 16
payload_b.extend(nonce_gw)                # Value: 16 bytes

# TLV 2: PUB_GW_EPH (Type=0x0D, Len=33 BE, Value=33 bytes)
payload_b.append(0x0D)                    # Type
payload_b.extend([0x00, 0x21])            # Length (BE): 33
payload_b.extend(pub_gw_eph)              # Value: 33 bytes

# TLV 3: Suites (Type=0x0F, Len=1 BE, Value=1 byte)
payload_b.append(0x0F)                    # Type
payload_b.extend([0x00, 0x01])            # Length (BE): 1
payload_b.append(0x01)                    # Value: AES-256-GCM suite

payload_b = bytes(payload_b)

frame_b = build_frame(
    seq=2,
    opcode=0x2001,  # GW_INIT_CHL
    flags=0x00,
    payload=payload_b
)

print(f"Length: {len(frame_b)} bytes")
print(f"Hex (copy this to nRF Connect):")
print(f"  {frame_b.hex().upper()}")
print()

# Verify fields
print("Field verification:")
print(f"  [0-2]  Header:    {frame_b[0]:02X} {frame_b[1]:02X} {frame_b[2]:02X}  (expect: A9 CE 31)")
print(f"  [3]    Ver:       {frame_b[3]:02X}                    (expect: 10)")
print(f"  [4]    BizID:     {frame_b[4]:02X}                    (expect: 02)")
print(f"  [5]    Flags:     {frame_b[5]:02X}                    (expect: 00)")
print(f"  [6]    SeqID:     {frame_b[6]:02X}                    (expect: 02)")
print(f"  [7-8]  Opcode:    {frame_b[7]:02X} {frame_b[8]:02X}  (expect: 20 01, value=0x{(frame_b[7]<<8)|frame_b[8]:04X}) ⭐")
opcode_val = (frame_b[7] << 8) | frame_b[8]
paylen_val = (frame_b[9] << 8) | frame_b[10]
print(f"  [9-10] PayLen:    {frame_b[9]:02X} {frame_b[10]:02X} (value={paylen_val}) ⭐")
print(f"  Total frame length: {len(frame_b)} (should be 11 + {paylen_val} + 1 = {11 + paylen_val + 1})")
print()

# Show TLV structure
print("Payload TLV structure:")
pos = 11
while pos < len(frame_b) - 3:  # exclude CRC and tail
    t_type = frame_b[pos]
    t_len = (frame_b[pos+1] << 8) | frame_b[pos+2]
    t_value = frame_b[pos+3:pos+3+t_len]
    print(f"  T=0x{t_type:02X}, L={t_len}, V=[{t_value.hex().upper()}]")
    pos += 3 + t_len


# ============================================================
# FRAME C: AUTH_RESULT (认证结果) - 可选
# Opcode: 0x2006
# ============================================================
print()
print("=" * 70)
print("FRAME C: AUTH_RESULT (认证结果) - 可选")
print("=" * 70)

# Payload: Auth Result TLV
# Type=0x10, Length=0x0001(BE), Value=0x01(SUCCESS)
payload_c = bytes([0x10, 0x00, 0x01, 0x01])

frame_c = build_frame(
    seq=3,
    opcode=0x2006,  # AUTH_RESULT
    flags=0x00,
    payload=payload_c
)

print(f"Length: {len(frame_c)} bytes")
print(f"Hex (copy this to nRF Connect):")
print(f"  {frame_c.hex().upper()}")
print()

print("Field verification:")
print(f"  [7-8]  Opcode:    {frame_c[7]:02X} {frame_c[8]:02X}  (expect: 20 06, value=0x{(frame_c[7]<<8)|frame_c[8]:04X})")
print(f"  [9-10] PayLen:    {frame_c[9]:02X} {frame_c[10]:02X}")


# ============================================================
# SUMMARY
# ============================================================
print()
print("=" * 70)
print("✅ 测试帧汇总（直接复制到 nRF Connect）")
print("=" * 70)
print()
print("📌 Frame A - QUERY_CAP (查询设备能力):")
print(f"   {frame_a.hex().upper()}")
print(f"   长度: {len(frame_a)} 字节")
print()
print("📌 Frame B - GW_INIT_CHL (初始化信道) ⭐:")
print(f"   {frame_b.hex().upper()}")
print(f"   长度: {len(frame_b)} 字节")
print()
print("📌 Frame C - AUTH_RESULT (认证结果) - 可选:")
print(f"   {frame_c.hex().upper()}")
print(f"   长度: {len(frame_c)} 字节")
print()
print("=" * 70)
print("🔑 关键验证点:")
print("  • Opcode 字段必须是: 20 00 / 20 01 / 20 06 (高字节在前!)")
print("  • Payload Length 必须是: 高字节在前 (例如 00 04 不是 04 00)")
print("  • 所有2字节字段都使用 BIG-ENDIAN (大端序)")
print("=" * 70)
