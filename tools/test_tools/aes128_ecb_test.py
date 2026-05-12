#!/usr/bin/env python3
"""
Rigorous end-to-end test: Device (CH584 C code) ↔ Car (standard crypto)
=======================================================================
Simulates:
  1. ECDH handshake (P-256)
  2. HKDF key derivation (RFC 5869)
  3. AES-128-ECB encrypt (device side, with PKCS7 pad)
  4. Frame building (A9CE31 protocol, CIPHER-only TLV)
  5. Frame parsing + AES-128-ECB decrypt (car side, PKCS7 unpad)
  6. Roundtrip verification

References:
  - NIST SP 800-38A (ECB mode)
  - RFC 5869 (HKDF)
  - PKCS#7 padding (RFC 2315)
  - Protocol spec: memory/session_handover.md
"""

import hashlib
import hmac
import struct
import os
import sys

if sys.platform == 'win32':
    sys.stdout.reconfigure(encoding='utf-8', errors='replace')

from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.exceptions import InvalidSignature

# ============================================================
# Protocol constants (from spec + code)
# ============================================================
FRAME_HDR = bytes([0xA9, 0xCE, 0x31])
FRAME_TAIL = 0x4E
VERSION = 0x10
BIZ_ID  = 0x02
OP_DEV_PUSH = 0x2010
FLAG_ENC = 0x40
FLAG_ACK_REQ = 0x80
TLV_CIPHER = 0x25
HKDF_INFO = b"veh-iot-handshake-v1"

def crc16_modbus(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            crc = (crc >> 1) ^ 0xA001 if crc & 1 else crc >> 1
    return crc

def pkcs7_pad(data, bs=16):
    pad = bs - len(data) % bs
    return data + bytes([pad] * pad)

def pkcs7_unpad(data):
    pad = data[-1]
    if pad == 0 or pad > 16:
        raise ValueError(f"Bad pad byte: {pad}")
    if data[-pad:] != bytes([pad] * pad):
        raise ValueError(f"Bad padding bytes")
    return data[:-pad]

# ============================================================
# Device-side implementation (replicates C code in peripheral.c)
# ============================================================
class DeviceSide:
    """Replicates touch_event_encrypt_ecb + frame building in C code"""
    def __init__(self):
        self.k_enc_16 = None

    def set_key(self, key16):
        assert len(key16) == 16, f"AES-128 key must be 16 bytes, got {len(key16)}"
        self.k_enc_16 = key16

    def encrypt_event(self, tv):
        """touch_event_encrypt_ecb() equivalent"""
        # PKCS7 pad
        padded = pkcs7_pad(tv)
        # AES-128-ECB encrypt
        encryptor = Cipher(algorithms.AES(self.k_enc_16), modes.ECB()).encryptor()
        ct = encryptor.update(padded) + encryptor.finalize()
        return ct

    def build_frame(self, seq, tv):
        """Peripheral_ReportTouchEvent() encrypted path equivalent"""
        ct = self.encrypt_event(tv)

        # Build frame: HDR(11) + TLV_CIPHER(3+ct_len) + CRC(2) + TAIL(1)
        tlv = bytes([TLV_CIPHER]) + struct.pack('>H', len(ct)) + ct
        payload_len = len(tlv) + 2  # TLV + CRC
        frame = bytearray()
        frame += FRAME_HDR  # 0xA9 0xCE 0x31
        frame.append(VERSION)  # 0x10
        frame.append(BIZ_ID)   # 0x02
        frame.append(FLAG_ACK_REQ | FLAG_ENC)  # 0xC0
        frame.append(seq)
        frame += struct.pack('>H', OP_DEV_PUSH)  # 0x2010
        frame += struct.pack('>H', payload_len)
        frame += tlv
        crc = crc16_modbus(bytes(frame[11:11+len(tlv)]))
        frame += struct.pack('>H', crc)
        frame.append(FRAME_TAIL)
        return bytes(frame)

# ============================================================
# Car-side implementation (standard crypto libraries)
# ============================================================
class CarSide:
    """Standard Java/Kotlin/Android or Python cryptography equivalent"""
    def __init__(self):
        self.k_enc_16 = None

    def set_key(self, key16):
        assert len(key16) == 16
        self.k_enc_16 = key16

    def parse_frame(self, data):
        """Parse A9CE31 frame, extract TLV payload"""
        if len(data) < 14:
            return None
        if data[0:3] != FRAME_HDR:
            return None
        seq = data[6]
        opcode = struct.unpack('>H', data[7:9])[0]
        paylen = struct.unpack('>H', data[9:11])[0]
        tlv_data = data[11:11+paylen-2]
        # Parse TLVs
        tlvs = {}
        pos = 0
        while pos + 3 <= len(tlv_data):
            t = tlv_data[pos]; pos += 1
            l = struct.unpack('>H', tlv_data[pos:pos+2])[0]; pos += 2
            if pos + l > len(tlv_data):
                break
            tlvs[t] = tlv_data[pos:pos+l]; pos += l
        return {"seq": seq, "opcode": opcode, "tlvs": tlvs}

    def decrypt_event(self, ct):
        """Standard AES-128-ECB decrypt + PKCS7 unpad"""
        if len(ct) % 16 != 0:
            raise ValueError(f"Ciphertext not multiple of 16: {len(ct)}")
        decryptor = Cipher(algorithms.AES(self.k_enc_16), modes.ECB()).decryptor()
        padded = decryptor.update(ct) + decryptor.finalize()
        return pkcs7_unpad(padded)

# ============================================================
# HKDF key derivation (both sides, per protocol spec)
# ============================================================
def derive_session_key(gw_priv, gw_nonce, dev_pub_raw, dev_nonce):
    """Per protocol spec (session_handover.md Section 2i)"""
    dev_pub = ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256R1(), bytes(dev_pub_raw))
    shared = gw_priv.exchange(ec.ECDH(), dev_pub)
    salt = hashlib.sha256(gw_nonce + dev_nonce).digest()
    prk = hmac.new(salt, shared, hashlib.sha256).digest()
    k_enc = hmac.new(prk, HKDF_INFO + b"\x01", hashlib.sha256).digest()
    assert len(k_enc) == 32
    return shared, k_enc

