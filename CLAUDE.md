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

BYD pickup ambient light (拾音氛围灯) firmware — CH584F RISC-V MCU (兼容CH585烧录, RV32IMC, 120KB Flash, 76KB RAM), integrated BLE 5.x radio. Drives 25 WS2812B RGB 灯珠, reads a 6-key capacitive touch bar (SG3259M), includes a microphone for sound-reactive effects. Produced in left/right side variants (`BYD_AMBIENT_RIGHT_SIDE`).

Firmware version: `1.5.7.20260529`.

## Build

- **IDE**: MounRiver Studio 2.4.0 (Eclipse CDT derivative). The generated Makefile lives at `obj/makefile`. MRS invokes `riscv-wch-elf-gcc` (RISC-V GCC for WCH).
- **Toolchain**: `riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -Os -std=gnu99`
- **Defines**: `-DDEBUG=1 -DBLE_BUFF_MAX_LEN=512 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00040000`
- **Include paths**: `Startup/`, `APP/include/`, `Profile/include/`, `StdPeriphDriver/inc/`, `HAL/include/`, `Ld/`, `LIB/`, `RVMSIS/`, `Enc/`
- **Link**: `riscv-wch-elf-gcc ... -L"obj" -Wl,--print-memory-usage,--gc-sections` → `BackupUpgrade_OTA.elf` → `BackupUpgrade_OTA.hex`
- **Libraries**: `-lISP585 -lm`
- **Outputs in `obj/`**: `.elf`, `.hex`, `.lst` (disassembly), `.map` (memory layout)

To add a new C file, register it in the corresponding `obj/<subdir>/subdir.mk`.

### CLI build

```bash
cd obj && make clean && make -j$(nproc) all
```

Output: `obj/BackupUpgrade_OTA.elf` → `.hex` → `.bin` (post-build) → `.lst` → `.siz`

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

### PDF文档读取（`Hardware/pdf_cache/`）

硬件PDF文档（原理图、协议规范、datasheet）提取后的.md缓存存放位置。

**读取流程：**
1. 检查 `Hardware/pdf_cache/<pdf_name>.md` 是否存在
2. 存在 → 直接读取.md（快速，不耗token）
3. 不存在 → 用 `tools/pdf_to_images.py` 转PNG → reader agent视觉读取 → 保存到 `Hardware/pdf_cache/`

**缓存文件列表：**

| 缓存文件 | 原PDF | 内容 |
|---------|-------|------|
| `byd_ota_加水印_加水印.md` | `byd_ota_加水印_加水印.pdf` | BYD OTA下载服务规范 V2.1 |
| `ble_通用加密部分协议.md` | `ble+通用加密部分协议++.pdf` | BLE通用加密协议（ECDH/ECDSA/HKDF/AES-GCM，含Kotlin参考代码） |
| `BYD_RGB_MCU.md` | `BYD RGB MCU(1).pdf` | BYD RGB原理图（电源/LDO/CH584F/触摸/MIC/升压/灯珠） |
| `SG3259M_触摸芯片.md` | `SG3259M SOP16 十键触摸芯片（多按键模式）.pdf` | SG3259M触摸芯片datasheet（I2C/灵敏度/寄存器） |
| `5050幻彩灯珠.md` | `玖玖玖光电5050幻彩-四脚Y.pdf` | WS2812B 5050灯珠datasheet（时序GRB编码） |
| `拾音氛围灯_BLE_协议.md` | `拾音氛围灯+BLE+协议 (1).pdf` | 拾音氛围灯完整BLE协议（GATT服务/触摸事件/加密帧） |
| `氛围灯同步参数定义.md` | `氛围灯同步参数定义.rtf` | 氛围灯同步参数定义（16B Payload：颜色/模式/亮度/RGB） |

**转图片工具：**
```bash
python tools/pdf_to_images.py "<pdf_path>" [output_dir] [dpi]
```

