#!/usr/bin/env python3
"""
Touch protocol test frame generator - CORRECT FORMAT VERSION.
Based on actual device code in touch_proto.c:

Frame format (confirmed from source):
  [0-2]   Header:     A9 CE 31           (3 bytes)
  [3]     Version:    0x10 (v1.0)        (1 byte)
  [4]     BizType:    0x02 (AUTH)         (1 byte)
  [5]     Flags:      0x00                (1 byte)
  [6]     Seq:        sequence number     (1 byte)
  [7-8]   Opcode:     BIG ENDIAN          (2 bytes)
  [9-10]  PayloadLen: BIG ENDIAN (+2 for CRC) (2 bytes)
  [11+]   Payload:    variable length
  [..-2,-1] CRC16:    BIG ENDIAN          (2 bytes)
  [-1]    Tail:       0x4E                (1 byte)

Total header: 11 bytes (positions 0-10)
"""

import struct
import secrets

def crc16_modbus(data: bytes) -> int:
    """CRC-16/Modbus: poly=0x8005, init=0xFFFF, no reflection"""
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc & 0xFFFF

def build_frame(seq: int, opcode: int, flags: int, payload: bytes) -> bytes:
    """
    Build frame matching device's touch_build_frame() exactly.
    
    Args:
        seq: Sequence number (1 byte)
        opcode: Operation code (2 bytes, will be written BE)
        flags: Flags byte
        payload: Payload data (variable length)
    
    Returns:
        Complete frame with header, payload, CRC16, and tail
    """
    # Calculate payload length including 2-byte CRC (matches device code)
    pay_crc_len = len(payload) + 2
    
    # Build header (11 bytes total) - EXACTLY matching device format
    hdr = bytearray(11)
    hdr[0] = 0xA9                           # TOUCH_FRM_HDR0
    hdr[1] = 0xCE                           # TOUCH_FRM_HDR1
    hdr[2] = 0x31                           # TOUCH_FRM_HDR2
    hdr[3] = 0x10                           # TOUCH_VER_V10 (version v1.0)
    hdr[4] = 0x02                           # TOUCH_BIZ_AUTH (business type)
    hdr[5] = flags                          # Flags
    hdr[6] = seq & 0xFF                     # Sequence number
    # Opcode at [7-8] - BIG ENDIAN
    hdr[7] = (opcode >> 8) & 0xFF           # Opcode high byte
    hdr[8] = opcode & 0xFF                  # Opcode low byte
    # Payload Length at [9-10] - BIG ENDIAN (includes 2-byte CRC)
    hdr[9] = (pay_crc_len >> 8) & 0xFF      # PayLen high byte
    hdr[10] = pay_crc_len & 0xFF            # PayLen low byte
    
    # Calculate CRC over payload only (matches device code)
    crc_val = crc16_modbus(payload)
    
    # Assemble complete frame: header + payload + CRC(2B) + tail(1B)
    frame = bytes(hdr) + payload + struct.pack('>H', crc_val) + bytes([0x4E])
    
    return frame

def hexify(data: bytes) -> str:
    return " ".join(f"{b:02X}" for b in data)

def verify_frame(frame: bytes, expected_opcode: int, expected_seq: int):
    """Verify frame matches device's parsing logic"""
    print("  Verification (device perspective):")
    print(f"    Header: {frame[0]:02X} {frame[1]:02X} {frame[2]:02X} " +
          ("✓" if frame[0]==0xA9 and frame[1]==0xCE and frame[2]==0x31 else "✗"))
    print(f"    Version: {frame[3]:02X} " +
          ("✓" if frame[3]==0x10 else "✗ (expected 0x10)"))
    print(f"    BizType: {frame[4]:02X} " +
          ("✓" if frame[4]==0x02 else "✗ (expected 0x02)"))
    print(f"    Flags: {frame[5]:02X}")
    print(f"    Seq: {frame[6]} " +
          ("✓" if frame[6]==expected_seq else f"✗ (expected {expected_seq})"))
    
    parsed_opcode = (frame[7] << 8) | frame[8]
    print(f"    Opcode [{7}:{8}]: {frame[7]:02X} {frame[8]:02X} = 0x{parsed_opcode:04X} " +
          ("✓" if parsed_opcode==expected_opcode else f"✗ (expected 0x{expected_opcode:04X})"))
    
    parsed_paylen = (frame[9] << 8) | frame[10]
    expected_paylen = len(frame) - 11 - 3  # total - header(11) - crc(2) - tail(1) + 2(for crc field)
    actual_payload_len = len(frame) - 11 - 3
    print(f"    PayLen [{9}:{10}]: {frame[9]:02X} {frame[10]:02X} = {parsed_paylen} " +
          ("✓" if parsed_paylen == actual_payload_len + 2 else "✗"))
    print(f"    Total length: {len(frame)} bytes")
    print()

# ════════════════════════════════════════════════════════════════════════════
# Frame A: QUERY_CAP (opcode 0x2000, seq=1)
# ════════════════════════════════════════════════════════════════════════════
print("=" * 70)
print("=== Frame A: QUERY_CAP (查询设备能力) ===")
print("=" * 70)

# TLV payload: Suites request (type=0x0F, len=1, value=0x01=ECDH+ECDSA)
payload_a = bytes([0x0F, 0x01])
frame_a = build_frame(seq=1, opcode=0x2000, flags=0x00, payload=payload_a)

print(f"Length: {len(frame_a)} bytes")
print(f"Hex: {hexify(frame_a)}")
verify_frame(frame_a, expected_opcode=0x2000, expected_seq=1)

# ════════════════════════════════════════════════════════════════════════════
# Frame B: GW_INIT_CHL (opcode 0x2001, seq=2)
# ════════════════════════════════════════════════════════════════════════════
print("=" * 70)
print("=== Frame B: GW_INIT_CHL (GW初始化信道) ===")
print("=" * 70)