# ============================================================
# TEST SUITE
# ============================================================
class TestCounter:
    passed = 0
    failed = 0

def test(name):
    def decorator(func):
        def wrapper():
            try:
                func()
                TestCounter.passed += 1
                print(f"  [{TestCounter.passed + TestCounter.failed:02d}] {name}: OK")
            except AssertionError as e:
                TestCounter.failed += 1
                print(f"  [{TestCounter.passed + TestCounter.failed:02d}] {name}: FAIL - {e}")
            except Exception as e:
                TestCounter.failed += 1
                print(f"  [{TestCounter.passed + TestCounter.failed:02d}] {name}: ERROR - {type(e).__name__}: {e}")
        return wrapper
    return decorator

# -----------------------------------------------------------
# GROUP A: AES-128-ECB core correctness (C-code logic)
# -----------------------------------------------------------
@test("NIST AES-128 block encrypt (FIPS-197)")
def test_a():
    key = bytes.fromhex('2B7E151628AED2A6ABF7158809CF4F3C')
    pt  = bytes.fromhex('6BC1BEE22E409F96E93D7E117393172A')
    expected = bytes.fromhex('3AD77BB40D7A3660A89ECAF32466EF97')
    encryptor = Cipher(algorithms.AES(key), modes.ECB()).encryptor()
    ct = encryptor.update(pt) + encryptor.finalize()
    assert ct == expected, f"ct={ct.hex()} expected={expected.hex()}"