### Agents（全局，`~/.claude/agents/`）

| Agent | 职责 | 读取的 Skill |
|-------|------|-------------|
| `reader` | 读一切资料（外部文档 + 项目源码），输出结构化信息 | mimo-v2.5 自带视觉，直接读 PDF/图片 |
| `software-engineer` | 读项目代码 + 出设计方案，不写实现代码 | 项目 `CLAUDE.md`（内存布局、编码约定、功能宏） |
| `reviewer` | 代码审查 + 验收（静态分析） | 项目 `.claude/skills/c-review/SKILL.md`（优先），全局 `~/.claude/skills/embedded-c-review/SKILL.md`（兜底） |
| `tester` | 编译 + 测试 + OTA 打包 | `.claude/skills/build-verify/SKILL.md` + `ota-package/SKILL.md` |
| `debugger` | 运行时风险分析（动态分析） | 项目 `CLAUDE.md` + `.map` + `.lst` |
| `helper` | 格式转换、协议帧解析、时序计算、脚本生成 | — |

**架构模式**：Agent 按需读取 Skill 文件获取规则，不在 prompt 中硬编码。Skill = 规则文档，Agent = 执行者。
**开发工作流**：见 `memory/workflow_embedded_dev.md`，8 阶段完整流程可按场景裁剪。

### Skills（项目级，`.claude/skills/`）

| Skill | 用途 | 被谁读取 |
|-------|------|----------|
| `c-review` | CH584 项目特化审查规则（crypto、.highcode、volatile） | `reviewer` agent |
| `build-verify` | 编译验证规则（工具链查找、构建、错误解析） | `tester` agent |
| `ota-package` | OTA 固件打包（BYD zip 格式） | `tester` agent + 主对话 |

### Skills（全局，`~/.claude/skills/`）

| Skill | 用途 | 说明 |
|-------|------|------|
| `embedded-c-review` | 通用嵌入式 C 审查框架 | 项目无 c-review 时的兜底，RTOS 相关节为可选 |
| `init-claude-md` | 为新项目生成 CLAUDE.md | 新项目初始化时使用 |
| `brainstorming` | 头脑风暴，将想法细化为设计 | 创意/设计阶段使用 |
| `planning-with-files-zh` | Manus 风格文件规划 | 复杂多步骤任务规划 |
| `goal` | 持久化长期目标 | 跨会话的长期目标跟踪 |
| `pdf-vision-reader` | PDF 视觉分析 | 备用，reader agent 已用 mimo-v2.5 自带视觉 |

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
| `Hardware/` | 参考文档：原理图、协议规范PDF、BLE连接图、芯片datasheet |
| `Hardware/pdf_cache/` | PDF提取后的.md缓存文件，避免重复读取PDF |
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
- **ModeState1** (0x300B): Char1 (0x0017) = Virtual Button (sleep_switch), Char3 (0x0018) = State2 sync for left-right light sync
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
BYD_AMBIENT_RIGHT_SIDE=1           (0=left/Model 0x780B73, 1=right/Model 0x167501)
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

## Current Status（截至 2026-05-29）

### 已完成

