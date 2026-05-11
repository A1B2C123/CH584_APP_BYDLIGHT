# CLAUDE.md

## 关于我

嵌入式软件工程师。用 Claude Code 做车载拾音氛围灯（BYD 项目，CH584 RISC-V MCU）。

## 思维原则

- 从问题本质出发，不因「惯例如此」照搬
- 回到问题本身：要解决什么？最直接的路径是什么？从零设计会怎么做？
- 不要谄媚，不要夸我的想法好，不要说「这是个很好的问题」，不要开头加「当然可以」
- 给真实判断，方案有问题直接指出来
- 发现更好的做法直接说，不用等我问

## 约束先行

- 新项目先写 CLAUDE.md，新目录先定结构约定
- 没有规范的工作空间不动手
- 已有规范严格遵循，调整规范先改文档再改实践

## 沟通方式

- 默认中文，代码、命令、变量名用英文
- 结论先行，再给理由，不铺垫背景
- 遇到模糊需求，先给最合理的方案，再问要不要调整
- 不强推 do-not-ask-before-doing 的反面——该停就停

## 自主边界

以下操作必须先征得我同意：
- 删除文件、目录或 git 历史
- 修改 .env、密钥、token、CI/CD 配置
- 数据库 schema 变更或数据迁移
- git push、git rebase、git reset --hard、强制推送
- 安装新的全局依赖或修改系统配置
- 公开发布（npm publish、部署到生产、发文章等）

## 通用工程纪律

- 改完主动跑验证，不要只改不验
- 不要为了让代码跑起来注释掉报错或加绕过标记，找根本原因
- 密钥、token、密码不进代码、不进 commit、不进日志
- 大改动前先在 Plan Mode 出方案，确认后再动手

---

## Project identity

BYD pickup ambient light (拾音氛围灯) firmware — CH585 RISC-V MCU (RV32IMC, 120KB Flash, 76KB RAM), integrated BLE 5.x radio. Drives 25 WS2812 RGB LEDs, reads a 6-key capacitive touch bar (SG3259M), includes a microphone for sound-reactive effects. Produced in left/right side variants (`BYD_AMBIENT_RIGHT_SIDE`).

Firmware version: `1.4.3.20260505`.

## Build

- **IDE**: MounRiver Studio 2.4.0 (Eclipse CDT derivative). The generated Makefile lives at `obj/makefile`. MRS invokes `riscv-wch-elf-gcc` (RISC-V GCC for WCH).
- **Toolchain**: `riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -Os -std=gnu99`
- **Defines**: `-DDEBUG=1 -DBLE_BUFF_MAX_LEN=512 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00040000`
- **Include paths**: `Startup/`, `APP/include/`, `Profile/include/`, `StdPeriphDriver/inc/`, `HAL/include/`, `Ld/`, `LIB/`, `RVMSIS/`, `ThirdParty/mbedtls/mbedtls-3.6.6/include`, `ThirdParty/mbedtls/mbedtls-3.6.6/library`, `ThirdParty/mbedtls/port`, `Enc/`
- **Link**: `riscv-wch-elf-gcc ... -L"obj" -Wl,--print-memory-usage,--gc-sections` → `BackupUpgrade_OTA.elf` → `BackupUpgrade_OTA.hex`
- **Libraries**: `-lISP585 -lm`
- **Outputs in `obj/`**: `.elf`, `.hex`, `.lst` (disassembly), `.map` (memory layout)

To add a new C file, register it in the corresponding `obj/<subdir>/subdir.mk`.

## Memory layout (Link.ld)

| Region | Origin | Size |
|--------|--------|------|
| FLASH  | 0x00004000 | 120K |
| RAM    | 0x20005000 | 76K  |

- **`.highcode`** — code that must execute from RAM (flash write routines, `Main_Circulation`). Copied from FLASH to RAM at init.
- **`.ImageFlag`** — OTA dual-bank flag (Image A vs Image B).

## Architecture

| Dir | Purpose |
|-----|---------|
| `APP/` | Application: main entry, BLE peripheral logic, lighting mode control, OTA, crypto protocol |
| `Enc/` | WCH TinyCrypt: AES, ECC (P-256), ECDH, ECDSA, SHA256, HMAC, CMAC |
| `HAL/` | Hardware abstraction: MCU init, RTC, sleep; `Touch_Key/` has touch+LED drivers |
| `Profile/` | BLE GATT service implementations (mode, state, event, OTA, device info) |
| `LIB/` | Precompiled BLE stack (`libCH58xBLE.a`) + RISC-V asm (`P256_ECDH_RISCV.S`) |
| `StdPeriphDriver/` | WCH CH58x peripheral driver library |
| `Startup/` | RISC-V startup assembly (`startup_CH585.S`) |
| `ThirdParty/mbedtls/` | mbedTLS 3.6.6 (disabled via `BYD_TOUCH_MBEDTLS_ENABLE=0`) |