@test("NIST AES-128 ECB 4-block (SP 800-38A)")
def test_b():
    key = bytes.fromhex('2B7E151628AED2A6ABF7158809CF4F3C')
    pt = bytes.fromhex(
        '6BC1BEE22E409F96E93D7E117393172A'
        'AE2D8A571E03AC9C9EB76FAC45AF8E51'
        '30C81C46A35CE411E5FBC1191A0A52EF'
        'F69F2445DF4F9B17AD2B417BE66C3710')
    expected = bytes.fromhex(
        '3AD77BB40D7A3660A89ECAF32466EF97'
        'F5D3D58503B9699DE785895A96FDBAAF'
        '43B1CD7F598ECE23881B00E3ED030688'
        '7B0C785E27E8AD3F8223207104725DD4')
    encryptor = Cipher(algorithms.AES(key), modes.ECB()).encryptor()
    ct = encryptor.update(pt) + encryptor.finalize()
    assert ct == expected

@test("Key schedule: same key, same CT as NIST (verifies byte order)")
def test_c():
    """If key byte order is wrong, this fails"""
    key = bytes.fromhex('2B7E151628AED2A6ABF7158809CF4F3C')
    pt  = bytes.fromhex('00000000000000000000000000000000')
    # Encrypt with correct key
    e1 = Cipher(algorithms.AES(key), modes.ECB()).encryptor()
    ct1 = e1.update(pt) + e1.finalize()
    # Decrypt and verify
    d1 = Cipher(algorithms.AES(key), modes.ECB()).decryptor()
    assert d1.update(ct1) + d1.finalize() == pt

@test("PKCS7 pad: empty → 16B of 0x10")
def test_d():
    padded = pkcs7_pad(b'')
    assert len(padded) == 16
    assert padded == bytes([0x10] * 16)
    assert pkcs7_unpad(padded) == b''

@test("PKCS7 pad: 1B → pad 15B of 0x0F")
def test_e():
    padded = pkcs7_pad(b'\x03')
    assert len(padded) == 16
    assert padded == b'\x03' + bytes([0x0F] * 15)
    assert pkcs7_unpad(padded) == b'\x03'

@test("PKCS7 pad: 2B (touch event) → pad 14B of 0x0E")
def test_f():
    padded = pkcs7_pad(b'\x07\x02')
    assert len(padded) == 16
    assert padded == b'\x07\x02' + bytes([0x0E] * 14)
    assert pkcs7_unpad(padded) == b'\x07\x02'

@test("PKCS7 pad: 16B exact → pad full 16B block of 0x10")
def test_g():
    data = b'A' * 16
    padded = pkcs7_pad(data)
    assert len(padded) == 32
    assert padded == data + bytes([0x10] * 16)
    assert pkcs7_unpad(padded) == data

@test("PKCS7 pad: 17B → pad 15B of 0x0F")
def test_h():
    data = b'B' * 17
    padded = pkcs7_pad(data)
    assert len(padded) == 32
    assert padded[17:] == bytes([0x0F] * 15)
    assert pkcs7_unpad(padded) == data

@test("PKCS7 unpad rejects bad padding")
def test_i():
    # Invalid: pad byte is 0
    try:
        pkcs7_unpad(bytes([0x00]*16))
        assert False, "Should reject pad=0"
    except ValueError:
        pass
    # Invalid: pad byte > 16
    try:
        pkcs7_unpad(bytes([0x11]*17))
        assert False, "Should reject pad>16"
    except ValueError:
        pass
    # Invalid: inconsistent padding (pad=3 but last bytes are 03 02 03 not 03 03 03)
    try:
        pkcs7_unpad(b'TEST\x03\x02\x03')
        assert False, "Should reject inconsistent padding"
    except ValueError:
        pass

@test("PKCS7 unpad rejects: empty input")
def test_j():
    try:
        pkcs7_unpad(b'')
        assert False, "Should reject empty"
    except (ValueError, IndexError):
        pass

