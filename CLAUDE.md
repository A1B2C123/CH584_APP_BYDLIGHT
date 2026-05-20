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

BYD pickup ambient light (拾音氛围灯) firmware — CH584F RISC-V MCU (兼容CH585烧录, RV32IMC, 120KB Flash, 76KB RAM), integrated BLE 5.x radio. Drives 25 WS2812 RGB LEDs, reads a 6-key capacitive touch bar (SG3259M), includes a microphone for sound-reactive effects. Produced in left/right side variants (`BYD_AMBIENT_RIGHT_SIDE`).

Firmware version: `1.4.5.20260513`.

## Build

- **IDE**: MounRiver Studio 2.4.0 (Eclipse CDT derivative). The generated Makefile lives at `obj/makefile`. MRS invokes `riscv-wch-elf-gcc` (RISC-V GCC for WCH).
- **Toolchain**: `riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -Os -std=gnu99`
- **Defines**: `-DDEBUG=1 -DBLE_BUFF_MAX_LEN=512 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00040000`
- **Include paths**: `Startup/`, `APP/include/`, `Profile/include/`, `StdPeriphDriver/inc/`, `HAL/include/`, `Ld/`, `LIB/`, `RVMSIS/`, `ThirdParty/mbedtls/mbedtls-3.6.6/include`, `ThirdParty/mbedtls/mbedtls-3.6.6/library`, `ThirdParty/mbedtls/port`, `Enc/`
- **Link**: `riscv-wch-elf-gcc ... -L"obj" -Wl,--print-memory-usage,--gc-sections` → `BackupUpgrade_OTA.elf` → `BackupUpgrade_OTA.hex`
- **Libraries**: `-lISP585 -lm`
- **Outputs in `obj/`**: `.elf`, `.hex`, `.lst` (disassembly), `.map` (memory layout)

To add a new C file, register it in the corresponding `obj/<subdir>/subdir.mk`.

### CLI build

```bash
cd obj && make clean && make -j$(nproc) all
```

Output: `obj/BackupUpgrade_OTA.elf` → `.hex` → `.lst` → `.siz`

### Test tools (`tools/`)

| Tool | Purpose |
|------|---------|
| `test_tools/ble_crypto_test.py` | PC端BLE加密握手测试（AES-128-ECB，扫描"氛围灯"） |
| `test_tools/ble_gcm_test.py` | PC端BLE加密握手测试（AES-256-GCM，auto-detect ECB） |
| `test_tools/touch_crypto_test_tool.html` | 浏览器端加密测试（handshake/decrypt/encrypt/protocol四个tab） |
| `test_tools/protocol_handover.html` | 交接文档（UUID、帧格式、TLV类型、算法参数） |
| `test_tools/led_timing_calculator.py` | LED bit-bang NOP时序计算器 |
| `test_tools/touch_fsm_simulator.py` | 触摸状态机模拟器 |
| `frame_generator/generate_correct_frames.py` | 正确协议帧生成器 |
| `frame_generator/generate_test_frames.py` | 测试协议帧生成器 |
| `utils/build_check.ps1` | PowerShell构建验证 |
| `utils/crypto_vector_test.ps1` | 加密向量测试 |

### Agents (`.claude/agents/`)

| Agent | 职责 | 调用示例 |
|-------|------|----------|
| `tester` | 跑用户指定的测试 | "跑一下协议测试"、"跑全部测试" |
| `debugger` | 调试分析（崩溃、日志、内存问题） | "分析这个core dump"、"BLE连接失败了" |
| `reviewer` | 代码审查、验收 | "审查这个PR"、"验收这个改动" |
| `helper` | 杂活（查资料、解释概念、格式转换） | "帮我查一下ECDH的原理"、"转换这个十六进制" |

**使用方式**:
```bash
# 调用agent
claude agent run tester "跑触摸状态机测试"
claude agent run debugger "分析这个崩溃日志"
claude agent run reviewer "审查protocol.c的改动"
claude agent run helper "解释一下AES-GCM的IV和TAG"
```

**agent特点**:
- **tester**: 后台运行，不阻塞主流程；只跑用户指定的测试
- **debugger**: 独立上下文，多步骤分析；查阅.map/.lst文件
- **reviewer**: 综合判断，生成审查报告；调用c-review和build-verify skills
- **helper**: 处理杂活，不做核心开发；查阅Hardware/目录文档

### HUD状态栏 (Claude HUD)

已安装Claude HUD插件，实时显示agent状态和上下文使用情况。

**配置文件**: `~/.claude/plugins/claude-hud/config.json`

**显示内容**:
- Context: 上下文窗口使用率（绿→黄→红）
- Usage: 订阅配额消耗
- Tools: 实时显示文件读写、搜索操作
- Agents: 显示运行中的agent及任务
- Todos: 任务进度跟踪
- Git: 分支状态、未提交更改

**配置命令**:
```bash
# 交互式配置（推荐）
/claude-hud:configure

# 手动编辑配置
~/.claude/plugins/claude-hud/config.json
```