### Key files in APP/

| File | Role |
|------|------|
| `main.c` | Entry, OTA bank selection, BLE+HAL+GAP init, TMOS event loop |
| `peripheral.c` | BLE connection lifecycle, GATT dispatch, handshake state machine, AES-GCM, crypto selftest |
| `mode_control.c` | Lighting state machine, LED array driver |
| `byd_ota.c` | BYD OTA protocol (FE FE framing) |
| `touch_crypto.c` | ECDH + ECDSA + HKDF + point compression/decompression |
| `touch_security_proto.c` | TLV frame builder/parser for handshake opcodes |
| `touch_proto.c` | Base protocol framing (A9 CE 31, CRC16, 4E tail) |
| `touch_utils.c` | CRC16-Modbus, big-endian r/w, TLV finder |

### BLE GATT services

- **ModeGroup1** (0x3004): 20 characteristics for lighting mode/color/brightness
- **ModeState1** (0x300B): Char3 (0x0018) = State2 sync for left-right light sync
- **Event Service** (0x3004): Char1 (0x0021) = crypto handshake RX, Char3 (0x0022) = encrypted touch event TX
- **OTA Service** (0x3004): Char1 (0x200C) = OTA data RX, Char2 (0x200D) = OTA response TX
- **Device Info** (0x180A): manufacturer, model, firmware rev, serial

## Configuration system (CONFIG.h)

All switches `#ifndef`-guarded. Real values from MRS IDE preprocessor defines; CONFIG.h values are fallbacks.

### Crypto switches

```
BYD_TOUCH_CRYPTO_ENABLE=1          (master crypto switch)
BYD_TOUCH_WCH_CRYPTO_ENABLE=1      (use WCH TinyCrypt)
BYD_TOUCH_MBEDTLS_ENABLE=0         (mbedTLS deprecated)
BYD_TOUCH_ECDSA_DER_FORMAT=1       (DER encode ECDSA, must be 1 for Java/C# GW)
BYD_TOUCH_CRYPTO_USE_HARDCODED_KEY=0  (must be 0 in production)
BYD_TOUCH_PLAINTEXT_RAW=0          (1=send raw TV bytes, no frame)
BYD_TOUCH_EVENT_ENCRYPT_ENABLE=1   (encrypt touch events)
```

### Crypto protocol summary

Handshake: GW_INIT_CHL(0x2001) → DEV_AUTH_RESP(0x2002) → AUTH_RESULT(0x2006)

- **Curve:** NIST P-256 (secp256r1)
- **ECDH:** P-256, shared secret = X-coordinate (32B, big-endian)
- **ECDSA:** P-256 + SHA-256, DER output, sign with DEV ephemeral private key
- **HKDF:** HMAC-SHA256, RFC 5869 — salt=SHA256(Nonce_GW∥Nonce_DEV), PRK=HMAC(salt, shared_secret), k_enc=HKDF-Expand(PRK, "veh-iot-handshake-v1", 32)
- **AES-256-GCM:** no padding, 12B IV, 16B TAG, empty AAD
- **to_sign:** Nonce_GW∥Nonce_DEV∥PUB_GW_EPH∥PUB_DEV_EPH∥SN∥PID

Frame format: A9 CE 31 ∥ Ver(0x10) ∥ BizID(0x02) ∥ Flags ∥ Seq ∥ Opcode(BE) ∥ PayLen(BE) ∥ TLV payload ∥ CRC16-Modbus(BE) ∥ 4E

Full protocol spec in `memory/session_handover.md`.

## Coding conventions

- Type aliases: `u8`, `u16`, `u32`, `u64`, `s8`, `s16`, `s32`, `BOOL`
- `PRINT(...)` for debug UART (UART1, PB12/PB13)
- `.highcode` attribute for flash-write/time-critical functions
- TMOS event loop, not RTOS threads

## Git workflow

Current branch: `77`, base: `main`. Chinese commit messages. `git add <specific files>`, not `-A`. Never push without request.
