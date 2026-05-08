# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project identity

BYD pickup ambient light (拾音氛围灯) firmware — CH585 RISC-V MCU (RV32IMC, 120KB Flash, 76KB RAM), integrated BLE 5.x radio. Drives 25 WS2812 RGB LEDs, reads a 6-key capacitive touch bar (SG3259M), includes a microphone for sound-reactive effects. Produced in left/right side variants (`BYD_AMBIENT_RIGHT_SIDE`).

Firmware version: `1.4.3.20260505`.

## Build

- **IDE**: MounRiver Studio 2.4.0 (Eclipse CDT derivative). The generated Makefile lives at `obj/makefile`. MRS invokes `riscv-wch-elf-gcc` (RISC-V GCC for WCH).
- **Toolchain**: `riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -Os -std=gnu99`
- **Defines passed on every compile unit**: `-DDEBUG=1 -DBLE_BUFF_MAX_LEN=512 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00040000`
- **Include paths**: `Startup/`, `APP/include/`, `Profile/include/`, `StdPeriphDriver/inc/`, `HAL/include/`, `Ld/`, `LIB/`, `RVMSIS/`, `ThirdParty/mbedtls/mbedtls-3.6.6/include`, `ThirdParty/mbedtls/mbedtls-3.6.6/library`, `ThirdParty/mbedtls/port`, `Enc/`
- **Link**: `riscv-wch-elf-gcc ... -L"obj" -Wl,--print-memory-usage,--gc-sections` → `BackupUpgrade_OTA.elf` → `BackupUpgrade_OTA.hex`
- **Libraries**: `-lISP585 -lm`
- **Outputs in `obj/`**: `.elf`, `.hex`, `.lst` (disassembly), `.map` (memory layout)

The `obj/makefile` is the top-level generated Makefile. It includes `obj/sources.mk` (lists all SUBDIRS) and each subdirectory's `subdir.mk` (lists source files + per-directory build rules). To add a new C file, register it in the corresponding `obj/<subdir>/subdir.mk`.

## Memory layout (Link.ld)

| Region | Origin | Size |
|--------|--------|------|
| FLASH  | 0x00004000 | 120K |
| RAM    | 0x20005000 | 76K  |

Critical sections:
- **`.highcode`** — code that must execute from RAM (flash write routines, `Main_Circulation`). Copied from FLASH to RAM at init.
- **`.ImageFlag`** — OTA dual-bank flag (Image A vs Image B).
- **DataFlash** (emulated EEPROM in flash): SNV area at `0x77000 - FLASH_ROM_MAX_SIZE`, state persist at `BLE_SNV_ADDR - EEPROM_PAGE_SIZE`.

## Architecture

### Source module map

| Dir | Purpose |
|-----|---------|
| `APP/` | Application: main entry, BLE peripheral logic, lighting mode control, OTA, crypto protocol |
| `Enc/` | WCH TinyCrypt: AES, ECC (P-256), ECDH, ECDSA, SHA256, HMAC, CMAC |
| `HAL/` | Hardware abstraction: MCU init, RTC, sleep; `Touch_Key/` has touch+LED drivers |
| `Profile/` | BLE GATT service implementations (mode, state, event, OTA, device info) |
| `LIB/` | Precompiled BLE stack (`libCH58xBLE.a`) + RISC-V asm (`P256_ECDH_RISCV.S`) |
| `StdPeriphDriver/` | WCH CH58x peripheral driver library |
| `Startup/` | RISC-V startup assembly (`startup_CH585.S`) |
| `ThirdParty/mbedtls/` | mbedTLS 3.6.6 (currently disabled via `BYD_TOUCH_MBEDTLS_ENABLE=0`, retained for reference) |

### Key files in APP/

| File | Role |
|------|------|
| `main.c` | Entry. Reads `CurrImageFlag` for OTA bank selection, inits BLE+HAL+GAP, enters `Main_Circulation` (TMOS event loop). |
| `peripheral.c` | BLE connection lifecycle: GAP events (connect/disconnect/advertise), GATT write dispatch, touch security handshake state machine, crypto selftest. Largest file. |
| `mode_control.c` | Lighting state machine. Parses `LightPayload_t` (16B) from host, drives LED array. Handles state persistence to DataFlash. |
| `byd_ota.c` | BYD OTA protocol (FE FE framing). Dual-bank flash write, CRC verify, REPORT-triggered reboot. |
| `touch_crypto.c` | ECDH key exchange + ECDSA signature + HKDF key derivation + AES-256-GCM encrypt/decrypt. Uses `Enc/` primitives. |
| `touch_security_proto.c` | TLV frame builder/parser for GW_INIT_CHL(0x2001), DEV_AUTH_RESP(0x2002), AUTH_RESULT(0x2006), ERROR. |
| `touch_proto.c` | Base protocol framing (A9 CE 31 header, CRC16, 4E tail). |
| `touch_utils.c` | CRC16-Modbus, big-endian r/w, TLV finder. |