**当前配置**:
```json
{
  "lineLayout": "expanded",
  "elementOrder": ["project", "context", "usage", "tools", "agents", "todos"],
  "display": {
    "showModel": true,
    "showContextBar": true,
    "showAgents": true,
    "showTools": true,
    "showTodos": true
  }
}
```

**状态栏示例**:
```
[Opus] │ CH584_APP_BYDLIGHT_V00_SRC git:(123*)
Context █████░░░░░ 45% │ Usage ██░░░░░░░░ 25%
◐ tester: Running touch_fsm_simulator.py (1m 30s)
◐ debugger: Analyzing crash log (2m 15s)
▸ Fix authentication bug (2/5)
```

**常用命令**:
| 命令 | 说明 |
|------|------|
| `/claude-hud:configure` | 交互式配置HUD |
| `/claude-hud:setup` | 重新初始化statusline |
| `/plugin install claude-hud` | 重新安装插件 |

## Memory layout (Link.ld)

| Region | Origin | Size |
|--------|--------|------|
| FLASH  | 0x00004000 | 120K |
| RAM    | 0x20005000 | 76K  |

- **`.highcode`** — code that must execute from RAM (flash write routines, `Main_Circulation`, all ECC/crypto hot-path functions). Copied from FLASH to RAM at init. Current size: ~13KB.
- **`.ImageFlag`** — OTA dual-bank flag (Image A vs Image B).

### RAM layout（典型）

| Section | Address | Size |
|---------|---------|------|
| `.highcode_init` (vectors) | 0x20005208 | ~0x200 |
| `.highcode` (runtime code) | 0x20005208 | 0x3464 (~13KB) |
| `.data` (initialized) | 0x2000866C | 0xA0C |
| `.sbss` + `.bss` (uninitialized) | 0x20009078 | 0x2EE8 |
| `.stack` (top) | 0x20018000 | — |

Total RAM used: ~28KB / 76KB (37%). Stack space: ~48KB.

## Architecture

