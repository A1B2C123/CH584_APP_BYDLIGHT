#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
BYD BLE AES-256-GCM Handshake Test
====================================
基于 ble_crypto_test.py (已验证的ECB握手)，新增 GCM 解密支持。
连接/握手流程完全相同，仅解密部分支持 auto-detect GCM vs ECB。

Usage:
  python ble_gcm_test.py
"""

import asyncio
import sys
import struct
import hashlib
import hmac
import os
from cryptography.hazmat.primitives.asymmetric import ec
from cryptography.hazmat.primitives import hashes, serialization
from cryptography.hazmat.primitives.ciphers import Cipher, algorithms, modes
from cryptography.hazmat.primitives.ciphers.aead import AESGCM
from cryptography.exceptions import InvalidSignature
from bleak import BleakClient, BleakScanner

# ============================================================
# BLE UUIDs (same as ble_crypto_test.py)
# ============================================================
SERVICE_UUID = "00003004-0000-1000-8000-00805F9B34FB"
CHAR1_WRITE   = "00000021-427d-ee7d-6974-7dc1fa381c06"
CHAR3_NOTIFY  = "00000022-427d-ee7d-6974-7dc1fa381c06"
DEVICE_NAME = "车载氛围灯"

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
    pl = len(payload) + 2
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

# ============================================================
# AES-128-ECB
# ============================================================
def pkcs7_pad(data):
    pad = 16 - len(data) % 16
    return data + bytes([pad] * pad)

def pkcs7_unpad(data):
    pad = data[-1]
    if pad == 0 or pad > 16:
        raise ValueError(f"Invalid PKCS7 padding: {pad}")
    return data[:-pad]

def ecb_encrypt(key16, plaintext):
    padded = pkcs7_pad(plaintext)
    enc = Cipher(algorithms.AES(key16), modes.ECB()).encryptor()
    return enc.update(padded) + enc.finalize()

def ecb_decrypt(key16, ciphertext):
    dec = Cipher(algorithms.AES(key16), modes.ECB()).decryptor()
    padded = dec.update(ciphertext) + dec.finalize()
    return pkcs7_unpad(padded)

# ============================================================
# AES-256-GCM
# ============================================================
def gcm_encrypt(key32, plaintext, aad=b""):
    iv = os.urandom(12)
    aesgcm = AESGCM(key32)
    ct_tag = aesgcm.encrypt(iv, plaintext, aad if aad else None)
    ct = ct_tag[:-16]
    tag = ct_tag[-16:]
    return iv, tag, ct

def gcm_decrypt(key32, iv, tag, ciphertext, aad=b""):
    aesgcm = AESGCM(key32)
    ct_tag = ciphertext + tag
    return aesgcm.decrypt(iv, ct_tag, aad if aad else None)

# ============================================================
# ECDH + HKDF key derivation
# ============================================================
def generate_gw_keypair():
    priv = ec.generate_private_key(ec.SECP256R1())
    pub = priv.public_key()
    pub_raw = pub.public_bytes(encoding=serialization.Encoding.X962,
                               format=serialization.PublicFormat.UncompressedPoint)
    return priv, pub_raw, os.urandom(16)

def verify_device_signature(gw_nonce, gw_pub_raw, dev_pub_raw, dev_nonce, dev_sn, dev_pid, dev_sig):
    to_sign = gw_nonce + dev_nonce + gw_pub_raw + dev_pub_raw + dev_sn + dev_pid
    print(f"  [VERIFY] to_sign={len(to_sign)}B, sig={len(dev_sig)}B DER")
    try:
        dev_pub = ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256R1(), bytes(dev_pub_raw))
        dev_pub.verify(bytes(dev_sig), to_sign, ec.ECDSA(hashes.SHA256()))
        return True, None
    except InvalidSignature:
        return False, "InvalidSignature"
    except Exception as e:
        return False, f"{type(e).__name__}: {e}"

def derive_session_key(gw_priv, gw_nonce, dev_pub_raw, dev_nonce):
    dev_pub = ec.EllipticCurvePublicKey.from_encoded_point(ec.SECP256R1(), bytes(dev_pub_raw))
    shared = gw_priv.exchange(ec.ECDH(), dev_pub)
    salt = hashlib.sha256(gw_nonce + dev_nonce).digest()
    prk = hmac.new(salt, shared, hashlib.sha256).digest()
    k_enc = hmac.new(prk, HKDF_INFO + b"\x01", hashlib.sha256).digest()
    return shared, k_enc  # full 32 bytes

# ============================================================
# BLE Callbacks
# ============================================================
class DeviceSession:
    def __init__(self):
        self.k_enc = None
        self.got_auth_resp = asyncio.Event()
        self.got_dev_push = asyncio.Event()
        self._auth_resp = None
        self.touch_events = []

EVENT_NAMES = {
    0x03: "Click", 0x04: "DblClick", 0x05: "LongPress",
    0x06: "SlideUp", 0x07: "SlideDn",
}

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
        tlvs = frm["tlvs"]
        flags = data[5] if len(data) > 5 else 0
        is_enc = bool(flags & FLAG_ENC)

        if is_enc and session.k_enc:
            # Auto-detect: GCM has IV+TAG+CIPHER, ECB has only CIPHER
            if TLV_IV in tlvs and TLV_TAG in tlvs and TLV_CIPHER in tlvs:
                iv, tag, ct = tlvs[TLV_IV], tlvs[TLV_TAG], tlvs[TLV_CIPHER]
                try:
                    pt = gcm_decrypt(session.k_enc, iv, tag, ct)
                    evt = pt[0]
                    val = pt[1] if len(pt) > 1 else 0
                    name = EVENT_NAMES.get(evt, f"0x{evt:02X}")
                    print(f"  [Event GCM] {name} val={val} pt={pt.hex()}")
                except Exception as e:
                    print(f"  [Event GCM] Decrypt FAILED: {e}")
            elif TLV_CIPHER in tlvs:
                ct = tlvs[TLV_CIPHER]
                try:
                    pt = ecb_decrypt(session.k_enc[:16], ct)
                    evt = pt[0]
                    val = pt[1] if len(pt) > 1 else 0
                    name = EVENT_NAMES.get(evt, f"0x{evt:02X}")
                    print(f"  [Event ECB] {name} val={val} pt={pt.hex()}")
                except Exception as e:
                    print(f"  [Event ECB] Decrypt FAILED: {e}")
            else:
                print(f"  [Event] encrypted but no CIPHER TLV, keys={[f'0x{k:02X}' for k in tlvs.keys()]}")
        elif is_enc:
            print(f"  [Event] encrypted but no session key")
        else:
            raw = data[11:-3] if len(data) > 14 else data
            print(f"  [Event plaintext] {raw.hex()}")

        session.touch_events.append(frm)
        session.got_dev_push.set()
    else:
        name = {OP_GW_INIT:"GW_INIT", OP_AUTH_RESULT:"AUTH_RESULT", 0x2000:"QUERY_CAP"}.get(op, f"0x{op:04X}")
        print(f"  [Notify] {name} ({len(data)}B)")

# ============================================================
# Main
# ============================================================
async def safe_write(client, char_uuid, data, response=True, retries=3):
    """Write to GATT char with retry on Windows BLE cancellation errors."""
    for attempt in range(retries):
        if not client.is_connected:
            raise ConnectionError("BLE disconnected")
        try:
            await client.write_gatt_char(char_uuid, data, response=response)
            return
        except Exception as e:
            print(f"    Write failed (attempt {attempt+1}/{retries}): {e}")
            if attempt < retries - 1:
                await asyncio.sleep(1)
            else:
                raise

async def main():
    print("=" * 60)
    print("BYD BLE Car Simulator — AES-256-GCM (auto-detect ECB)")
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
    print(f"    Nonce_GW ({len(gw_nonce)}B): {gw_nonce.hex()}")
    print(f"    PUB_GW_EPH ({len(gw_pub_raw)}B): {gw_pub_raw[:16].hex()}...")

    # Step 3: Connect
    session = DeviceSession()
    print(f"\n[3] Connecting to {addr}...")
    async with BleakClient(addr) as client:
        print(f"    Connected! MTU={client.mtu_size}")

        await client.start_notify(CHAR3_NOTIFY, lambda s, d: notification_handler(s, d, session))
        print(f"    Subscribed to CHAR3 notify")
        await asyncio.sleep(1)  # let BLE link stabilize after CCCD write

        # Step 4: Send GW_INIT_CHL
        print(f"\n[4] Sending GW_INIT_CHL...")
        tlv_parts = build_tlv(TLV_NONCE_GW, gw_nonce)
        tlv_parts += build_tlv(TLV_PUB_GW_EPH, gw_pub_raw)
        tlv_parts += build_tlv(TLV_SUITES, bytes([0x01]))
        gw_init = build_frame(0, OP_GW_INIT, 0x00, tlv_parts)
        try:
            await safe_write(client, CHAR1_WRITE, gw_init, response=True)
            print(f"    Sent {len(gw_init)}B, waiting for DEV_AUTH_RESP...")
        except Exception as e:
            print(f"    GW_INIT_CHL FAILED: {e}")
            return

        # Step 5: Wait for DEV_AUTH_RESP
        try:
            await asyncio.wait_for(session.got_auth_resp.wait(), timeout=15)
        except asyncio.TimeoutError:
            print("    TIMEOUT! Device did not respond.")
            return

        frm = session._auth_resp
        tlvs = frm["tlvs"]
        dev_nonce   = tlvs.get(TLV_NONCE_DEV)
        dev_pub_eph = tlvs.get(TLV_PUB_DEV_EPH)
        dev_sn      = tlvs.get(TLV_SN)
        dev_pid     = tlvs.get(TLV_PID)
        dev_sig     = tlvs.get(TLV_SIG_DEV)

        print(f"    Nonce_DEV ({len(dev_nonce)}B): {dev_nonce.hex()}")
        print(f"    PUB_DEV_EPH ({len(dev_pub_eph)}B): {dev_pub_eph[:16].hex()}...")
        if dev_sn: print(f"    SN: {dev_sn.decode()}")
        if dev_pid: print(f"    PID: {dev_pid.hex()}")
        if dev_sig: print(f"    SIG_DEV: {len(dev_sig)}B DER")

        if not dev_nonce or not dev_pub_eph:
            print("    ERROR: Missing required TLVs!")
            return

        # Step 5b: Verify ECDSA
        if dev_sig and dev_sn and dev_pid:
            ok, err = verify_device_signature(gw_nonce, gw_pub_raw, dev_pub_eph, dev_nonce, dev_sn, dev_pid, dev_sig)
            print(f"    ECDSA: {'VERIFIED OK' if ok else f'FAILED - {err}'}")
        else:
            print(f"    ECDSA: SKIPPED (missing fields)")

        # Step 6: Derive session key
        print(f"\n[5] Deriving session key (ECDH + HKDF)...")
        shared, k_enc = derive_session_key(gw_priv, gw_nonce, dev_pub_eph, dev_nonce)
        session.k_enc = k_enc
        print(f"    SharedSecret ({len(shared)}B): {shared.hex()}")
        print(f"    k_enc ({len(k_enc)}B): {k_enc.hex()}")

        # Step 7: Send AUTH_RESULT
        print(f"\n[6] Sending AUTH_RESULT (success)...")
        await asyncio.sleep(2)  # wait for BLE link to stabilize after ECDSA
        auth_tlv = build_tlv(TLV_AUTH_RESULT, bytes([0x01]))
        auth_frm = build_frame(0, OP_AUTH_RESULT, 0x00, auth_tlv)
        print(f"    Frame ({len(auth_frm)}B): {auth_frm.hex()}")
        if not client.is_connected:
            print(f"    DISCONNECTED before AUTH_RESULT!")
            return
        try:
            await safe_write(client, CHAR1_WRITE, auth_frm, response=False)
            print(f"    Sent AUTH_RESULT (write_no_resp). Handshake COMPLETE!")
        except Exception as e:
            print(f"    AUTH_RESULT write_no_resp failed: {e}, trying with response...")
            try:
                await safe_write(client, CHAR1_WRITE, auth_frm, response=True)
                print(f"    Sent AUTH_RESULT (write_with_resp). Handshake COMPLETE!")
            except Exception as e2:
                print(f"    AUTH_RESULT FAILED: {e2}")
                return

        # Step 8: Monitor — stay connected, wait for device touch events
        print(f"\n[7] Monitoring events (Ctrl+C to stop)...")
        print(f"    Device touch events will appear below:\n")
        event_count = len(session.touch_events)
        while client.is_connected:
            await asyncio.sleep(5)
            new_events = len(session.touch_events) - event_count
            if new_events > 0:
                print(f"    [{new_events} new events, {len(session.touch_events)} total]")
                event_count = len(session.touch_events)
        print(f"    Disconnected, will reconnect...")

# ============================================================
# Auto-reconnect loop
# ============================================================
async def main_loop():
    print("=" * 60)
    print("BYD BLE Car Simulator — AES-256-GCM — auto-reconnect")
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
