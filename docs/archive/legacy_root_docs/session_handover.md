---
name: session handover - crypto protocol
description: Complete handover from 2026-05-08/09 debugging session covering BLE crypto protocol, code changes, bugs found, and current state
type: project
---

# Session Handover — BYD Ambient Light Crypto Protocol Debugging

**Date:** 2026-05-21
**Branch:** `123`
**Firmware:** `1.4.7.20260520`

## 1. Project Identity

BYD pickup ambient light (拾音氛围灯) firmware — CH584 RISC-V MCU, 25 WS2812B RGB 灯珠, 6-key capacitive touch bar (SG3259M), BLE 5.x.

Key files: `APP/touch_crypto.c`, `APP/touch_security_proto.c`, `APP/peripheral.c`, `APP/touch_proto.c`, `APP/touch_utils.c`
Crypto library: Intel TinyCrypt at `Enc/` (ecc.c, ecc_dh.c, ecc_dsa.c, sha256.c, hmac.c, aes_encrypt.c)
mbedTLS at `ThirdParty/mbedtls/` — disabled (`BYD_TOUCH_MBEDTLS_ENABLE=0`)

Config macro hierarchy:
- `BYD_TOUCH_CRYPTO_ENABLE=1` — master crypto switch
- `BYD_TOUCH_WCH_CRYPTO_ENABLE=1` — use WCH TinyCrypt (NOT mbedTLS)
- `BYD_TOUCH_ECDSA_DER_FORMAT=1` — DER-encode ECDSA signatures
- `BYD_TOUCH_CRYPTO_USE_HARDCODED_KEY=0` — production, ECDH-derived keys

## 2. Protocol Specification (from PDF documents)

PDFs are at `Hardware/拾音氛围灯+BLE+协议 (1).pdf` (23 pages, ambient light BLE protocol) and `Hardware/ble+通用加密部分协议++.pdf` (22 pages, generic encryption protocol). PDFs use Type3 custom fonts — extract with `pdfjs-dist/legacy/build/pdf.min.mjs`.

### 2a. Frame Format (A9 CE 31)

```
Offset 0-2:   HDR = A9 CE 31
Offset 3:     Ver = 0x10 (v1.0)
Offset 4:     BizID = 0x02 (auth)
Offset 5:     Flags: bit7=ACK_Req, bit6=ENC, bit5=ERR
Offset 6:     SeqID (0-255 wrap)
Offset 7-8:   Opcode (BIG-ENDIAN)
Offset 9-10:  Payload Length (BIG-ENDIAN, includes 2B CRC)
Offset 11+:   TLV Payload
Tail-2:       CRC16-Modbus (BIG-ENDIAN)
Tail:         0x4E
```

ALL multi-byte fields are BIG-ENDIAN. CRC16-Modbus polynomial 0xA001, initial 0xFFFF.

### 2b. Opcodes

| Opcode | Name | Direction |
|--------|------|-----------|
| 0x2000 | QUERY_CAP / DEV_CAP_RESP | GW↔Dev |
| 0x2001 | GW_INIT_CHL | GW→Dev |
| 0x2002 | DEV_AUTH_RESP | Dev→GW |
| 0x2006 | AUTH_RESULT | GW→Dev |
| 0x2010 | DEV_OP_PUSH (encrypted events) | Dev→GW |
| 0x20FF | ERROR | Either |

### 2c. GW_INIT_CHL (0x2001) TLVs

| T | Name | Length | Notes |
|---|------|--------|-------|
| 0x01 | Nonce_GW | 16B | Random |
| 0x0D | PUB_GW_EPH | 33B or 65B | Gateway ephemeral pubkey, compressed (02/03+X) or uncompressed (04+X+Y) |
| 0x0E | Vehicle ID | variable | Optional, e.g. "dynasty-xxx" |
| 0x0F | Suites | 1B | Optional, 0x01=AES-256-GCM |

### 2d. DEV_AUTH_RESP (0x2002) TLVs

| T | Name | Length | Notes |
|---|------|--------|-------|
| 0x02 | Nonce_DEV | 16B | Random |
| 0x03 | SN | variable | ASCII, e.g. "CH584-DEV-0001" |
| 0x04 | PID | 3B | Product ID |
| 0x05 | PUB_DEV | 33B compressed | **DEPRECATED, no longer sent** |
| 0x06 | PUB_DEV_EPH | **65B uncompressed** | Device ephemeral pubkey (agreed to use 04+X+Y) |
| 0x07 | SIG_DEV | ≤80B DER | ECDSA signature |

### 2e. AUTH_RESULT (0x2006) TLV