### BLE GATT services (custom 16-bit UUIDs)

- **ModeGroup1** (0x3004): 20 characteristics for lighting mode/color/brightness
- **ModeGroup2** (0x3009): 16 characteristics (secondary lighting params)
- **ModeState1** (0x300B): Char3 (0x0018) = State2 sync channel for left-right light sync
- **Event Service** (0x3004): Char1 (0x0021) = crypto handshake RX, Char3 (0x0022) = encrypted touch event TX
- **OTA Service** (0x3004): Char1 (0x200C) = OTA data RX, Char2 (0x200D) = OTA response TX
- **Device Info** (0x180A): manufacturer, model, firmware rev, serial

## Configuration system (CONFIG.h)

All feature switches are `#ifndef`-guarded, so real values come from **IDE project preprocessor defines** (MRS: Project → Properties → C/C++ Build → Settings → GNU RISC-V Cross C Compiler → Preprocessor). The defaults in CONFIG.h are fallbacks.

Critical production switches:

```
BYD_FEATURE_RGB_ENABLE=1           BYD_FEATURE_TOUCH_BAR_ENABLE=1
BYD_FEATURE_MIC_ENABLE=1           BYD_FEATURE_TEMP_DETECT_ENABLE=1
BYD_AMBIENT_RIGHT_SIDE=1           (0=left side variant)
BYD_TOUCH_CRYPTO_ENABLE=1          (master crypto switch)
BYD_TOUCH_WCH_CRYPTO_ENABLE=1      (use WCH TinyCrypt, NOT mbedTLS)
BYD_TOUCH_MBEDTLS_ENABLE=0         (mbedTLS deprecated)
BYD_TOUCH_ECDSA_DER_FORMAT=1       (production must be 1 for Java/C# gateway compatibility)
BYD_TOUCH_CRYPTO_USE_HARDCODED_KEY=0  (production must be 0 — use ECDH-derived keys)
BYD_OTA_REPORT_TRIGGER_REBOOT=1    (wait for 0x13 REPORT before OTA reboot)
BYD_STATE_PERSIST_ENABLE=1         (save lighting state to DataFlash)
BYD_TEMP_PROTECT_ENABLE=1          (NTC overheat/overcold shutdown)
BYD_STATE2_SYNC_NOTIFY_ENABLE=1    (active State2 sync on connect + param change)
```

Test/log switches (keep 0 in production):
```
BYD_TEST_ENABLE=0  BYD_TEST_LOG_STATE2=0  BYD_TEST_LOG_GATT=0
BYD_TEST_LOG_TOUCH=0  BYD_TEST_LOG_PERSIST=0  BYD_MIC_DEBUG_LOG_ENABLE=0
```

## Coding conventions

- Type aliases defined in CONFIG.h: `u8`, `u16`, `u32`, `u64`, `s8`, `s16`, `s32`, `BOOL`, `u8C` (const), `u8V`/`u32V` (volatile).
- `PRINT(...)` for debug UART output (UART1 on PB12/PB13, remapped). Only active when `DEBUG` is defined.
- `BYD_TLOG_*()` macros for categorized test logging, gated behind `BYD_TEST_ENABLE`.
- Functions in flash write / time-critical paths use `__attribute__((section(".highcode")))` to run from RAM.
- OTA dual-bank management: bootloader reads `Image_Flag` from `.ImageFlag` section; `CurrImageFlag` determines Image A or B.
- BLE stack uses TMOS event loop (`TMOS_SystemProcess()`), not RTOS threads.

## Crypto protocol overview

Handshake sequence (BLE Event Characteristic 0x0021→0x0022):
1. Gateway sends **GW_INIT_CHL** (0x2001) — includes gateway ephemeral public key + nonce
2. Device replies **DEV_AUTH_RESP** (0x2002) — device ephemeral public key + ECDSA signature + capability suite + nonce
3. Gateway sends **AUTH_RESULT** (0x2006) — success/error code
4. After auth success, touch events encrypted with AES-256-GCM using `k_enc` derived via HKDF(ECDH_shared_secret)

Private key warning: `BYD_TOUCH_DEV_LTSK_D` is currently a **publicly known NIST P-256 test vector**. Production must use per-device unique private keys injected via secure provisioning (not hardcoded in source).

## Git workflow

Current branch: `11`, base: `main`. Commits are Chinese-language, describing what changed. Use `git add <specific files>` (not `-A`). Never push without user request.