| Dir | Purpose |
|-----|---------|
| `APP/` | Application: main entry, BLE peripheral logic, lighting mode control, OTA, crypto protocol |
| `Enc/` | WCH TinyCrypt: AES, ECC (P-256), ECDH, ECDSA, SHA256, HMAC, CMAC |
| `HAL/` | Hardware abstraction: MCU init, RTC, sleep; `Touch_Key/` has touch+LED drivers |
| `Profile/` | BLE GATT service implementations (mode, state, event, OTA, device info) |
| `LIB/` | Precompiled BLE stack (`libCH58xBLE.a` + `CH584BLE_ROMx.hex`) + RISC-V asm (`P256_ECDH_RISCV.S`) |
| `StdPeriphDriver/` | WCH CH58x peripheral driver library |
| `Startup/` | RISC-V startup assembly (`startup_CH585.S`) |
| `ThirdParty/mbedtls/` | mbedTLS 3.6.6 (disabled via `BYD_TOUCH_MBEDTLS_ENABLE=0`) |
| `Hardware/` | 参考文档：原理图、协议规范PDF、BLE连接图、芯片datasheet |
| `tools/` | PC端测试工具：BLE加密握手、协议帧生成、LED时序计算、状态机模拟 |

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
BYD_TOUCH_AES_GCM_ENABLE=1        (1=AES-256-GCM, 0=AES-128-ECB)
```

### Hardware feature switches

```
BYD_AMBIENT_RIGHT_SIDE=0           (0=left/Model 0x780B73, 1=right/Model 0x167501)
BYD_RGB_LED_TYPE=0                 (0=WS2812B/5050, 1=SK6812/4020)
BYD_STATE2_SYNC_NOTIFY_ENABLE=1    (connect时主动推送全状态同步)
BYD_STATE_PERSIST_ENABLE=1         (DataFlash持久化灯光状态)
BYD_TEMP_PROTECT_ENABLE=1          (NTC温度保护: hot>75°C, cold<-30°C)
BYD_OTA_REPORT_TRIGGER_REBOOT=1    (等0x13 REPORT再reboot，否则2s自动reboot)
BYD_TEST_ENABLE=0                  (master test switch, gates BYD_TLOG_* macros)
BYD_TEST_TOUCH_LOCAL_CONTROL=0     (1=触摸条直控灯光，测试用)
```

### Microphone parameters

gain=50, EMA alpha=25%, attack step=4, release step=1, debug log divider=20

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
- `volatile` for variables shared between main context and TMOS event callbacks (e.g. `g_cache_valid`)
- TMOS event loop, not RTOS threads

## Git workflow

HEAD detached at `c9871a7`（基于 main）。本地分支：77, 11, 111, 12, 33, 88, main。Chinese commit messages. `git add <specific files>`, not `-A`. Never push without request.

---

## Current Status（截至 2026-05-19）

### 已完成

- **ECDSA签名预计算缓存**：启动时预计算 k*G + CRC16 完整性校验，缓存命中签名 ~130ms
- **BLE加密握手**：ECDH + ECDSA + HKDF + AES-256-GCM 全流程跑通，车机和PC脚本均可验证
- **AES-256-GCM加密**：`BYD_TOUCH_AES_GCM_ENABLE` 宏切换，自实现 GCM（基于 `aes256_encrypt_block`），加密事件 IV+TAG+CIPHER 三段 TLV
- **ECC .highcode 优化**：全部 ECC 热路径函数搬入 RAM（ecc.c 29个、ecc_dsa.c 4个、ecc_dh.c 3个、sha256.c 4个、hmac.c 3个），ECDH ~438ms，ECDSA(缓存) ~130ms
- **ECDSA 缓存 volatile 修复**：`g_cache_valid`/`g_cached_crc` 加 `volatile`，防止编译器跨调用链优化导致缓存失效
- **LED驱动编译错误修复**：`__nop__` → `__nop()`，删除重复文件 LED_new.c / LED_temp.c，subdir.mk 已清理
- **5050/4020 LED双封装支持**：`BYD_RGB_LED_TYPE` 宏切换（0=WS2812B, 1=SK6812），CONFIG.h 含时序参数
- **移除握手后 ecc_precompute_kG**：避免设备停止广播，启动时预计算足够
- **滑动触摸条优化（方案B v2）**：半步精度 + 5%步进 + 稳定性防抖 + 位移阈值
  - 5状态机：ST_IDLE → ST_DEBOUNCE → ST_PRESS → ST_RELEASE → ST_LOCK
  - 11级fine_pos (2-12)，偶数=单键，奇数=双键中点
  - **稳定性检查**：`debounce_cnt < 2` 时不做滑动处理，防止手指移动中误触发多次SLIDE
  - **位移阈值**：`MIN_SLIDE_DISPLACEMENT=2`，累计位移<2个半步不触发，过滤原地抖动
  - **冷却防抖**：`SLIDE_DEBOUNCE_TICKS=5`（50ms），SLIDE后冷却期内不重复触发
  - **增量触发**：SLIDE的V值是与上次SLIDE的增量差，支持连续滑动
  - 幽灵双击修复：dclick_pending_release阻塞残余按压
  - Python模拟器31个测试用例全部通过
  - 已知限制：滑到某位置后又滑回原点不触发第二次SLIDE（累计位移=0被过滤）

### ECC 握手性能（.highcode 优化后）

| 操作 | 耗时 |
|------|------|
| ecc_precompute_kG（启动时，一次性） | ~360ms |
| ECDH shared secret | ~438ms |
| ECDSA sign（缓存命中） | ~130ms |
| ECDSA sign（缓存未命中，软件路径） | ~10s |
| 握手总计（GW_INIT → AUTH_RESP） | ~700ms |

### 未提交的改动

- `HAL/Touch_Key/protocol.c`：触摸状态机（方案B v2）：稳定性检查 + 位移阈值 + 增量触发 + 冷却50ms
- `HAL/Touch_Key/protocol.h`：SLIDE_DEBOUNCE_TICKS=5, MIN_SLIDE_DISPLACEMENT=2
- `APP/mode_control.c`：亮度步进从10%改为5%
- `HAL/Touch_Key/LED.c`：Send_A_bit 用 `#if (BYD_RGB_LED_TYPE == 0)` 包裹，5050路径保留原始硬编码NOP，4020路径用可配置时序
- `HAL/include/CONFIG.h`：新增 `BYD_RGB_LED_TYPE` 宏和 RGB_T1H/T1L/T0H/T0L/RRESET 时序定义
- `Enc/ecc.c`：全部 29 个 ECC 函数加 `.highcode`
- `Enc/ecc_dsa.c`：`bits2int` 加 `.highcode`；`g_cache_valid`/`g_cached_crc` 加 `volatile`
- `Enc/ecc_dh.c`：3 个函数加 `.highcode`
- `Enc/sha256.c`：`tc_sha256_init`/`tc_sha256_update`/`tc_sha256_final` 加 `.highcode`
- `Enc/hmac.c`：`tc_hmac_init`/`tc_hmac_update`/`tc_hmac_final` 加 `.highcode`
- `APP/peripheral.c`：移除握手后 `ecc_precompute_kG()` 调用；MTU 检查；CCCD 诊断打印

### 已知问题

- **ECDSA 缓存偶发失效**：加 `volatile` 后待验证，如仍复现需进一步排查（可能是 BLE DMA 或栈溢出）
- **断连后设备不广播**：握手成功 → 断连 → 长时间 "Device not found"，原因待查（可能与 BLE 协议栈状态有关）
- **滑动反向回原点不触发**：用户滑到某位置后又滑回原点，累计位移=0被过滤，不触发第二次SLIDE。实际使用中极少见

### 待办

- **滑动触摸条硬件验证**：方案B v2代码已就绪（稳定性检查+位移阈值），需编译烧录到硬件验证实际效果
- **SG3259M灵敏度调优**：如抖动问题仍严重，可通过0x41~0x46寄存器降低灵敏度（CT电容调整）