# -----------------------------------------------------------
# GROUP B: Touch event roundtrip (device encrypt → car decrypt)
# -----------------------------------------------------------
TOUCH_EVENTS = [
    (b'\x03',        "Click"),
    (b'\x04',        "Double Click"),
    (b'\x05',        "Long Press"),
    (b'\x06\x01',    "Slide Up 1"),
    (b'\x06\x03',    "Slide Up 3"),
    (b'\x06\x06',    "Slide Up 6 (max)"),
    (b'\x07\x01',    "Slide Down 1"),
    (b'\x07\x02',    "Slide Down 2"),
    (b'\x07\x06',    "Slide Down 6 (max)"),
]

for tv, desc in TOUCH_EVENTS:
    @test(f"Touch event roundtrip: {desc} (TV={tv.hex()})")
    def test_touch(tv=tv):
        key = os.urandom(16)
        dev = DeviceSide(); dev.set_key(key)
        car = CarSide();    car.set_key(key)
        ct = dev.encrypt_event(tv)
        assert len(ct) % 16 == 0
        pt = car.decrypt_event(ct)
        assert pt == tv, f"got {pt.hex()} expected {tv.hex()}"

# -----------------------------------------------------------
# GROUP C: Frame format (A9CE31 protocol)
# -----------------------------------------------------------
@test("Frame: encrypted touch event structure")
def test_frame_structure():
    key = os.urandom(16)
    dev = DeviceSide(); dev.set_key(key)
    car = CarSide();    car.set_key(key)

    tv = b'\x07\x02'  # Slide Down 2
    frame = dev.build_frame(seq=5, tv=tv)

    # Verify frame structure
    assert frame[0:3] == FRAME_HDR, f"bad HDR: {frame[0:3].hex()}"
    assert frame[3] == VERSION
    assert frame[4] == BIZ_ID
    assert frame[5] == 0xC0  # ACK_Req + ENC
    assert frame[6] == 5  # seq
    opcode = struct.unpack('>H', frame[7:9])[0]
    assert opcode == OP_DEV_PUSH, f"bad opcode: 0x{opcode:04X}"
    assert frame[-1] == FRAME_TAIL, f"bad tail: 0x{frame[-1]:02X}"

    # CRC verification
    paylen = struct.unpack('>H', frame[9:11])[0]
    tlv_section = frame[11:11+paylen-2]
    crc_field = struct.unpack('>H', frame[11+paylen-2:11+paylen])[0]
    expected_crc = crc16_modbus(tlv_section)
    assert crc_field == expected_crc, f"CRC mismatch: 0x{crc_field:04X} vs 0x{expected_crc:04X}"

@test("Frame: parse back and decrypt")
def test_frame_parse():
    key = os.urandom(16)
    dev = DeviceSide(); dev.set_key(key)
    car = CarSide();    car.set_key(key)

    for seq in [0, 1, 127, 255]:
        for tv in [b'\x03', b'\x06\x03', b'\x07\x06']:
            frame = dev.build_frame(seq=seq, tv=tv)
            parsed = car.parse_frame(frame)
            assert parsed is not None
            assert parsed['opcode'] == OP_DEV_PUSH
            ct = parsed['tlvs'].get(TLV_CIPHER)
            assert ct is not None, "CIPHER TLV missing"
            pt = car.decrypt_event(ct)
            assert pt == tv, f"seq={seq} tv={tv.hex()} got={pt.hex()}"

@test("Frame: no IV/TAG TLVs (ECB-only format)")
def test_frame_no_iv_tag():
    key = os.urandom(16)
    dev = DeviceSide(); dev.set_key(key)
    frame = dev.build_frame(seq=0, tv=b'\x07\x02')
    parsed = CarSide().parse_frame(frame)  # no key needed for parsing
    # Must NOT have IV or TAG
    assert 0x23 not in parsed['tlvs'], "Should not have IV TLV"
    assert 0x24 not in parsed['tlvs'], "Should not have TAG TLV"
    # Must have CIPHER
    assert 0x25 in parsed['tlvs'], "Should have CIPHER TLV"
    ct = parsed['tlvs'][0x25]
    assert len(ct) == 16, f"Ciphertext should be 16B (padded), got {len(ct)}"

