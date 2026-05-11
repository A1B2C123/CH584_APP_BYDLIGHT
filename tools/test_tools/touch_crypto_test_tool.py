#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""
BYD拾音氛围灯 Touch Event Encryption Test Tool
==========================================
A GUI tool for testing touch event encryption/decryption with CH584 device.

Author: AI Assistant
Date: 2026-05-09
Version: 1.0.0

Dependencies:
    - ecdsa (for ECDSA operations)
    - pycryptodome (for AES-GCM encryption)
    - tkinter (usually included with Python)

Install: pip install ecdsa pycryptodome
"""

import sys
import os
import struct
import hashlib
import binascii
from typing import Tuple, List, Optional, Dict, Any

try:
    import tkinter as tk
    from tkinter import ttk, scrolledtext, messagebox, filedialog
except ImportError:
    print("Error: tkinter not found. Please install Python with tkinter support.")
    sys.exit(1)

try:
    from ecdsa import SigningKey, VerifyingKey, NIST256p, BadSignatureError
    from ecdsa.util import sigencode_der, sigdecode_der
except ImportError:
    print("Error: ecdsa not installed. Run: pip install ecdsa")
    sys.exit(1)

try:
    from Crypto.Cipher import AES
except ImportError:
    print("Error: pycryptodome not installed. Run: pip install pycryptodome")
    sys.exit(1)


# =============================================================================
# Protocol Constants (matching CH584 firmware)
# =============================================================================

class FrameHeader:
    HDR0 = 0xA9
    HDR1 = 0xCE
    HDR2 = 0x31
    TAIL = 0x4E
    VERSION = 0x10

class BizID:
    TOUCH = 0x02
    CRYPTO = 0x03

class Opcode:
    EVENT_NOTIFY = 0x2010  # Touch event notification

class TLVType:
    IV = 0x23       # Initialization Vector (12 bytes)
    TAG = 0x24      # GCM Authentication Tag (16 bytes)
    CIPHER = 0x25   # Ciphertext (variable length)

class TouchEvent:
    CLICK = 0x03
    DOUBLE_CLICK = 0x04
    LONG_PRESS = 0x05
    SLIDE_UP = 0x06
    SLIDE_DOWN = 0x07


# =============================================================================
# Cryptography Helper Class
# =============================================================================

class CryptoEngine:
    """Handles ECDH key exchange, ECDSA signing, and AES-GCM encryption."""

    def __init__(self):
        self.device_private_key = None
        self.device_public_key = None
        self.gateway_private_key = None
        self.gateway_public_key = None
        self.shared_secret = None
        self.aes_key = None
        self.aes_iv = None

    def generate_key_pair(self) -> Tuple[bytes, bytes]:
        """Generate an ECDSA/ECDH key pair (P-256)."""
        sk = SigningKey.generate(curve=NIST256p)
        vk = sk.get_verifying_key()
        private_bytes = sk.to_string()
        public_bytes = b'\x04' + vk.to_string()  # Uncompressed format (65 bytes)
        return private_bytes, public_bytes

    def compute_shared_secret(self, private_key: bytes, peer_public_key: bytes) -> bytes:
        """Compute ECDH shared secret (simplified for demo)."""
        from ecdsa.ellipticcurve import Point
        # This is a simplified version - real implementation would use proper ECDH
        # For now, we'll use a hash-based approach for demonstration
        combined = private_key + peer_public_key
        return hashlib.sha256(combined).digest()

    def hkdf_extract(self, salt: bytes, ikm: bytes) -> bytes:
        """HKDF Extract step."""
        return hashlib.sha256(salt + ikm).digest()

    def hkdf_expand(self, prk: bytes, info: bytes, length: int) -> bytes:
        """HKDF Expand step."""
        hash_len = 32  # SHA-256 output length
        n = (length + hash_len - 1) // hash_len
        okm = b''
        t = b''
        for i in range(1, n + 1):
            t = hashlib.sha256(t + info + bytes([i]) + prk).digest()
            okm += t
        return okm[:length]

    def derive_keys(self, shared_secret: bytes) -> Tuple[bytes, bytes]:
        """Derive AES key and IV from shared secret using HKDF."""
        salt = b'BYD-Touch-Salt-2024'
        info = b'BYD-Touch-Key-Expansion'
        prk = self.hkdf_extract(salt, shared_secret)
        key_material = self.hkdf_expand(prk, info, 32 + 12)  # 32-byte AES key + 12-byte IV
        aes_key = key_material[:32]
        aes_iv = key_material[32:44]
        return aes_key, aes_iv

    def aes_gcm_encrypt(self, plaintext: bytes, iv: bytes, key: bytes) -> Tuple[bytes, bytes]:
        """Encrypt using AES-256-GCM. Returns (ciphertext, tag)."""
        cipher = AES.new(key, AES.MODE_GCM, nonce=iv)
        ciphertext, tag = cipher.encrypt_and_digest(plaintext)
        return ciphertext, tag

    def aes_gcm_decrypt(self, ciphertext: bytes, iv: bytes, tag: bytes, key: bytes) -> bytes:
        """Decrypt using AES-256-GCM."""
        cipher = AES.new(key, AES.MODE_GCM, nonce=iv)
        plaintext = cipher.decrypt_and_verify(ciphertext, tag)
        return plaintext

    def sign_message(self, private_key: bytes, message: bytes) -> bytes:
        """Sign message using ECDSA (SHA-256 with DER encoding)."""
        sk = SigningKey.from_string(private_key, curve=NIST256p)
        signature = sk.sign(message, sigencode=sigencode_der, hashfunc=hashlib.sha256)
        return signature

    def verify_signature(self, public_key: bytes, message: bytes, signature: bytes) -> bool:
        """Verify ECDSA signature."""
        try:
            if public_key[0] == 0x04:  # Uncompressed format
                vk = VerifyingKey.from_string(public_key[1:], curve=NIST256p)
            else:
                vk = VerifyingKey.from_string(public_key, curve=NIST256p)
            vk.verify(signature, message, sigdecode=sigdecode_der, hashfunc=hashlib.sha256)
            return True
        except BadSignatureError:
            return False
        except Exception as e:
            print(f"Verification error: {e}")
            return False


# =============================================================================
# Frame Parser / Builder
# =============================================================================

class TouchFrameParser:
    """Parse and build touch event frames."""

    @staticmethod
    def crc16_modbus(data: bytes) -> int:
        """Calculate CRC16-MODBUS."""
        crc = 0xFFFF
        for byte in data:
            crc ^= byte
            for _ in range(8):
                if crc & 0x0001:
                    crc = (crc >> 1) ^ 0xA001
                else:
                    crc >>= 1
        return crc

    @staticmethod
    def parse_frame(frame: bytes) -> Dict[str, Any]:
        """Parse a complete touch event frame."""
        if len(frame) < 11:
            raise ValueError("Frame too short")

        result = {
            'raw': frame,
            'header': {
                'hdr': frame[0:3],
                'version': frame[3],
                'biz_id': frame[4],
                'flags': frame[5],
                'seq': frame[6],
                'opcode': (frame[7] << 8) | frame[8],
                'payload_len': (frame[9] << 10) | frame[10],  # Big-endian
            },
            'encrypted': bool(frame[5] & 0x40),
            'tlvs': [],
            'payload_raw': None,
            'crc': None,
            'tail': None,
            'valid': False
        }

        # Check header
        if frame[0] != FrameHeader.HDR0 or frame[1] != FrameHeader.HDR1 or frame[2] != FrameHeader.HDR2:
            result['error'] = "Invalid frame header"
            return result

        payload_len = result['header']['payload_len']
        offset = 11

        if result['encrypted']:
            # Parse TLV structure
            while offset < 11 + payload_len - 2:  # -2 for CRC
                if offset + 3 > len(frame):
                    break
                t_type = frame[offset]
                t_len = (frame[offset+1] << 8) | frame[offset+2]
                if offset + 3 + t_len > len(frame):
                    break
                t_value = frame[offset+3:offset+3+t_len]

                result['tlvs'].append({
                    'type': t_type,
                    'length': t_len,
                    'value': t_value
                })

                offset += 3 + t_len

            # CRC and tail
            if offset + 2 <= len(frame):
                result['crc'] = (frame[offset] << 8) | frame[offset+1]
                offset += 2
            if offset < len(frame):
                result['tail'] = frame[offset]

            # Validate CRC
            payload_data = frame[11:11+payload_len-2]
            expected_crc = TouchFrameParser.crc16_modbus(payload_data)
            result['valid'] = (result['crc'] == expected_crc)
            if not result['valid']:
                result['error'] = f"CRC mismatch: got 0x{result['crc']:04X}, expected 0x{expected_crc:04X}"

        else:
            # Plaintext mode: TV data directly
            tv_data = frame[11:11+payload_len-2]
            result['payload_raw'] = tv_data
            if offset + payload_len <= len(frame):
                crc_offset = 11 + payload_len - 2
                result['crc'] = (frame[crc_offset] << 8) | frame[crc_offset+1]
                tail_offset = crc_offset + 2
                if tail_offset < len(frame):
                    result['tail'] = frame[tail_offset]

            # Validate CRC
            expected_crc = TouchFrameParser.crc16_modbus(tv_data)
            result['valid'] = (result['crc'] == expected_crc)

        # Validate tail
        if result['tail'] is not None and result['tail'] != FrameHeader.TAIL:
            result['valid'] = False
            if 'error' not in result:
                result['error'] = f"Invalid tail byte: 0x{result['tail']:02X}"

        return result

    @staticmethod
    def build_encrypted_frame(seq: int, iv: bytes, tag: bytes, ciphertext: bytes) -> bytes:
        """Build encrypted touch event frame."""
        # Header
        frame = bytearray()
        frame += bytes([FrameHeader.HDR0, FrameHeader.HDR1, FrameHeader.HDR2])
        frame += bytes([FrameHeader.VERSION])
        frame += bytes([BizID.TOUCH])
        frame += bytes([0x40])  # ENC flag
        frame += bytes([seq & 0xFF])
        frame += struct.pack('>H', Opcode.EVENT_NOTIFY)

        # Calculate payload length: TLVs + CRC
        payload_len = 3 + len(iv) + 3 + len(tag) + 3 + len(ciphertext) + 2
        frame += struct.pack('>H', payload_len)

        # TLV: IV
        frame += bytes([TLVType.IV])
        frame += struct.pack('>H', len(iv))
        frame += iv

        # TLV: TAG
        frame += bytes([TLVType.TAG])
        frame += struct.pack('>H', len(tag))
        frame += tag

        # TLV: Ciphertext
        frame += bytes([TLVType.CIPHER])
        frame += struct.pack('>H', len(ciphertext))
        frame += ciphertext

        # CRC
        payload_data = bytes(frame[11:])
        crc = TouchFrameParser.crc16_modbus(payload_data)
        frame += struct.pack('>H', crc)

        # Tail
        frame += bytes([FrameHeader.TAIL])

        return bytes(frame)

    @staticmethod
    def build_plaintext_frame(seq: int, tv_data: bytes) -> bytes:
        """Build plaintext touch event frame."""
        frame = bytearray()
        frame += bytes([FrameHeader.HDR0, FrameHeader.HDR1, FrameHeader.HDR2])
        frame += bytes([FrameHeader.VERSION])
        frame += bytes([BizID.TOUCH])
        frame += bytes([0x00])  # No encryption
        frame += bytes([seq & 0xFF])
        frame += struct.pack('>H', Opcode.EVENT_NOTIFY)

        payload_len = len(tv_data) + 2  # TV + CRC
        frame += struct.pack('>H', payload_len)

        # TV data
        frame += tv_data

        # CRC
        crc = TouchFrameParser.crc16_modbus(tv_data)
        frame += struct.pack('>H', crc)

        # Tail
        frame += bytes([FrameHeader.TAIL])

        return bytes(frame)


# =============================================================================
# Main Application GUI
# =============================================================================

class TouchCryptoTestApp:
    """Main application class for the GUI test tool."""

    def __init__(self, root: tk.Tk):
        self.root = root
        self.root.title("BYD拾音氛围灯 Touch Event Encryption Test Tool v1.0")
        self.root.geometry("1000x700")
        self.root.minsize(800, 600)

        self.crypto = CryptoEngine()
        self.parser = TouchFrameParser()

        # Generate default keys for testing
        self.default_aes_key = bytes(range(32))  # Simple test key
        self.default_aes_iv = bytes(range(12))     # Simple test IV

        self.setup_ui()
        self.log("Application initialized. Ready for testing.")

    def setup_ui(self):
        """Setup the user interface."""
        # Main notebook (tabs)
        notebook = ttk.Notebook(self.root)
        notebook.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)

        # Tab 1: Decrypt (Device → Gateway)
        tab_decrypt = ttk.Frame(notebook)
        notebook.add(tab_decrypt, text="📥 Decrypt (Device→GW)")

        # Tab 2: Encrypt (Gateway → Device)
        tab_encrypt = ttk.Frame(notebook)
        notebook.add(tab_encrypt, text="📤 Encrypt (GW→Device)")

        # Tab 3: Key Management
        tab_keys = ttk.Frame(notebook)
        notebook.add(tab_keys, text="🔑 Key Management")

        # Tab 4: Protocol Info
        tab_info = ttk.Frame(notebook)
        notebook.add(tab_info, text="📖 Protocol Info")

        self.setup_decrypt_tab(tab_decrypt)
        self.setup_encrypt_tab(tab_encrypt)
        self.setup_keys_tab(tab_keys)
        self.setup_info_tab(tab_info)

        # Status bar
        status_frame = ttk.Frame(self.root)
        status_frame.pack(fill=tk.X, side=tk.BOTTOM)
        self.status_var = tk.StringVar(value="Ready")
        ttk.Label(status_frame, textvariable=self.status_var, relief=tk.SUNKEN).pack(fill=tk.X)

    def setup_decrypt_tab(self, parent):
        """Setup the decryption tab."""
        # Input section
        input_frame = ttk.LabelFrame(parent, text="Input (Hex string from nRF Connect)", padding=10)
        input_frame.pack(fill=tk.X, padx=5, pady=5)

        ttk.Label(input_frame, text="Paste the hex data received from device:").pack(anchor=tk.W)
        self.decrypt_input = scrolledtext.ScrolledText(input_frame, height=4, width=80)
        self.decrypt_input.pack(fill=tk.X, pady=5)

        btn_frame = ttk.Frame(input_frame)
        btn_frame.pack(fill=tk.X)
        ttk.Button(btn_frame, text="🔍 Parse Frame", command=self.parse_frame).pack(side=tk.LEFT, padx=2)
        ttk.Button(btn_frame, text="🔓 Decrypt", command=self.decrypt_frame).pack(side=tk.LEFT, padx=2)
        ttk.Button(btn_frame, text="🗑️ Clear", command=lambda: self.decrypt_input.delete(1.0, tk.END)).pack(side=tk.LEFT, padx=2)

        # AES Key/IV section
        key_frame = ttk.LabelFrame(parent, text="AES Key & IV (for decryption)", padding=10)
        key_frame.pack(fill=tk.X, padx=5, pady=5)

        key_grid = ttk.Frame(key_frame)
        key_grid.pack(fill=tk.X)

        ttk.Label(key_grid, text="AES Key (32 bytes hex):").grid(row=0, column=0, sticky=tk.W)
        self.aes_key_entry = ttk.Entry(key_grid, width=70)
        self.aes_key_entry.grid(row=0, column=1, sticky=tk.EW, padx=5)
        self.aes_key_entry.insert(0, self.default_aes_key.hex())

        ttk.Label(key_grid, text="AES IV (12 bytes hex):").grid(row=1, column=0, sticky=tk.W)
        self.aes_iv_entry = ttk.Entry(key_grid, width=70)
        self.aes_iv_entry.grid(row=1, column=1, sticky=tk.EW, padx=5)
        self.aes_iv_entry.insert(0, self.default_aes_iv.hex())

        key_grid.columnconfigure(1, weight=1)

        # Output section
        output_frame = ttk.LabelFrame(parent, text="Output / Log", padding=10)
        output_frame.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)

        self.decrypt_output = scrolledtext.ScrolledText(output_frame, height=15, width=80)
        self.decrypt_output.pack(fill=tk.BOTH, expand=True)

    def setup_encrypt_tab(self, parent):
        """Setup the encryption tab."""
        # Touch event selection
        event_frame = ttk.LabelFrame(parent, text="Touch Event Type", padding=10)
        event_frame.pack(fill=tk.X, padx=5, pady=5)

        self.event_type_var = tk.StringVar(value="DOUBLE_CLICK")
        events = [
            ("Click (0x03)", TouchEvent.CLICK),
            ("Double Click (0x04)", TouchEvent.DOUBLE_CLICK),
            ("Long Press (0x05)", TouchEvent.LONG_PRESS),
            ("Slide Up (0x06)", TouchEvent.SLIDE_UP),
            ("Slide Down (0x07)", TouchEvent.SLIDE_DOWN),
        ]
        for text, value in events:
            ttk.Radiobutton(event_frame, text=text, value=value, variable=self.event_type_var).pack(anchor=tk.W)

        # Slide value (only for slide events)
        slide_frame = ttk.Frame(event_frame)
        slide_frame.pack(fill=tk.X, pady=5)
        ttk.Label(slide_frame, text="Slide Value (1-6):").pack(side=tk.LEFT)
        self.slide_value = ttk.Spinbox(slide_frame, from_=1, to=6, width=5)
        self.slide_value.pack(side=tk.LEFT, padx=5)
        self.slide_value.set("3")

        # Options
        opt_frame = ttk.LabelFrame(parent, text="Encryption Options", padding=10)
        opt_frame.pack(fill=tk.X, padx=5, pady=5)

        self.encrypt_mode_var = tk.BooleanVar(value=True)
        ttk.Checkbutton(opt_frame, text="Enable Encryption (AES-256-GCM)", variable=self.encrypt_mode_var).pack(anchor=tk.W)

        self.seq_var = tk.IntVar(value=0)
        seq_frame = ttk.Frame(opt_frame)
        seq_frame.pack(fill=tk.X, pady=5)
        ttk.Label(seq_frame, text="Sequence Number:").pack(side=tk.LEFT)
        ttk.Spinbox(seq_frame, from_=0, to=255, textvariable=self.seq_var, width=5).pack(side=tk.LEFT, padx=5)

        # Action buttons
        action_frame = ttk.Frame(parent)
        action_frame.pack(fill=tk.X, padx=5, pady=5)
        ttk.Button(action_frame, text="🔒 Build & Encrypt Frame", command=self.encrypt_event).pack(side=tk.LEFT, padx=2)
        ttk.Button(action_frame, text="📋 Copy to Clipboard", command=self.copy_to_clipboard).pack(side=tk.LEFT, padx=2)

        # Output
        output_frame = ttk.LabelFrame(parent, text="Generated Frame (send via nRF Connect)", padding=10)
        output_frame.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)

        self.encrypt_output = scrolledtext.ScrolledText(output_frame, height=12, width=80)
        self.encrypt_output.pack(fill=tk.BOTH, expand=True)

    def setup_keys_tab(self, parent):
        """Setup the key management tab."""
        # Key generation
        gen_frame = ttk.LabelFrame(parent, text="Generate Key Pair", padding=10)
        gen_frame.pack(fill=tk.X, padx=5, pady=5)

        ttk.Button(gen_frame, text="🔑 Generate New Key Pair", command=self.generate_keys).pack(pady=5)

        self.key_output = scrolledtext.ScrolledText(gen_frame, height=8, width=70)
        self.key_output.pack(fill=tk.X)

        # Current keys display
        current_frame = ttk.LabelFrame(parent, text="Current Keys", padding=10)
        current_frame.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)

        self.keys_display = scrolledtext.ScrolledText(current_frame, height=15, width=70)
        self.keys_display.pack(fill=tk.BOTH, expand=True)

    def setup_info_tab(self, parent):
        """Setup the protocol information tab."""
        info_text = """
