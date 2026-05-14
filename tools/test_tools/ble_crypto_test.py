#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
BYD BLE Crypto Handshake Test - PC direct BLE connection
========================================================
Connects to CH584 device via BLE, performs ECDH handshake,
and sends/receives encrypted touch events.

Usage: python ble_crypto_test.py
"""

import asyncio
import sys
import struct
import hashlib
import hmac
import os
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.kdf.hkdf import HKDF
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.exceptions import InvalidSignature
from bleak import BleakClient, BleakScanner

# ============================================================
# BLE Service UUIDs (CH584 WCH 16-bit → 128-bit)
# ============================================================
SERVICE_UUID = "00003004-0000-1000-8000-00805F9B34FB"
CHAR1_WRITE   = "00000021-427d-ee7d-6974-7dc1fa381c06"  # GW→Dev write
CHAR3_NOTIFY  = "00000022-427d-ee7d-6974-7dc1fa381c06"  # Dev→GW notify

DEVICE_NAME = "车载氛围灯"  # Chinese name after firmware update

# ============================================================
# Protocol constants
# ============================================================
FRAME_HDR0, FRAME_HDR1, FRAME_HDR2 = 0xA9, 0xCE, 0x31
FRAME_TAIL = 0x4E
VERSION = 0x10
BIZ_ID  = 0x02

OP_GW_INIT      = 0x2001
OP_DEV_AUTH     = 0x2002
OP_AUTH_RESULT  = 0x2006
OP_DEV_PUSH     = 0x2010

FLAG_ENC = 0x40

TLV_NONCE_GW     = 0x01
TLV_NONCE_DEV    = 0x02
TLV_SN           = 0x03
TLV_PID          = 0x04
TLV_PUB_DEV_EPH  = 0x06
TLV_SIG_DEV      = 0x07
TLV_PUB_GW_EPH   = 0x0D
TLV_SUITES       = 0x0F
TLV_AUTH_RESULT  = 0x10
TLV_IV           = 0x23
TLV_TAG          = 0x24
TLV_CIPHER       = 0x25

HKDF_INFO = b"veh-iot-handshake-v1"

# ============================================================
# Utilities
# ============================================================
def crc16_modbus(data):
    crc = 0xFFFF
    for b in data:
        crc ^= b
        for _ in range(8):
            if crc & 1:
                crc = (crc >> 1) ^ 0xA001
            else:
                crc >>= 1
    return crc

def build_tlv(t, v):
    return bytes([t, (len(v) >> 8) & 0xFF, len(v) & 0xFF]) + v

def build_frame(seq, opcode, flags, payload):
    pl = len(payload) + 2  # + CRC
    hdr = bytes([FRAME_HDR0, FRAME_HDR1, FRAME_HDR2, VERSION, BIZ_ID, flags, seq])
    hdr += struct.pack(">H", opcode)
    hdr += struct.pack(">H", pl)
    frm = hdr + payload
    crc = crc16_modbus(payload)
    frm += struct.pack(">H", crc)
    frm += bytes([FRAME_TAIL])
    return frm

def parse_frame(frm):
    if len(frm) < 14: return None
    if frm[0] != 0xA9 or frm[1] != 0xCE or frm[2] != 0x31: return None
    seq = frm[6]
    opcode = struct.unpack(">H", frm[7:9])[0]
    paylen = struct.unpack(">H", frm[9:11])[0]
    tlv_payload = frm[11:11 + paylen - 2]
    tlvs = {}
    pos = 0
    while pos + 3 <= len(tlv_payload):
        t = tlv_payload[pos]; pos += 1
        l = struct.unpack(">H", tlv_payload[pos:pos+2])[0]; pos += 2
        if pos + l > len(tlv_payload): break
        tlvs[t] = tlv_payload[pos:pos + l]; pos += l
    return {"seq": seq, "opcode": opcode, "tlvs": tlvs, "raw": frm}

def pkcs7_unpad(data):
    pad = data[-1]
    if pad == 0 or pad > 16:
        raise ValueError(f"Invalid PKCS7 padding: {pad}")
    return data[:-pad]

def decrypt_aes_ecb(key16, ciphertext):
    decryptor = Cipher(algorithms.AES(key16), modes.ECB()).decryptor()
    padded = decryptor.update(ciphertext) + decryptor.finalize()
    return pkcs7_unpad(padded)

def encrypt_aes_ecb(key16, plaintext):
    pad = 16 - len(plaintext) % 16
    padded = plaintext + bytes([pad] * pad)
    encryptor = Cipher(algorithms.AES(key16), modes.ECB()).encryptor()
    return encryptor.update(padded) + encryptor.finalize()

# ============================================================
# Crypto - ECDH + HKDF
# ============================================================
def generate_gw_keypair():
    priv = ec.generate_private_key(ec.SECP256R1())
    pub = priv.public_key()
    pub_raw = pub.public_bytes(encoding=serialization.Encoding.X962,
                               format=serialization.PublicFormat.UncompressedPoint)
    return priv, pub_raw, os.urandom(16)  # (private_key, pub_65B, nonce_16B)

def verify_device_signature(gw_nonce, gw_pub_raw, dev_pub_raw, dev_nonce, dev_sn, dev_pid, dev_sig):
    """ECDSA 验证设备身份：用 PUB_DEV_EPH 验证 SIG_DEV"""
    # Build to_sign message (per protocol spec)
    to_sign = gw_nonce + dev_nonce + gw_pub_raw + dev_pub_raw + dev_sn + dev_pid

    # Debug: print sizes to verify construction
    print(f"  [VERIFY] gw_nonce={len(gw_nonce)} dev_nonce={len(dev_nonce)}"
          f" gw_pub={len(gw_pub_raw)} dev_pub={len(dev_pub_raw)}"
          f" sn={len(dev_sn)} pid={len(dev_pid)} sig={len(dev_sig)}"
          f" to_sign={len(to_sign)}")

    try:
        # Load device ephemeral public key
        dev_pub = ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256R1(), bytes(dev_pub_raw))

        # Verify DER signature (library does SHA256 internally)
        dev_pub.verify(bytes(dev_sig), to_sign, ec.ECDSA(hashes.SHA256()))
        return True, None
    except InvalidSignature:
        return False, "InvalidSignature"
    except Exception as e:
        return False, f"{type(e).__name__}: {e}"

def derive_session_key(gw_priv, gw_nonce, dev_pub_raw, dev_nonce):
    # ECDH - shared secret = X coordinate
    dev_pub = ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256R1(), bytes(dev_pub_raw))
    shared = gw_priv.exchange(ec.ECDH(), dev_pub)  # Returns 32 bytes X coord

    # HKDF
    salt = hashlib.sha256(gw_nonce + dev_nonce).digest()
    prk = hmac.new(salt, shared, hashlib.sha256).digest()
    k_enc = hmac.new(prk, HKDF_INFO + b"\x01", hashlib.sha256).digest()

    return shared, k_enc[:16]  # AES-128 uses first 16 bytes

# ============================================================
# BLE Callbacks
# ============================================================
class DeviceSession:
    def __init__(self):
        self.k_enc = None
        self.shared = None
        self.got_auth_resp = asyncio.Event()
        self.got_dev_push = asyncio.Event()
        self.touch_events = []

def notification_handler(sender, data, session):
    frm = parse_frame(data)
    if not frm:
        print(f"  [Notify] {len(data)}B raw: {data.hex()}")
        return

    op = frm["opcode"]
    if op == OP_DEV_AUTH:
        print(f"\n>>> DEV_AUTH_RESP received ({len(data)}B)")
        session._auth_resp = frm
        session.got_auth_resp.set()
    elif op == OP_DEV_PUSH:
        print(f"  [Encrypted Event] {len(data)}B")
        if session.k_enc:
            tlvs = frm["tlvs"]
            ct = tlvs.get(TLV_CIPHER)
            if ct:
                try:
                    pt = decrypt_aes_ecb(session.k_enc, ct)
                    evt = pt[0]
                    names = {0x03:"Click", 0x04:"DblClick", 0x05:"LongPress", 0x06:"SlideUp", 0x07:"SlideDn"}
                    print(f"    => {names.get(evt, hex(evt))} V={pt[1] if len(pt)>1 else 'N/A'} | pt={pt.hex()}")
                except Exception as e:
                    print(f"    Decrypt failed: {e}")
        else:
            print(f"    (no session key yet)")
        session.touch_events.append(frm)
        session.got_dev_push.set()
    else:
        name = {OP_GW_INIT:"GW_INIT", OP_AUTH_RESULT:"AUTH_RESULT", 0x2000:"QUERY_CAP"}.get(op, f"0x{op:04X}")
        print(f"  [Notify] {name} ({len(data)}B)")

# ============================================================
# Main
# ============================================================
async def main():
    print("=" * 60)
    print("BYD BLE Crypto Handshake Test")
    print("=" * 60)

    # Step 1: Find device
    print("\n[1] Scanning for device...")
    devices = await BleakScanner.discover(timeout=5, return_adv=True)
    target = None
    for dev, adv in devices.values():
        if dev.name and DEVICE_NAME in dev.name:
            target = dev
            print(f"    Found: {dev.name} @ {dev.address} RSSI={adv.rssi}")
            break
    if not target:
        print("    Device not found!")
        return
    addr = target.address

    # Step 2: Generate GW keypair
    print("\n[2] Generating GW P-256 keypair...")
    gw_priv, gw_pub_raw, gw_nonce = generate_gw_keypair()
    print(f"    Nonce_GW: {gw_nonce.hex()}")
    print(f"    PUB_GW_EPH ({len(gw_pub_raw)}B): {gw_pub_raw[:16].hex()}...")

    # Step 3: Connect and do handshake
    session = DeviceSession()
    print(f"\n[3] Connecting to {addr}...")
    async with BleakClient(addr) as client:
        print(f"    Connected! MTU={client.mtu_size}")

        # Subscribe to notifications
        await client.start_notify(CHAR3_NOTIFY, lambda s, d: notification_handler(s, d, session))
        print(f"    Subscribed to CHAR3 notify")

        # Step 4: Send GW_INIT_CHL
        print(f"\n[4] Sending GW_INIT_CHL...")
        tlv_parts = build_tlv(TLV_NONCE_GW, gw_nonce)
        tlv_parts += build_tlv(TLV_PUB_GW_EPH, gw_pub_raw)
        tlv_parts += build_tlv(TLV_SUITES, bytes([0x01]))
        gw_init = build_frame(0, OP_GW_INIT, 0x00, tlv_parts)
        await client.write_gatt_char(CHAR1_WRITE, gw_init, response=True)
        print(f"    Sent {len(gw_init)}B, waiting for DEV_AUTH_RESP...")

        # Step 5: Wait for DEV_AUTH_RESP
        try:
            await asyncio.wait_for(session.got_auth_resp.wait(), timeout=15)
        except asyncio.TimeoutError:
            print("    TIMEOUT! Device did not respond.")
            return

        frm = session._auth_resp
        tlvs = frm["tlvs"]
        dev_nonce = tlvs.get(TLV_NONCE_DEV)
        dev_pub_eph = tlvs.get(TLV_PUB_DEV_EPH)
        dev_sn = tlvs.get(TLV_SN)
        dev_pid = tlvs.get(TLV_PID)
        dev_sig = tlvs.get(TLV_SIG_DEV)

        print(f"    Nonce_DEV: {dev_nonce.hex() if dev_nonce else 'MISSING'}")
        print(f"    PUB_DEV_EPH ({len(dev_pub_eph)}B): {dev_pub_eph[:16].hex() if dev_pub_eph else 'MISSING'}...")
        if dev_sn: print(f"    SN: {dev_sn.decode()}")
        if dev_pid: print(f"    PID: {dev_pid.hex()}")
        if dev_sig: print(f"    SIG_DEV: {len(dev_sig)}B DER")

        if not dev_nonce or not dev_pub_eph:
            print("    ERROR: Missing required TLVs!")
            return

        # Step 5b: Verify ECDSA signature
        if dev_sig and dev_sn and dev_pid:
            ok, err = verify_device_signature(gw_nonce, gw_pub_raw, dev_pub_eph, dev_nonce, dev_sn, dev_pid, dev_sig)
            if ok:
                print(f"    ECDSA SIG_DEV: VERIFIED OK")
            else:
                print(f"    ECDSA SIG_DEV: FAILED - {err}")
        else:
            print(f"    ECDSA SIG_DEV: SKIPPED (missing SN/PID/SIG)")

        # Step 6: Derive session key
        print(f"\n[5] Deriving session key (ECDH + HKDF)...")
        shared, k_enc = derive_session_key(gw_priv, gw_nonce, dev_pub_eph, dev_nonce)
        session.k_enc = k_enc
        session.shared = shared
        print(f"    SharedSecret: {shared.hex()}")
        print(f"    k_enc:        {k_enc.hex()}")

        # Step 7: Send AUTH_RESULT
        print(f"\n[6] Sending AUTH_RESULT (success)...")
        auth_tlv = build_tlv(TLV_AUTH_RESULT, bytes([0x01]))
        auth_frm = build_frame(0, OP_AUTH_RESULT, 0x00, auth_tlv)
        await client.write_gatt_char(CHAR1_WRITE, auth_frm, response=True)
        print(f"    Sent {len(auth_frm)}B. Handshake COMPLETE!")

        # Step 8: Send an encrypted test event (AES-128-ECB)
        print(f"\n[7] Sending encrypted double-click event...")
        tv = bytes([0x04])  # Double-click
        ct = encrypt_aes_ecb(k_enc, tv)

        event_parts = build_tlv(TLV_CIPHER, ct)
        event_frm = build_frame(1, OP_DEV_PUSH, FLAG_ENC, event_parts)

        await client.write_gatt_char(CHAR1_WRITE, event_frm, response=True)
        print(f"    Sent {len(event_frm)}B encrypted frame")

        # Step 9: Monitor indefinitely — stay connected, auto-reconnect on disconnect
        print(f"\n[8] Monitoring events (Ctrl+C to stop)...")
        event_count = len(session.touch_events)
        while client.is_connected:
            await asyncio.sleep(5)
            new_events = len(session.touch_events) - event_count
            if new_events > 0:
                print(f"    [{new_events} new events, {len(session.touch_events)} total]")
                event_count = len(session.touch_events)
        print(f"    Disconnected, will reconnect...")

async def main_loop():
    """Auto-reconnect main loop"""
    print("=" * 60)
    print("BYD BLE Car Simulator — auto-reconnect")
    print(f"Target: '{DEVICE_NAME}'")
    print("Press Ctrl+C to stop")
    print("=" * 60)

    while True:
        try:
            await main()
        except KeyboardInterrupt:
            break
        except Exception as e:
            print(f"  Connection error: {e}")

        print(f"\n  Reconnecting in 2s...")
        await asyncio.sleep(2)

    print("\nStopped.")

if __name__ == "__main__":
    try:
        asyncio.run(main_loop())
    except KeyboardInterrupt:
        print("\nStopped.")
