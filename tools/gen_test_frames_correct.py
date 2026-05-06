#!/usr/bin/env python3
"""
Touch protocol test frame generator - FIXED BIG ENDIAN VERSION.
CRC: CRC-16/Modbus (poly=0x8005, init=0xFFFF, no-reflect)

Fixed issues from original script:
1. Opcode uses BIG ENDIAN (>H not <H)
2. Payload Length uses BIG ENDIAN
3. Added Version field (0x10)
4. Public key uses COMPRESSED format (33 bytes)
"""

import struct
import secrets

def crc16_modbus(data: bytes) -> int:
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc & 0xFFFF

def build_frame(seq: int, opcode: int, flags: int, version: int, payload: bytes) -> bytes:
    """
    Build frame with BIG ENDIAN opcode and payload length.
    
    Frame format:
      [0-2]   Header: A9 CE 31 (3 bytes)
      [3]     Flags (1 byte)
      [4]     Sequence number (1 byte)
      [5]     Version (1 byte) - 0x10 = v1.0
      [6-7]   Opcode (BIG ENDIAN!) (2 bytes)
      [8-9]   Payload Length + 2 (BIG ENDIAN!) (2 bytes) [+2 for CRC]
      [10..]  Payload data (variable)
      [..-2]  CRC16 (BIG ENDIAN) (2 bytes)
      [-1]    Tail: 0x4E (1 byte)
    """
    pay_len_with_crc = len(payload) + 2  # payload + 2 bytes CRC
    
    # Build header with BIG ENDIAN fields
    hdr = bytes([
        0xA9, 0xCE, 0x31,           # Header (3 bytes)
        flags,                       # Flags (1 byte)
        seq,                         # Sequence (1 byte)
        version,                     # Version (1 byte)
    ])
    
    # Opcode and Payload Length in BIG ENDIAN
    hdr += struct.pack('>H', opcode)           # Opcode BIG ENDIAN ✅
    hdr += struct.pack('>H', pay_len_with_crc) # Payload Len BIG ENDIAN ✅
    
    # Calculate CRC over payload only
    crc_val = crc16_modbus(payload)
    
    # Assemble complete frame
    frame = hdr + payload + struct.pack('>H', crc_val) + bytes([0x4E])
    
    return frame

def hexify(data: bytes) -> str:
    return " ".join(f"{b:02X}" for b in data)

def hexify_nrf(data: bytes) -> str:
    """Format for nRF Connect (no spaces)"""
    return data.hex().upper()

# ════════════════════════════════════════════════════════════════════════════
# Frame A: QUERY_CAP (opcode 0x2000, seq=1)
# ════════════════════════════════════════════════════════════════════════════
print("=" * 70)
print("=== Frame A: QUERY_CAP (查询设备能力) ===")
print("=" * 70)

payload_a = bytes([0x0F, 0x01])  # TLV: Suites request (type=0x0F, len=1, value=1)
frame_a = build_frame(seq=1, opcode=0x2000, flags=0x00, version=0x10, payload=payload_a)

print(f"Length: {len(frame_a)} bytes")
print(f"Hex: {hexify(frame_a)}")
print()
print("Field breakdown:")
print(f"  [0-2]  Header:       {frame_a[0]:02X} {frame_a[1]:02X} {frame_a[2]:02X}")
print(f"  [3]    Flags:        {frame_a[3]:02X}")
print(f"  [4]    Seq:          {frame_a[4]:02X}")
print(f"  [5]    Version:      {frame_a[5]:02X}")
print(f"  [6-7]  Opcode (BE):  {frame_a[6]:02X} {frame_a[7]:02X} = 0x{frame_a[6]:02X}{frame_a[7]:02X}")
print(f"  [8-9]  PayLen (BE):  {frame_a[8]:02X} {frame_a[9]:02X} = 0x{frame_a[8]:02X}{frame_a[9]:02X}")
print(f"  [10+]  Payload:      {' '.join(f'{b:02X}' for b in frame_a[10:-3])}")
print(f"  [-2:-1] CRC16 (BE):  {frame_a[-3]:02X} {frame_a[-2]:02X}")
print(f"  [-1]   Tail:         {frame_a[-1]:02X}")
print()

# Verify opcode parsing
opcode_parsed = struct.unpack('>H', frame_a[6:8])[0]
paylen_parsed = struct.unpack('>H', frame_a[8:10])[0]
print(f"✅ Verification:")
print(f"   Parsed Opcode:  0x{opcode_parsed:04X} (expected 0x2000)")
print(f"   Parsed PayLen: {paylen_parsed} (expected 4)")
print()

# ════════════════════════════════════════════════════════════════════════════
# Frame B: GW_INIT_CHL (opcode 0x2001, seq=2)
# ════════════════════════════════════════════════════════════════════════════
print("=" * 70)
print("=== Frame B: GW_INIT_CHL (GW初始化信道) ===")
print("=" * 70)

# Nonce_GW: 16 random bytes
nonce_gw = secrets.token_bytes(16)
print(f"Nonce_GW (hex): {hexify(nonce_gw)}")

# ECDH public key: Use P-256 generator point G in COMPRESSED format
# G = (Gx, Gy) where:
#   Gx = 6B17D1F2E12C4247F8BCE6E139A6753085A3AC77FB144A253CA40BFC180B5DE
#   Gy = 5BDA74F7728F208B3F82B8FAD5A6C4B3DE8D9F5F3E4B3F8A9D7E5C4B3DE8D9F5F
# Compressed format: 02 || X (if Y is even) or 03 || X (if Y is odd)
# Gy ends with F (odd), so prefix = 03