| T | Name | Length | Value |
|---|------|--------|-------|
| 0x10 | Result | 1B | 0x01=success, 0x00=fail |

### 2f. DEV_OP_PUSH (0x2010, encrypted) TLVs

| T | Name | Length | Notes |
|---|------|--------|-------|
| 0x23 | ENC_IV | 12B | AES-GCM IV |
| 0x24 | ENC_TAG | 16B | AES-GCM authentication tag |
| 0x25 | CIPHER | variable | Encrypted touch event payload |

AAD is NOT used (empty).

### 2g. Touch Event Types (plaintext TV inside encryption)

| Type | T | V | Meaning |
|------|---|----|---------|
| Click | 0x03 | — | Single click |
| Double-click | 0x04 | — | Double click (≤400ms) |
| Long-press | 0x05 | — | Long press (≥1s) |
| Slide-up | 0x06 | 1B delta | Slide up, delta=1~6 |
| Slide-down | 0x07 | 1B delta | Slide down, delta=1~6 |

### 2h. Error Codes (T=0x02 CRYPTO_ERROR)

| V | Name |
|---|------|
| 0x01 | SIGNATURE_VERIFY_FAIL |
| 0x02 | SUITE_NOT_SUPPORTED |
| 0x03 | PUBKEY_FORMAT_ERROR |
| 0x04 | DEVICE_NOT_REGISTERED |
| 0x05 | HANDSHAKE_INCOMPLETE |
| 0xFF | UNKNOWN_ERROR |

### 2i. Crypto Parameters

- **Curve:** NIST P-256 (secp256r1)
- **ECDH:** P-256, shared secret = X-coordinate of result point (32B)
- **ECDSA:** P-256 + SHA-256, DER encoded, SIGN with DEV EPHEMERAL PRIVATE KEY (not LTSK — there is a discrepancy between the two spec PDFs; car uses ephemeral key, confirmed by Kotlin code)
- **HKDF:** HMAC-SHA256 per RFC 5869
  - `salt = SHA256(Nonce_GW || Nonce_DEV)` (32B)
  - `PRK = HMAC-SHA256(key=salt, data=shared_secret)` (32B)
  - `k_enc = HKDF-Expand(PRK, info="veh-iot-handshake-v1", L=32)` (32B)
- **AES-256-GCM:** no padding, 12B IV, 16B TAG, empty AAD

### 2j. Signature Message

```
to_sign = Nonce_GW(16B) || Nonce_DEV(16B) || PUB_GW_EPH(raw_bytes) || PUB_DEV_EPH(raw_bytes) || SN(ASCII) || PID(3B)
SIG_DEV = ECDSA_sign(dev_eph_priv, SHA256(to_sign)) → DER output
```

## 3. Car-side Kotlin Code (for reference)

```kotlin
// Decompression — car also handles compressed keys with recoverYFromX
bytes.size == 33 && (bytes[0].toInt() == 0x02 || bytes[0].toInt() == 0x03) -> {
    val x = BigInteger(1, bytes.copyOfRange(1, 33))
    val y = recoverYFromX(x, bytes[0].toInt() and 1, params)
    val spec = ECPublicKeySpec(ECPoint(x, y), params)
    kf.generatePublic(spec) as ECPublicKey
}

// ECDH
val devPub = publicKeyFromBytes(devEphemeralPubBytes)
val shared = ecdhSharedSecret(gwEphemeralPriv, devPub)

// HKDF
val salt = sha256(nonceGw + nonceDev)
val prk = hkdfExtract(salt, shared)       // HmacSHA256(salt, ikm)
val okm = hkdfExpand(prk, info, 32)       // HmacSHA256(prk, info || 0x01)

// AES
SecretKeySpec(okm, "AES")  // AES-256-GCM, no AAD
```

## 4. Current Code State — AGREED CHANGES

**Decision: Both sides use UNCOMPRESSED (65B) public keys to avoid sqrt bug.**

### Files modified and changes:

**`APP/touch_crypto.c`:**
- `pub_dev_eph_out` parameter: `[33]` → `[65]` (in both real and stub functions)
- PUB_DEV_EPH output: was `touch_compress_pubkey` (33B compressed) → now `0x04 + raw 64B` (65B uncompressed)
- to_sign: copies 65B instead of 33B
- Print loops updated to 65

**`APP/include/touch_crypto.h`:**
- `pub_dev_eph_out[33]` → `[65]`
- Comments updated: "33B compressed" → "65B uncompressed"

**`APP/include/touch_security_proto.h`:**
- `pub_dev_eph[33]` → `[65]` in function declaration (line 114)