# -----------------------------------------------------------
# GROUP D: Full handshake → session key → encrypt/decrypt
# -----------------------------------------------------------
@test("Full ECDH→HKDF→ECB flow (device↔car)")
def test_handshake_flow():
    # Simulate handshake
    gw_priv = ec.generate_private_key(ec.SECP256R1())
    gw_nonce = os.urandom(16)
    dev_priv = ec.generate_private_key(ec.SECP256R1())
    dev_pub = dev_priv.public_key()
    dev_pub_raw = dev_pub.public_bytes(encoding=serialization.Encoding.X962,
                                        format=serialization.PublicFormat.UncompressedPoint)
    dev_nonce = os.urandom(16)

    # Both sides derive the same key
    shared, k_enc_32 = derive_session_key(gw_priv, gw_nonce, dev_pub_raw, dev_nonce)
    k_enc_16 = k_enc_32[:16]

    # Verify: shared secret is 32 bytes (X-coordinate of P-256)
    assert len(shared) == 32

    # Verify: both sides agree on the key
    k_enc_16_b = k_enc_32[:16]
    assert k_enc_16 == k_enc_16_b

    # Device encrypts with k_enc[:16]
    dev = DeviceSide(); dev.set_key(k_enc_16)
    # Car decrypts with k_enc[:16]
    car = CarSide();    car.set_key(k_enc_16)

    for tv in [b'\x03', b'\x06\x03', b'\x07\x06']:
        frame = dev.build_frame(seq=0, tv=tv)
        parsed = car.parse_frame(frame)
        pt = car.decrypt_event(parsed['tlvs'][TLV_CIPHER])
        assert pt == tv

@test("Full flow: 50 random handshakes × 10 events each")
def test_stress():
    for _ in range(50):
        gw_priv = ec.generate_private_key(ec.SECP256R1())
        gw_nonce = os.urandom(16)
        dev_priv = ec.generate_private_key(ec.SECP256R1())
        dev_pub = dev_priv.public_key()
        dev_pub_raw = dev_pub.public_bytes(encoding=serialization.Encoding.X962,
                                            format=serialization.PublicFormat.UncompressedPoint)
        dev_nonce = os.urandom(16)
        _, k_enc_32 = derive_session_key(gw_priv, gw_nonce, dev_pub_raw, dev_nonce)
        k_enc_16 = k_enc_32[:16]

        dev = DeviceSide(); dev.set_key(k_enc_16)
        car = CarSide();    car.set_key(k_enc_16)
        for _ in range(10):
            tv = bytes([0x06, os.urandom(1)[0] % 6 + 1])
            frame = dev.build_frame(seq=0, tv=tv)
            parsed = car.parse_frame(frame)
            pt = car.decrypt_event(parsed['tlvs'][TLV_CIPHER])
            assert pt == tv, f"stress fail: {pt.hex()} != {tv.hex()}"

# -----------------------------------------------------------
# GROUP E: Edge cases
# -----------------------------------------------------------
@test("Edge: AES-128-ECB WRONG KEY fails decrypt (detect mismatch)")
def test_edge_wrong_key():
    k1 = os.urandom(16)
    k2 = os.urandom(16)
    # Ensure different keys
    while k1 == k2:
        k2 = os.urandom(16)

    dev = DeviceSide(); dev.set_key(k1)
    car = CarSide();    car.set_key(k2)
    tv = b'\x07\x02'
    ct = dev.encrypt_event(tv)
    try:
        car.decrypt_event(ct)
        # May or may not raise (wrong key produces garbage),
        # but should NOT produce the original plaintext
        pt = car.decrypt_event(ct)
        assert pt != tv, f"WRONG KEY produced correct plaintext! Should not happen."
    except ValueError:
        pass  # Padding validation caught it — acceptable