- **ECDSA签名预计算缓存**：启动时预计算 k*G + CRC16 完整性校验，缓存命中签名 ~130ms
- **BLE加密握手**：ECDH + ECDSA + HKDF + AES-256-GCM 全流程跑通，车机和PC脚本均可验证
- **AES-256-GCM加密**：`BYD_TOUCH_AES_GCM_ENABLE` 宏切换，自实现 GCM（基于 `aes256_encrypt_block`），加密事件 IV+TAG+CIPHER 三段 TLV
- **ECC .highcode 优化**：全部 ECC 热路径函数搬入 RAM（ecc.c 29个、ecc_dsa.c 4个、ecc_dh.c 3个、sha256.c 4个、hmac.c 3个），ECDH ~438ms，ECDSA(缓存) ~130ms
- **ECDSA 缓存 volatile 修复**：`g_cache_valid`/`g_cached_crc` 加 `volatile`，防止编译器跨调用链优化导致缓存失效
- **LED驱动编译错误修复**：`__nop__` → `__nop()`，删除重复文件 LED_new.c / LED_temp.c，subdir.mk 已清理
- **5050/4020 LED双封装支持**：`BYD_RGB_LED_TYPE` 宏切换（0=WS2812B, 1=SK6812），CONFIG.h 含时序参数
- **移除握手后 ecc_precompute_kG**：避免设备停止广播，启动时预计算足够
- **滑动触摸条优化（方案B v4）**：半步精度 + 5%步进 + 稳定性防抖 + 位移阈值
  - 5状态机：ST_IDLE → ST_DEBOUNCE → ST_PRESS → ST_RELEASE → ST_LOCK
  - 11级fine_pos (2-12)，偶数=单键，奇数=双键中点
  - **last_pos立即更新**：每tick更新，slide检测无需debounce前置条件，`slide_cooldown(50ms)` + `MIN_SLIDE_DISPLACEMENT(2)` 已足够过滤
  - **press_moved立即设置**：`pos != start_pos` 即标记，不等debounce，快速滑动也能阻止双击
  - **位移阈值**：`MIN_SLIDE_DISPLACEMENT=2`，累计位移<2个半步不触发，过滤原地抖动
  - **冷却防抖**：`SLIDE_DEBOUNCE_TICKS=5`（50ms），SLIDE后冷却期内不重复触发
  - **增量缩放**：SLIDE的V值从半步增量缩放到1-5范围（(abs_diff+1)/2, clamp [1,5]）
  - **cross-slide跨按压滑动**：ST_RELEASE中松手后300ms内按到远处(>=5半步)触发SLIDE，`prev_had_slide` 阻止连续滑动间的误触发
  - **双击阈值收紧**：`adiff <= 1u`（同键区域），防止不同位置误判双击
  - **SLIDE方向修正**：diff>0→slide_T=0x00(DOWN), diff<0→slide_T=0x01(UP)（fine_pos增大=物理下滑）
  - **timer溢出保护**：uint16_t上限clamp到65000，防止回绕误判
  - 幽灵双击修复：dclick_pending_release阻塞残余按压
- **滑动重复触发/步数放大修复**：增量锚点 `last_slide_pos` 替代累计位移 `last_slide_step`
  - 每次触发 SLIDE 后更新锚点，后续只计算与锚点的增量
  - 位置去抖从 2tick(20ms) 加强到 `PRESS_POS_DEBOUNCE=3tick`(30ms)
  - 修复抖动重复触发：位置边缘抖动距离 < 阈值被过滤
  - 修复步数放大：跳变只报告本次增量而非累计位移
- **快速短滑误触双击修复**：新增 `press_moved` 标志追踪按压期间位置变化
  - ST_PRESS 中 `last_pos != start_pos` 时置 `press_moved=1`
  - ST_RELEASE 双击条件增加 `!press_moved`，有位移的操作不判为双击
  - **SLIDE 触发时无条件设 `press_moved=1`**：彻底切断滑动→双击的误判路径
  - Python 模拟器 32 个测试用例全部通过（含新增 T13b 快速短滑场景）