# Generate random nonce (16 bytes)
nonce_gw = secrets.token_bytes(16)
print(f"Nonce_GW: {hexify(nonce_gw)}")

# ECDH public key: P-256 generator point G in COMPRESSED format (33 bytes)
# Gx = 6B17D1F2E12C4247F8BCE6E139A6753085A3AC77FB144A253CA40BFC180B5DE
# Gy is odd → prefix = 0x03
gx_bytes = bytes.fromhex("6B17D1F2E12C4247F8BCE6E139A6753085A3AC77FB144A253CA40BFC180B5DE")
pub_gw_eph_compressed = bytes([0x03]) + gx_bytes  # 33 bytes total
print(f"Pub_GW_EPH (compressed): {hexify(pub_gw_eph_compressed)}")

# Build TLV payload:
#   TLV(Type=0x01, Len=0x10, Value=Nonce_GW)       → 18 bytes
#   TLV(Type=0x0D, Len=0x21, Value=Pub_GW_EPH)     → 35 bytes
#   TLV(Type=0x0F, Len=0x01, Value=0x01)            → 3 bytes (Suites, optional but recommended)
tlv_nonce = bytes([0x01, 0x10]) + nonce_gw
tlv_pubkey = bytes([0x0D, 0x21]) + pub_gw_eph_compressed
tlv_suites = bytes([0x0F, 0x01, 0x01])
payload_b = tlv_nonce + tlv_pubkey + tlv_suites

print(f"TLV Nonce_GW: {len(tlv_nonce)} bytes")
print(f"TLV PubKey:   {len(tlv_pubkey)} bytes")
print(f"TLV Suites:   {len(tlv_suites)} bytes")
print(f"Total payload: {len(payload_b)} bytes")
print()

frame_b = build_frame(seq=2, opcode=0x2001, flags=0x00, payload=payload_b)

print(f"Frame B length: {len(frame_b)} bytes")
print(f"Hex: {hexify(frame_b)}")
verify_frame(frame_b, expected_opcode=0x2001, expected_seq=2)

# ════════════════════════════════════════════════════════════════════════════
# Frame C: AUTH_RESULT success (opcode 0x2006, seq=3)
# ════════════════════════════════════════════════════════════════════════════
print("=" * 70)
print("=== Frame C: AUTH_RESULT (认证结果=成功) ===")
print("=" * 70)

# TLV: Type=0x10 (AUTH_RESULT), Len=1, Value=0x01 (success)
payload_c = bytes([0x10, 0x01, 0x01])
frame_c = build_frame(seq=3, opcode=0x2006, flags=0x00, payload=payload_c)

print(f"Length: {len(frame_c)} bytes")
print(f"Hex: {hexify(frame_c)}")
verify_frame(frame_c, expected_opcode=0x2006, expected_seq=3)

# ════════════════════════════════════════════════════════════════════════════
# FINAL OUTPUT - Ready to copy into nRF Connect
# ════════════════════════════════════════════════════════════════════════════
print()
print("=" * 80)
print("  🎯🎯🎯  COPY BELOW INTO nRF Connect (Write Without Response)  🎯🎯🎯")
print("=" * 80)
print()
print("╔" + "═"*78 + "╗")
print("║" + " Frame A (QUERY_CAP)".center(62) + " "*16 + "║")
print("╠" + "═"*78 + "╣")
print("║ " + f"{frame_a.hex().upper():^76s}" + " ║")
print("╠" + "═"*78 + "╣")
print("║" + f" Frame B (GW_INIT_CHL) - {len(frame_b)} bytes".center(62) + " "*16 + "║")
print("╠" + "═"*78 + "╣")
print("║ " + f"{frame_b.hex().upper():^76s}" + " ║")
print("╠" + "═"*78 + "╣")
print("║" + " Frame C (AUTH_RESULT)".center(62) + " "*16 + "║")
print("╠" + "═"*78 + "╣")
print("║ " + f"{frame_c.hex().upper():^76s}" + " ║")
print("╚" + "═"*78 + "╝")
print()
print("=" * 80)
print("  📝 INSTRUCTIONS")
print("=" * 80)
print()
print("Step 1: Connect to device in nRF Connect")
print("Step 2: Enable Notify on 0x0022 characteristic (CCCD write 0100)")
print("Step 3: Send Frame A below → should receive DEV_CAP_RESP notification")
print("Step 4: Send Frame B below → wait ~40s for DEV_AUTH_RESP notification")
print("Step 5: If successful, send Frame C to complete handshake")
print()
print("⚠️  IMPORTANT NOTES:")
print("    • Copy hex strings WITHOUT spaces into nRF Connect")
print("    • Use 'Write Without Response' mode")
print("    • Frame B contains random nonce - run script again after reconnecting")
print("    • Wait 40-60 seconds after sending Frame B for crypto operations")
print()
print("  Frame format (confirmed from device source code):")
print("  ┌──────┬──────┬──────┬───────┬──────┬─────┬──────────┬───────────┬────────┬──────┐")
print("  │ HDR  │ VER  │ BIZ  │ FLAGS │ SEQ  │OPCODE│ PAYLEN   │ PAYLOAD   │ CRC16  │ TAIL │")
print("  │ 3B   │ 1B   │ 1B   │  1B   │ 1B   │ 2B   │   2B     │ variable  │  2B   │ 1B   │")
print("  │A9CE31│ 0x10 │ 0x02 │       │      │  BE  │    BE    │           │  BE    │ 0x4E │")
print("  └──────┴──────┴──────┴───────┴──────┴─────┴──────────┴───────────┴────────┴──────┘")