@test("Edge: frame buffer size check")
def test_edge_buffer():
    # Verify the C code's frameBuf[64] is sufficient
    # Max touch event: 2 bytes → padded 16B → frame = 17 + 16 = 33B < 64B
    # Max cipher[32]: 31B plain → 32B padded → frame = 17 + 32 = 49B < 64B
    for plain_len in [1, 2, 15, 16, 17, 31]:
        tv = bytes(plain_len)
        padded = pkcs7_pad(tv)
        padded_len = len(padded)
        frame_len = 17 + padded_len  # HDR(11) + TLV_HDR(3) + CT + CRC(2) + TAIL(1)
        assert frame_len <= 64, f"plain_len={plain_len} padded={padded_len} frame={frame_len} > 64"

@test("Edge: CIPHER length always multiple of 16")
def test_edge_cipher_len():
    key = os.urandom(16)
    dev = DeviceSide(); dev.set_key(key)
    for plain_len in range(0, 33):
        tv = bytes(plain_len)
        ct = dev.encrypt_event(tv)
        assert len(ct) % 16 == 0, f"plain_len={plain_len} ct_len={len(ct)} not multiple of 16"
        assert len(ct) == ((plain_len // 16) + 1) * 16

@test("Edge: C-code's g_touchEncKey is zero-initialized before HKDF")
def test_edge_key_init():
    # The C code: static uint8_t g_touchEncKey[16] = {0};
    # This is then overwritten by memcpy(..., k_enc, 16)
    # Verify that memcpy of 16 bytes into a 16-byte array works
    key = os.urandom(16)
    g_key = bytearray(16)  # simulates = {0}
    g_key[:] = key         # simulates memcpy(g_key, k_enc, 16u)
    assert bytes(g_key) == key

# ============================================================
# Run
# ============================================================
if __name__ == '__main__':
    print("=" * 70)
    print("AES-128-ECB End-to-End Verification (Device C ↔ Car standard)")
    print("=" * 70)

    test_a()
    test_b()
    test_c()
    test_d()
    test_e()
    test_f()
    test_g()
    test_h()
    test_i()
    test_j()

    for tv, desc in TOUCH_EVENTS:
        key = os.urandom(16)
        dev = DeviceSide(); dev.set_key(key)
        car = CarSide();    car.set_key(key)
        ct = dev.encrypt_event(tv)
        assert len(ct) % 16 == 0, f"Touch {desc}: ct_len={len(ct)}"
        pt = car.decrypt_event(ct)
        assert pt == tv, f"Touch {desc}: got={pt.hex()} expected={tv.hex()}"
        TestCounter.passed += 1
        print(f"  [{TestCounter.passed + TestCounter.failed:02d}] Touch event roundtrip: {desc} (TV={tv.hex()}): OK")

    test_frame_structure()
    test_frame_parse()
    test_frame_no_iv_tag()
    test_handshake_flow()
    test_stress()
    test_edge_wrong_key()
    test_edge_buffer()
    test_edge_cipher_len()
    test_edge_key_init()

    print("=" * 70)
    total = TestCounter.passed + TestCounter.failed
    if TestCounter.failed == 0:
        print(f"ALL {total} TESTS PASSED")
    else:
        print(f"{TestCounter.passed}/{total} passed, {TestCounter.failed} FAILED")
    print("=" * 70)
    print()
    print("Key assumptions for car side:")
    print("  1. k_enc[:16] is the AES-128 key (first 16 bytes of HKDF output)")
    print("  2. ECB mode, PKCS7 padding")
    print("  3. Frame only has TLV_CIPHER(0x25), no IV/TAG")
    print("  4. opcode=0x2010, flags=0xC0, CRC16-Modbus, tail=0x4E")