- **State2 notify 延迟批量优化**：CHAR 写入后延迟 50ms 发送 State2 快照，连续写入合并为 1 次，避免 notify 拥塞
- **notify 热路径 .highcode 优化**：`MODESTATE1_Char3Notify`/`modegroup1_notify_by_which`/`notify_state2_sync_snapshot` 放入 RAM
- **OTA 打包**：左右侧灯 BIN 打包成 zip（A/B 分区 + Config.xml），已验证
- **全局 Agent 体系**：reviewer/tester/reader/helper/software-engineer/debugger 六个全局 agent，按需读取 skill 文件获取规则
- **CLAUDE.md 术语修正**：WS2812 → WS2812B，LED → RGB 灯珠
- **虚拟按键 (CHAR1) CCCD 轮询修复**：借鉴 CHAR3 的 `BYD_STATE2_CONNECT_SYNC_EVT` 轮询机制，为 CHAR1 增加 CCCD 检查 + 主动推送当前状态。新增 `MODESTATE1_GetChar1NotifyCfg` 函数，CHAR1 notify 失败加日志。手机 APP 验证 notify 回复正常
- **SLIDE V 值缩放**：半步增量映射到 1-5 范围（(abs_diff+1)/2, clamp [1,5]），亮度倍率从 5%/半步调整为 10%/格
- **硬件文档提取**：6个PDF/RTF文档提取到 `Hardware/pdf_cache/`（BLE加密协议/BYD RGB原理图/SG3259M/5050灯珠/氛围灯协议/同步参数定义）
- **自定义名称 DataFlash 持久化**：扩展 `BydStateStore_t` 结构体，版本 0x01→0x02，新增 `custom_name[72]` 字段。v0x01 自动迁移（恢复灯光+名称置空+写回 v0x02）。新增 `ModeControl_SetCustomName`/`ModeControl_GetCustomName` 接口
- **CHAR3 同步后补发 CHAR1 notify**：车机全量同步（CHAR3 写入）后，补发 `MODESTATE1_Char1Notify` + 更新 GATT 属性，解决车机 UI 灯效开关按钮不更新
- **CHAR9 State2 同步发送**：灯效切换时 State2 从 50ms 延迟改为同步发送，消除车机 UI 选中框闪跳
- **CHAR11 冷却重置 + 渐变色调色同步修复**：CHAR11 写颜色时重置 State2 冷却（同 CHAR9），保证颜色变化不被前序冷却合并吞掉。**根因**：APP 只发 CHAR11 不发 CHAR9 切 mode，firmware 卡在单色模式。车机模拟器已补发 CHAR9（`set_custom_color/set_gradient_color`），手机 APP 需同样处理
- **车机模拟器同步互斥+转发去重**：`car_simulator.py`
- **车机模拟器**：`tools/test_tools/car_simulator/` 双灯并排控制工具（Python+pywebview, 加密/明文双模式, CLI测试模式）
- **CHAR9 deferred echo**：notify从GATT callback移出，通过TMOS 0-delay事件发送（`CHAR_ECHO_DEFERRED_EVT`），消除blePending
- **CHAR统一deferred echo**：所有ChangeCB的notify改为统一`schedule_char_echo`机制
- **State2 250ms冷却合并**：连续修改合并为一次State2发送
- **SaveState 250ms冷却合并**：DataFlash写入冷却，防CPU阻塞
- **CHAR3 memcmp回路切断**：`memcmp(syncPayload, oldPayload, 16)`判断状态变化，防双灯同步回路
- **`frame`/`g_charEchoDeferred`加volatile**：跨中断访问安全
- **车机模拟器APP修复**：同步互斥+转发去重
- **CHAR9/CHAR11 State2冷却合并修复**：CHAR9/CHAR11 ChangeCB不再重置冷却状态，让250ms冷却机制正常工作。快速操作时多个CHAR9/CHAR11写入被合并为一次State2发送，消除UI回弹
- **State2 冷却机制重写（时间戳）**：`g_state2CoolingActive` flag→`g_state2LastSendTick` 时间戳，修正 TMOS 625μs tick 单位（`MS1_TO_SYSTEM_TIME`），解决 flag 死锁和 tick/ms 单位不匹配问题
- **BLE 交互审查 4 项修复**：
  1. 事件位碰撞清理：删除 6 个废弃事件宏，`STATE_SAVE_DEFERRED_EVT(0x0008)` 独占
  2. CHAR9 值变化检查：save+state2 仅在 `newColorMode != old` 时触发，echo 仍每次发送
  3. `schedule_deferred_save()` 提取：9 处 5 行重复模式→1 个 .highcode 函数
  4. CHAR3 notify 改 deferred：`CHAR_ECHO_MAX_LEN` 20→32，echo handler 加 `MODESTATE1_CHAR3` 分支