╔══════════════════════════════════════════════════════════════╗
║           BYD LED Touch Event Protocol Reference              ║
╠══════════════════════════════════════════════════════════════╣
║                                                              ║
║  📦 Frame Structure (Encrypted Mode):                        ║
║  ┌──────┬──────┬──────┬──────┬──────┬──────┬────────┬───────┐ ║
║  │ 0xA9 │ 0xCE │ 0x31 │ Ver  │ Biz  │Flags │ Opcode │Payload│ ║
║  ├──────┼──────┼──────┼──────┼──────┼──────┼────────┼───────┤ ║
║  │ Hdr0 │ Hdr1 │ Hdr2 │ 0x10 │ 0x02 │ 0x40 │ 0x2010 │  TLV  │ ║
║  └──────┴──────┴──────┴──────┴──────┴──────┴────────┴───────┘ ║
║                                                              ║
║  🔐 Encrypted Payload (TLV format):                         ║
║  ┌─────┬────────┬────────────┬────────┐                     ║
║  │Type │ Length │   Value    │ Desc   │                     ║
║  ├─────┼────────┼────────────┼────────┤                     ║
║  │0x23 │ 0x0012 │  12 bytes  │ IV     │                     ║
║  │0x24 │ 0x0010 │  16 bytes  │ GCM Tag│                     ║
║  │0x25 │ 0xNNNN │  N bytes   │ Cipher │                     ║
║  └─────┴────────┴────────────┴────────┘                     ║
║                                                              ║
║  🎮 Touch Event Types:                                      ║
║  ┌────────────────┬──────────┬─────────────────────────────┐ ║
║  │ Event          │ Value    │ Data Format                 │ ║
║  ├────────────────┼──────────┼─────────────────────────────┤ ║
║  │ Click          │ 0x03     │ [T] only                   │ ║
║  │ Double Click   │ 0x04     │ [T] only                   │ ║
║  │ Long Press     │ 0x05     │ [T] only                   │ ║
║  │ Slide Up       │ 0x06     │ [T, V] (direction, steps)  │ ║
║  │ Slide Down     │ 0x07     │ [T, V] (direction, steps)  │ ║
║  └────────────────┴──────────┴─────────────────────────────┘ ║
║                                                              ║
║  🔧 Encryption Parameters:                                  ║
║  • Algorithm: AES-256-GCM                                   ║
║  • IV Size: 12 bytes                                        ║
║  • Tag Size: 16 bytes                                       ║
║  • Key Derivation: HKDF-SHA256                              ║
║                                                              ║
║  ✅ Testing Workflow:                                       ║
║  1. Use nRF Connect to connect to CH584 device             ║
║  2. Enable notifications on Event Characteristic           ║
║  3. Perform touch operations on device                     ║
║  4. Copy received hex data to this tool's Input field      ║
║  5. Click "Parse Frame" to analyze structure               ║
║  6. Click "Decrypt" to reveal plaintext                    ║
║                                                              ║
║  📝 Notes:                                                  ║
║  • Flags bit 6 (0x40): Enable encryption                   ║
║  • CRC algorithm: CRC16-MODBUS                             ║
║  • Tail byte: 0x4E                                         ║
║  • All multi-byte values are big-endian                     ║
║                                                              ║
╚══════════════════════════════════════════════════════════════╝
"""
        info_display = scrolledtext.ScrolledText(parent, height=30, width=90)
        info_display.pack(fill=tk.BOTH, expand=True, padx=5, pady=5)
        info_display.insert(tk.END, info_text)
        info_display.config(state=tk.DISABLED)

    # =========================================================================
    # Action Handlers
    # =========================================================================

    def log(self, message: str):
        """Log message to decrypt output window."""
        timestamp = __import__('datetime').datetime.now().strftime("%H:%M:%S")
        self.decrypt_output.insert(tk.END, f"[{timestamp}] {message}\n")
        self.decrypt_output.see(tk.END)
        self.status_var.set(message[:50])

    def parse_frame(self):
        """Parse the input hex frame."""
        hex_str = self.decrypt_input.get(1.0, tk.END).strip()
        if not hex_str:
            messagebox.showwarning("Warning", "Please paste hex data first!")
            return

        try:
            # Remove spaces and newlines
            hex_clean = ''.join(hex_str.split())
            frame_bytes = bytes.fromhex(hex_clean)

            self.log(f"Parsing {len(frame_bytes)} bytes...")
            result = self.parser.parse_frame(frame_bytes)

            # Display parsed result
            output = []
            output.append("=" * 60)
            output.append("FRAME PARSE RESULT")
            output.append("=" * 60)
            output.append(f"Total Length: {len(frame_bytes)} bytes")
            output.append(f"Valid: {'✅ YES' if result['valid'] else '❌ NO'}")

            if 'error' in result:
                output.append(f"❌ Error: {result['error']}")

            hdr = result['header']
            output.append(f"\n--- Header ---")
            output.append(f"Version: 0x{hdr['version']:02X}")
            output.append(f"Biz ID: 0x{hdr['biz_id']:02X} ({'Touch' if hdr['biz_id']==2 else 'Other'})")
            output.append(f"Flags: 0x{hdr['flags']:02X} (ENC={'ON' if result['encrypted'] else 'OFF'})")
            output.append(f"Seq: {hdr['seq']}")
            output.append(f"Opcode: 0x{hdr['opcode']:04X}")
            output.append(f"Payload Length: {hdr['payload_len']} bytes")

            if result['encrypted']:
                output.append(f"\n--- TLV Data ---")
                for i, tlv in enumerate(result['tlvs']):
                    type_name = {
                        0x23: "IV",
                        0x24: "TAG",
                        0x25: "CIPHER"
                    }.get(tlv['type'], f"Unknown(0x{tlv['type']:02X})")
                    output.append(f"  [{i}] Type: 0x{tlv['type']:02X} ({type_name})")
                    output.append(f"      Length: {tlv['length']} bytes")
                    output.append(f"      Value: {tlv['value'].hex()}")

                output.append(f"\n--- Checksums ---")
                output.append(f"CRC: 0x{result['crc']:04X}" if result['crc'] else "CRC: N/A")
                output.append(f"Tail: 0x{result['tail']:02X}" if result['tail'] else "Tail: N/A")
            else:
                output.append(f"\n--- Plaintext Data ---")
                if result['payload_raw']:
                    output.append(f"TV Data: {result['payload_raw'].hex()}")
                    if len(result['payload_raw']) >= 1:
                        event_type = result['payload_raw'][0]
                        event_name = {
                            0x03: "Click",
                            0x04: "Double Click",
                            0x05: "Long Press",
                            0x06: "Slide Up",
                            0x07: "Slide Down"
                        }.get(event_type, f"Unknown(0x{event_type:02X})")
                        output.append(f"Event Type: 0x{event_type:02X} ({event_name})")
                        if len(result['payload_raw']) >= 2:
                            output.append(f"Event Value: {result['payload_raw'][1]}")

            output.append("\n" + "=" * 60)

            self.decrypt_output.delete(1.0, tk.END)
            self.decrypt_output.insert(tk.END, '\n'.join(output))

        except ValueError as e:
            messagebox.showerror("Error", f"Invalid hex data: {e}")
        except Exception as e:
            messagebox.showerror("Error", f"Parse error: {e}")

    def decrypt_frame(self):
        """Decrypt the parsed frame."""
        hex_str = self.decrypt_input.get(1.0, tk.END).strip()
        if not hex_str:
            messagebox.showwarning("Warning", "Please parse a frame first!")
            return

        try:
            hex_clean = ''.join(hex_str.split())
            frame_bytes = bytes.fromhex(hex_clean)
            result = self.parser.parse_frame(frame_bytes)

            if not result['encrypted']:
                self.log("⚠️ Frame is not encrypted (plaintext mode)")
                return

            if not result['valid']:
                self.log("❌ Cannot decrypt: frame validation failed!")
                return

            # Get AES key and IV
            aes_key_hex = self.aes_key_entry.get().strip()
            aes_iv_hex = self.aes_iv_entry.get().strip()

            if not aes_key_hex or not aes_iv_hex:
                messagebox.showwarning("Warning", "Please enter AES key and IV!")
                return

            try:
                aes_key = bytes.fromhex(aes_key_hex)
                aes_iv = bytes.fromhex(aes_iv_hex)
            except ValueError:
                messagebox.showerror("Error", "Invalid hex format for key or IV!")
                return

            if len(aes_key) != 32:
                messagebox.showerror("Error", f"AES key must be 32 bytes, got {len(aes_key)}!")
                return
            if len(aes_iv) != 12:
                messagebox.showerror("Error", f"AES IV must be 12 bytes, got {len(aes_iv)}!")
                return

            # Extract TLV values
            iv = tag = ciphertext = None
            for tlv in result['tlvs']:
                if tlv['type'] == TLVType.IV:
                    iv = tlv['value']
                elif tlv['type'] == TLVType.TAG:
                    tag = tlv['value']
                elif tlv['type'] == TLVType.CIPHER:
                    ciphertext = tlv['value']

            if not all([iv, tag, ciphertext]):
                self.log("❌ Missing required TLV fields (IV/TAG/CIPHER)")
                return

            self.log(f"Decrypting with provided key...")
            self.log(f"  IV: {iv.hex()}")
            self.log(f"  TAG: {tag.hex()}")
            self.log(f"  Ciphertext ({len(ciphertext)} bytes): {ciphertext.hex()}")

            # Decrypt
            try:
                plaintext = self.crypto.aes_gcm_decrypt(ciphertext, iv, tag, aes_key)

                # Parse decrypted touch event
                output = []
                output.append("=" * 60)
                output.append("✅ DECRYPTION SUCCESSFUL!")
                output.append("=" * 60)
                output.append(f"Plaintext ({len(plaintext)} bytes): {plaintext.hex()}")
                output.append(f"Plaintext (ASCII): {plaintext}")

                if len(plaintext) >= 1:
                    event_type = plaintext[0]
                    event_name = {
                        TouchEvent.CLICK: "Click",
                        TouchEvent.DOUBLE_CLICK: "Double Click",
                        TouchEvent.LONG_PRESS: "Long Press",
                        TouchEvent.SLIDE_UP: "Slide Up",
                        TouchEvent.SLIDE_DOWN: "Slide Down"
                    }.get(event_type, f"Unknown(0x{event_type:02X})")
                    output.append(f"\n--- Parsed Touch Event ---")
                    output.append(f"Event Type: 0x{event_type:02X} ({event_name})")

                    if len(plaintext) >= 2 and event_type in (TouchEvent.SLIDE_UP, TouchEvent.SLIDE_DOWN):
                        output.append(f"Slide Value: {plaintext[1]} (steps)")

                output.append("=" * 60)

                self.decrypt_output.delete(1.0, tk.END)
                self.decrypt_output.insert(tk.END, '\n'.join(output))
                self.status_var.set("Decryption successful!")

            except ValueError as e:
                self.log(f"❌ Decryption failed: {e}")
                self.log("   Possible causes:")
                self.log("   - Wrong AES key")
                self.log("   - Wrong IV")
                self.log("   - Data corrupted during transmission")
                messagebox.showerror("Decryption Error", str(e))

        except Exception as e:
            messagebox.showerror("Error", f"Unexpected error: {e}")

    def encrypt_event(self):
        """Build and encrypt a touch event frame."""
        try:
            # Get event type
            event_type = int(self.event_type_var.get())

            # Build TV data
            if event_type in (TouchEvent.SLIDE_UP, TouchEvent.SLIDE_DOWN):
                slide_val = int(self.slide_value.get())
                tv_data = bytes([event_type, slide_val])
            else:
                tv_data = bytes([event_type])

            seq = self.seq_var.get()
            use_encrypt = self.encrypt_mode_var.get()

            output = []
            output.append("=" * 60)
            output.append("ENCRYPTING TOUCH EVENT")
            output.append("=" * 60)
            output.append(f"Event Type: 0x{event_type:02X}")
            output.append(f"TV Data: {tv_data.hex()}")
            output.append(f"Seq: {seq}")
            output.append(f"Encrypt: {'Yes' if use_encrypt else 'No'}")

            if use_encrypt:
                # Get or generate IV
                import os as _os
                iv = _os.urandom(12)

                # Get AES key
                aes_key_hex = self.aes_key_entry.get().strip()
                if not aes_key_hex:
                    messagebox.showwarning("Warning", "Please enter AES key in Decrypt tab!")
                    return
                aes_key = bytes.fromhex(aes_key_hex)

                # Encrypt
                ciphertext, tag = self.crypto.aes_gcm_encrypt(tv_data, iv, aes_key)

                # Build frame
                frame = self.parser.build_encrypted_frame(seq, iv, tag, ciphertext)

                output.append(f"\n--- Encryption Details ---")
                output.append(f"IV: {iv.hex()}")
                output.append(f"Tag: {tag.hex()}")
                output.append(f"Ciphertext: {ciphertext.hex()}")
            else:
                # Plaintext frame
                frame = self.parser.build_plaintext_frame(seq, tv_data)

            output.append(f"\n--- Generated Frame ---")
            output.append(f"Length: {len(frame)} bytes")
            output.append(f"Hex:\n{frame.hex()}")

            # Display in chunks for readability
            hex_str = frame.hex()
            formatted = '\n'.join([hex_str[i:i+64] for i in range(0, len(hex_str), 64)])
            output.append(f"\nFormatted (copy this):\n{formatted}")

            output.append("=" * 60)

            self.encrypt_output.delete(1.0, tk.END)
            self.encrypt_output.insert(tk.END, '\n'.join(output))

            self.status_var.set(f"Frame generated: {len(frame)} bytes")

        except Exception as e:
            messagebox.showerror("Error", f"Encryption failed: {e}")

    def copy_to_clipboard(self):
        """Copy the generated frame to clipboard."""
        content = self.encrypt_output.get(1.0, tk.END).strip()
        if content:
            # Extract just the hex part
            lines = content.split('\n')
            hex_line = ""
            for line in lines:
                if line.startswith('Formatted') or ':' in line:
                    continue
                if all(c in '0123456789abcdefABCDEF \n' for c in line):
                    hex_line += line.replace(' ', '').replace('\n', '')

            if hex_line:
                self.root.clipboard_clear()
                self.root.clipboard_append(hex_line)
                self.status_var.set("Copied to clipboard!")
            else:
                messagebox.showinfo("Info", "No hex data to copy")
        else:
            messagebox.showinfo("Info", "No frame generated yet")

    def generate_keys(self):
        """Generate a new key pair for testing."""
        priv, pub = self.crypto.generate_key_pair()

        output = []
        output.append("=" * 60)
        output.append("NEW KEY PAIR GENERATED")
        output.append("=" * 60)
        output.append(f"Private Key ({len(priv)} bytes):")
        output.append(priv.hex())
        output.append(f"\nPublic Key ({len(pub)} bytes, uncompressed):")
        output.append(pub.hex())

        self.key_output.delete(1.0, tk.END)
        self.key_output.insert(tk.END, '\n'.join(output))

        self.log("New key pair generated")


# =============================================================================
# Application Entry Point
# =============================================================================

def main():
    """Main entry point."""
    root = tk.Tk()

    # Set icon (if available)
    try:
        root.iconbitmap(default='')
    except:
        pass

    app = TouchCryptoTestApp(root)

    # Center window on screen
    root.update_idletasks()
    width = root.winfo_width()
    height = root.winfo_height()
    x = (root.winfo_screenwidth() // 2) - (width // 2)
    y = (root.winfo_screenheight() // 2) - (height // 2)
    root.geometry(f'{width}x{height}+{x}+{y}')

    root.mainloop()


if __name__ == '__main__':
    main()