**`APP/touch_security_proto.c`:**
- `pub_dev_eph` parameter: `[33]` → `[65]` (real + stub)
- TLV length: `touch_write_be16(33u)` → `65u`, `memcpy(33u)` → `65u`
- Added debug print after memcpy

**`APP/peripheral.c`:**
- `g_touchPubDevEph`: `[33]` → `[65]` ← **ROOT CAUSE of 0x83 corruption bug**
- Added debug print in `touch_crypto_generate_auth_material_local` before call

### Files NOT changed (still 33B, correct):
- `touch_compress_pubkey(compressed[33])` — still used for PUB_DEV (LTSK), which is deprecated but still compressed
- `pub_dev_out[33]` — PUB_DEV output (compressed)
- `g_touchPubDevId[33]` — PUB_DEV buffer
- `r[33], s[33]` — DER encoding temp buffers

### Decompression code is at ORIGINAL buggy version (git revert):
The `touch_decompress_pubkey` has NOT been modified from the original broken code. It has:
- `ki[NUM_ECC_WORDS]` = 8 bytes (too small!)
- `uECC_vli_bytesToNative(_y, ki, NUM_ECC_BYTES)` reads 32B from 8B array (stack overflow!)
- `uECC_vli_modMult(_y, y2, _y, ...)` does MULTIPLICATION not exponentiation (wrong!)
- This ONLY works because both sides now use uncompressed 65B keys (first branch in function: `memcpy` path)

## 5. Bugs Found (from earlier session, may need re-applying after git revert)

These bugs were found in the previous session's code audit but user reverted to old git:

### Bug 1: DER sign-bit detection (FIXED, NOW LOST)
- File: `touch_crypto.c`, `touch_ecdsa_raw_to_der()`
- `raw_sig[31] & 0x80` → should be `raw_sig[0] & 0x80` (R MSB check)
- `raw_sig[63] & 0x80` → should be `raw_sig[32] & 0x80` (S MSB check)
- Impact: 50% probability of malformed DER signatures

### Bug 2: GCM length block encoding (FIXED, NOW LOST)
- File: `peripheral.c`, `touch_event_encrypt_gcm` and `touch_event_decrypt_gcm`
- Length block bytes at wrong positions (blocks[8-12] instead of blocks[13-15])
- Non-compliant with NIST SP 800-38D
- Impact: Car (standard Java AES-GCM) cannot decrypt device messages

### Bug 3: HKDF-Expand multi-block (NOTED, NOT FIXED)
- File: `touch_crypto.c`, `touch_hkdf_expand()`
- For counter > 1: missing `info` in HMAC (RFC 5869 requirement)
- Impact: Only affects key derivation > 32B; current k_enc=32B so not triggered

## 6. Decompression (Point Recovery) — THE DEEP PROBLEM

The `touch_decompress_pubkey` function implements P-256 point decompression for `y² = x³ + ax + b`:

**Working path (65B uncompressed):**
```c
if(pub_len == 65u && pub_in[0] == 0x04u)
    memcpy(uncompressed, &pub_in[1], 64);  // trivial
```

**Broken path (33B compressed):**
```c
if(pub_len == 33u && (pub_in[0] == 0x02u || pub_in[0] == 0x03u))
{
    // Compute y2 = x³ + ax + b
    // Then sqrt: should be y2^((p+1)/4) mod p
    // But code has 2 bugs:
    //   1. ki[8] too small, reads 24B stack garbage
    //   2. modMult instead of modular exponentiation
    // Result: wrong Y coordinate → ECDH mismatch
}
```

Multiple attempts to fix with proper exponentiation failed (both MSB-first and LSB-first square-and-multiply). The LSB-first version had correct algorithm (verified: 34 exp bits, ~2.2s runtime) but validation still failed. Root cause unknown — possibly stack overflow or memory corruption in `.highcode` section.

**Current workaround: Both sides use 65B uncompressed keys, skipping the broken path.**

(p+1)/4 for secp256r1 (for reference):
```
3FFFFFFF C0000000 40000000 00000000 00000000 40000000 00000000 00000000
```

## 7. BLE Connection Issues

- Connection parameter update request is COMMENTED OUT in `peripheral.c` (lines 1735-1744)
- Default supervision timeout = 5000ms (5 seconds)
- Crypto handshake takes ~7 seconds (ECDH ~1.7s + ECDSA ~5s)
- Without parameter update, frequent SUPERVISION TIMEOUT (0x08) disconnects
- Need to uncomment the `GAPRole_PeripheralConnParamUpdateReq` call to request longer timeout