- **所有 CHAR State2 值变化检查**：CHAR5/7/9/11/13/15 的 State2 + Save 全部移入 `if(changed)` 守卫，echo 仍在外面。同值写入不发 State2，减少 BLE 流量
- **车机模拟器UI拾音方向修复**：`data-dir`从1,2,3,4改为0,1,2,3，与固件枚举值对齐
- **车机模拟器UI子标签切换**：`onStateSync`收到`color_mode`变化时自动切换单色/渐变色子标签页
- **主题模式多色静态渐变**：5个主题从静态2色渐变替换为设计图多色渐变（运动5色/浪漫5色/冥想4色/森林3色/奇幻4色），颜色值来自 `Hardware/预设颜色的效果图/`。`Effect_Wave()` 重写为纯整数多段线性插值
- **车机模拟器 UI 回弹修复**：快速切换主题后点自定义会闪回主题。根因：BLE 写入队列竞态 + `onStateSync` 无条件覆盖 UI。方案：`_guardColorMode` 守卫机制，用户切换 tab/theme 后阻断不匹配的 State2 color_mode 更新，3秒超时自动清除
- **SLIDE方向反转修复**：cross-slide 和 regular SLIDE 的方向赋值反了（fine_pos 增大=物理下滑，应为 T=0x07，实际报 T=0x06）。修复：diff>0→slide_T=0x00(DOWN)，diff<0→slide_T=0x01(UP)
- **cross-slide 快速滑动阻断**：`prev_had_slide` 重置从 ST_DEBOUNCE 移到 ST_IDLE，快速滑动中间短暂松手不再误触发 cross-slide。新增 `last_slide_direction` 追踪上次 SLIDE 实际方向
- **GitNexus 替代 graphify**：graphify 不解析 `#define`/`enum`/`typedef`，嵌入式项目核心概念缺失。GitNexus 用 tree-sitter 完整解析 C 预处理器，12,479 nodes vs graphify 的 1,713
- **GitNexus 自动更新 hook**：PostToolUse hook 检测 Edit/Write 后索引是否过期，自动在独立进程中重建（5分钟防抖，不阻塞编辑）

### ECC 握手性能（.highcode 优化后）

| 操作 | 耗时 |
|------|------|
| ecc_precompute_kG（启动时，一次性） | ~360ms |
| ECDH shared secret | ~438ms |
| ECDSA sign（缓存命中） | ~130ms |
| ECDSA sign（缓存未命中，软件路径） | ~10s |
| 握手总计（GW_INIT → AUTH_RESP） | ~700ms |

### 未提交的改动

- IDE/构建产物：`BackupUpgrade_OTA.wvproj`、`.mrs/`、`car_sim_debug.log`
- 规划文件：`task_plan.md`、`findings.md`、`progress.md`
- `APP/peripheral.c.tmp`：临时文件
- `Hardware/预设颜色的效果图/`：设计参考图

### 已知问题