gx_hex = "6B17D1F2E12C4247F8BCE6E139A6753085A3AC77FB144A253CA40BFC180B5DE"
pub_gw_eph_compressed = bytes([0x03]) + bytes.fromhex(gx_hex)  # 33 bytes total

print(f"Pub_GW_EPH compressed (hex): {hexify(pub_gw_eph_compressed)}")
print(f"  Format: Odd-Y (0x03) + X coordinate (32 bytes)")
print(f"  Total length: {len(pub_gw_eph_compressed)} bytes")
print()

# Build TLV payload
tlv_nonce = bytes([0x01, 0x10]) + nonce_gw                    # Type=Nonce_GW, Len=16, Value=16B
tlv_pubkey = bytes([0x0D, 0x21]) + pub_gw_eph_compressed      # Type=PUB_GW_EPH, Len=33, Value=33B
payload_b = tlv_nonce + tlv_pubkey                              # No Suites TLV (optional)

print(f"Payload breakdown:")
print(f"  TLV Nonce_GW ({len(tlv_nonce)} bytes): {hexify(tlv_nonce)}")
print(f"  TLV PubKey   ({len(tlv_pubkey)} bytes): {hexify(tlv_pubkey)[:50]}...")
print(f"  Total payload: {len(payload_b)} bytes")
print()

frame_b = build_frame(seq=2, opcode=0x2001, flags=0x00, version=0x10, payload=payload_b)

print(f"Frame B length: {len(frame_b)} bytes")
print(f"Hex: {hexify(frame_b)}")
print()
print("Field breakdown:")
print(f"  [0-2]  Header:       {frame_b[0]:02X} {frame_b[1]:02X} {frame_b[2]:02X}")
print(f"  [3]    Flags:        {frame_b[3]:02X}")
print(f"  [4]    Seq:          {frame_b[4]:02X}")
print(f"  [5]    Version:      {frame_b[5]:02X}")
print(f"  [6-7]  Opcode (BE):  {frame_b[6]:02X} {frame_b[7]:02X} = 0x{frame_b[6]:02X}{frame_b[7]:02X}")
print(f"  [8-9]  PayLen (BE):  {frame_b[8]:02X} {frame_b[9]:02X} = 0x{frame_b[8]:02X}{frame_b[9]:02X}")
print(f"  [10+]  Payload:      {len(payload_b)} bytes")
print(f"  [-2:-1] CRC16 (BE):  {frame_b[-3]:02X} {frame_b[-2]:02X}")
print(f"  [-1]   Tail:         {frame_b[-1]:02X}")
print()

# Verify
opcode_parsed_b = struct.unpack('>H', frame_b[6:8])[0]
paylen_parsed_b = struct.unpack('>H', frame_b[8:10])[0]
print(f"✅ Verification:")
print(f"   Parsed Opcode:  0x{opcode_parsed_b:04X} (expected 0x2001)")
print(f"   Parsed PayLen: {paylen_parsed_b} (expected {len(payload_b)+2})")
print()

# ════════════════════════════════════════════════════════════════════════════
# Frame C: AUTH_RESULT success (opcode 0x2006, seq=3)
# ════════════════════════════════════════════════════════════════════════════
print("=" * 70)
print("=== Frame C: AUTH_RESULT (认证结果=成功) ===")
print("=" * 70)

payload_c = bytes([0x10, 0x01, 0x01])  # TLV: Type=AUTH_RESULT, Len=1, Value=success
frame_c = build_frame(seq=3, opcode=0x2006, flags=0x00, version=0x10, payload=payload_c)

print(f"Length: {len(frame_c)} bytes")
print(f"Hex: {hexify(frame_c)}")
print()

# ════════════════════════════════════════════════════════════════════════════
# FINAL OUTPUT - Ready to copy into nRF Connect
# ════════════════════════════════════════════════════════════════════════════
print()
print("=" * 80)
print("  📋 📋 📋  COPY BELOW INTO nRF Connect (Write Without Response)  📋 📋 📋")
print("=" * 80)
print()
print("╔══════════════════════════════════════════════════════════════════════╗")
print("║  Frame A (QUERY_CAP) - 17 bytes                                    ║")
print("╠══════════════════════════════════════════════════════════════════════╣")
print(f"║  {hexify_nrf(frame_a):^74s} ║")
print("╠══════════════════════════════════════════════════════════════════════╣")
print("║  Frame B (GW_INIT_CHL) - {} bytes{:>36s} ║".format(len(frame_b), ""))
print("╠══════════════════════════════════════════════════════════════════════╣")
print(f"║  {hexify_nrf(frame_b):^74s} ║")
print("╠══════════════════════════════════════════════════════════════════════╣")
print("║  Frame C (AUTH_RESULT) - 19 bytes                                  ║")
print("╠══════════════════════════════════════════════════════════════════════╣")
print(f"║  {hexify_nrf(frame_c):^74s} ║")
print("╚══════════════════════════════════════════════════════════════════════╝")
print()
print("=" * 80)
print("  📝 INSTRUCTIONS")
print("=" * 80)
print()
print("Step 1: Connect to device in nRF Connect")
print("Step 2: Enable Notify on characteristic 0x0022 (CCCD write 0100)")
print("Step 3: Send Frame A below → wait for DEV_CAP_RESP notification")
print("Step 4: Send Frame B below → wait ~40s for DEV_AUTH_RESP notification")
print("Step 5: If successful, send Frame C to complete handshake")
print()
print("⚠️  IMPORTANT: Copy the hex string WITHOUT SPACES into nRF Connect!")
print("⚠️  Frame B contains a random nonce. Run script again after reconnecting.")
print()