## 8. TinyCrypt Library (Enc/) — Byte Order Confirmed

`uECC_vli_nativeToBytes`: outputs BIG-ENDIAN (bytes[0] = MSB)
`uECC_vli_bytesToNative`: expects BIG-ENDIAN input

Formula for both: `b = num_bytes - 1 - i` where bytes[i] ↔ native[b/4]. Confirmed by source code analysis.

All keys and shared secrets are BIG-ENDIAN throughout the TinyCrypt pipeline.

## 9. Debug/Test Methodology

### Test frames for phone BLE app (nRF Connect):

**GW_INIT_CHL (write to UUID 0x0021), seq=1:**
```
A9CE3110028001200100390100101FC28F69B100C5CEB17540656A2BB2F70D0021033BCB451331E3D9A98D504F67E969B9356D4621453CBBC27E89535BACA873860380FD4E
```
(Note: this uses OLD 33B compressed format; for new 65B format, adjust T=0x0D value to 65B with 0x04 prefix)

**AUTH_RESULT (write to UUID 0x0021), match seq from DEV_AUTH_RESP:**
```
A9CE31100200??2006000610000101B4C44E
```
Replace ?? with seq from DEV_AUTH_RESP notify.

### Key log markers for validation:
- `GW_INIT PARSE: pub[0]=0x04` — confirms decompression receiving correct 65B key
- `SHARED_SECRET (32B):` — must match car side
- `k_enc (32B):` — must match car side
- `AUTH_RESULT: READY=1` — handshake success
- `enc=1` in EVENT frame notify — encrypted event sending works

### Car-side log markers (tid=NNN):
- `deriveSessionKeyFromEphemeral shared=...` — compare with device SHARED_SECRET
- `Session key derived` k_enc — compare with device k_enc
- `received error frame, opcode=20FF` — handshake failure

## 10. File Index (key paths)

```
APP/
  touch_crypto.c          — ECDH, ECDSA, HKDF, DER, point compression/decompression
  touch_security_proto.c  — TLV frame builder/parser for handshake
  touch_proto.c           — Frame builder/parser (A9CE31)
  touch_utils.c           — CRC16-Modbus, BE read/write, TLV finder
  peripheral.c            — BLE GATT, handshake state machine, AES-GCM, event push
  include/
    touch_crypto.h        — Crypto function declarations, session struct
    touch_security_proto.h — TLV types, opcodes, error codes
Enc/
  ecc.c                   — TinyCrypt core ECC (curve definition, reduction, byte conversion)
  ecc_dh.c                — ECDH (uECC_make_key, uECC_shared_secret)
  ecc_dsa.c               — ECDSA (uECC_sign, uECC_verify)
  sha256.c, hmac.c        — SHA-256, HMAC
  aes_encrypt.c           — AES-256 block cipher
Hardware/
  拾音氛围灯+BLE+协议 (1).pdf    — Ambient light protocol (23 pages)
  ble+通用加密部分协议++.pdf      — Generic encryption protocol (22 pages)
```

## 11. Recent Changes (2026-05-21)

### State2 Notify 延迟批量优化
- CHAR 写入后延迟 50ms 发送 State2 快照，连续写入合并为 1 次
- 新增 `STATE2_DEFERRED_SYNC_EVT` 事件和 `g_state2DeferredPending` 标志（volatile）
- 避免 notify 拥塞（原来连续写 6 个 CHAR = 12 个 notify 包，现在 = 7 个）

### Notify 热路径 .highcode 优化
- `MODESTATE1_Char3Notify`、`modegroup1_notify_by_which`、`notify_state2_sync_snapshot` 放入 RAM
- 减少 flash 访问延迟

### OTA 打包
- 左右侧灯 BIN 打包成 zip（A/B 分区 + Config.xml）
- ModelID: LEFT=0x780B73, RIGHT=0x167501
- 新增 `ota-package` skill

### 全局 Agent 体系
- 5 个全局 agent：reviewer、tester、reader、helper、software-engineer
- Agent 按需读取 skill 文件获取规则（Skill = 规则文档，Agent = 执行者）
- c-review skill 被 reviewer agent 读取，build-verify skill 被 tester agent 读取

### 术语修正
- WS2812 → WS2812B
- LED → RGB 灯珠

## 12. Immediate Next Steps

1. **滑动触摸条硬件验证**：方案B v2 + 增量触发修复，需编译烧录验证实际手感
2. **SG3259M灵敏度调优**：如抖动问题仍严重，可通过0x41~0x46寄存器降低灵敏度
3. **State2 notify 优化验证**：确认 50ms 延迟对车机端无感知影响