- ~~**渐变色调色同步**：自定义渐变色（CHAR11）修改后右灯不更新。→ **已定位根因：APP只发CHAR11不发CHAR9设mode，firmware mode卡在单色导致。车机模拟器已修复 set_custom_color/set_gradient_color 补发CHAR9，手机APP需同样处理。**~~
- ~~**快速点击同步偶发漏同步**：快速连点时右灯可能漏掉一次颜色更新（与State2冷却合并有关）→ **已修复：CHAR9/CHAR11不再重置冷却状态，让250ms冷却机制正常工作**~~
- ~~**State2 同步失效**：冷却期间 CHAR 写入不调度 STATE2 事件，coalesced 数据丢失。→ **已修复：时间戳替代 flag + CHAR9 值变化检查**~~
- ~~**CHAR9 回弹**：同值重复写入无条件发 State2，车机 UI 回刷。→ **已修复：State2 仅在值变化时发送**~~
- ~~**快速点击断连**（reason 0x28）：20+ echo notify/s 淹没 BLE 栈。→ **已修复：State2 只在值变化时发送，大幅减少 BLE 流量**~~
- ~~**车机模拟器 UI 回弹**：快速切换主题后点自定义闪回主题。→ **已修复：`_guardColorMode` 守卫机制阻断不匹配的 State2 更新**~~
- **断连后设备不广播**：握手成功 → 断连 → 长时间 "Device not found"，原因待查

### 待办

- **滑动触摸条硬件验证**：方案B v4（last_pos立即更新 + prev_had_slide + SLIDE方向修正 + cross-slide阻断），需编译烧录验证
- **断连压力测试**：快速点击 20+ 次确认不再断连
- **主题渐变效果硬件验证**：编译烧录确认 5 主题多色渐变显示正确

<!-- gitnexus:start -->
# GitNexus — Code Intelligence

This project is indexed by GitNexus as **CH584_APP_BYDLIGHT** (12500 symbols, 15837 relationships, 300 execution flows). Use the GitNexus MCP tools to understand code, assess impact, and navigate safely.

> If any GitNexus tool warns the index is stale, run `npx gitnexus analyze` in terminal first.

## Always Do

- **MUST run impact analysis before editing any symbol.** Before modifying a function, class, or method, run `gitnexus_impact({target: "symbolName", direction: "upstream"})` and report the blast radius (direct callers, affected processes, risk level) to the user.
- **MUST run `gitnexus_detect_changes()` before committing** to verify your changes only affect expected symbols and execution flows.
- **MUST warn the user** if impact analysis returns HIGH or CRITICAL risk before proceeding with edits.
- When exploring unfamiliar code, use `gitnexus_query({query: "concept"})` to find execution flows instead of grepping. It returns process-grouped results ranked by relevance.
- When you need full context on a specific symbol — callers, callees, which execution flows it participates in — use `gitnexus_context({name: "symbolName"})`.

## Never Do

- NEVER edit a function, class, or method without first running `gitnexus_impact` on it.
- NEVER ignore HIGH or CRITICAL risk warnings from impact analysis.
- NEVER rename symbols with find-and-replace — use `gitnexus_rename` which understands the call graph.
- NEVER commit changes without running `gitnexus_detect_changes()` to check affected scope.

## Resources

| Resource | Use for |
|----------|---------|
| `gitnexus://repo/CH584_APP_BYDLIGHT/context` | Codebase overview, check index freshness |
| `gitnexus://repo/CH584_APP_BYDLIGHT/clusters` | All functional areas |
| `gitnexus://repo/CH584_APP_BYDLIGHT/processes` | All execution flows |
| `gitnexus://repo/CH584_APP_BYDLIGHT/process/{name}` | Step-by-step execution trace |

## CLI

| Task | Read this skill file |
|------|---------------------|
| Understand architecture / "How does X work?" | `.claude/skills/gitnexus/gitnexus-exploring/SKILL.md` |
| Blast radius / "What breaks if I change X?" | `.claude/skills/gitnexus/gitnexus-impact-analysis/SKILL.md` |
| Trace bugs / "Why is X failing?" | `.claude/skills/gitnexus/gitnexus-debugging/SKILL.md` |
| Rename / extract / split / refactor | `.claude/skills/gitnexus/gitnexus-refactoring/SKILL.md` |
| Tools, resources, schema reference | `.claude/skills/gitnexus/gitnexus-guide/SKILL.md` |
| Index, status, clean, wiki CLI commands | `.claude/skills/gitnexus/gitnexus-cli/SKILL.md` |

<!-- gitnexus:end -->
