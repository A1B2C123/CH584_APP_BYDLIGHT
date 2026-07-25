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

BYD pickup ambient light (拾音氛围灯) firmware — CH584F RISC-V MCU (兼容CH585烧录, RV32IMC, 120KB Flash, 76KB RAM), integrated BLE 5.x radio. Drives 24/25 WS2812B RGB 灯珠 (configurable via `BYD_RGB_LED_COUNT`), reads a 6-key capacitive touch bar (SG3259M), includes a microphone for sound-reactive effects. Produced in left/right side variants (`BYD_AMBIENT_RIGHT_SIDE`).

Firmware version: `1.7.9.20260724`.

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

Output: `obj/BackupUpgrade_OTA.elf` → A/B 双产物（post-build 自动执行）：
- `APP_A.bin.tmp` / `APP_A.hex` / `APP_A.bin`（A 分区）
- `APP_B.bin.tmp` / `APP_B.hex` / `APP_B.bin`（B 分区）

### Test tools (`tools/`)

| Tool | Purpose |
|------|---------|
| `test_tools/car_simulator/dist/BYD_Car_Simulator.exe` | **主工具** — BLE 连接 + OTA 升级 + OTA 打包（PyInstaller 独立 exe） |
| `test_tools/car_simulator/car_simulator.py` | 车机模拟器源码（pywebview GUI + bleak BLE） |
| `obj/ota_pack.py` | **OTA 打包** — 读取版本号/左右侧，校验 header，生成 BYD zip |
| `tools/patch_crc32.py` | 裸镜像 CRC32 + header 嵌入（`--link-base` 必填） |
| `tools/make_ota_image.py` | 裸镜像前补 16KB 零，生成 OTA 镜像 |
| `test_tools/ble_crypto_test.py` | PC端BLE加密握手测试（AES-128-ECB，扫描"氛围灯"） |
| `test_tools/ble_gcm_test.py` | PC端BLE加密握手测试（AES-256-GCM，auto-detect ECB） |
| `test_tools/touch_crypto_test_tool.html` | 浏览器端加密测试（handshake/decrypt/encrypt/protocol四个tab） |
| `test_tools/protocol_handover.html` | 交接文档（UUID、帧格式、TLV类型、算法参数） |
| `test_tools/led_timing_calculator.py` | LED bit-bang NOP时序计算器 |
| `test_tools/touch_fsm_simulator.py` | 触摸状态机模拟器 |
| `frame_generator/generate_correct_frames.py` | 正确协议帧生成器 |
| `frame_generator/generate_test_frames.py` | 测试协议帧生成器 |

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

- **`.highcode`** — code that must execute from RAM (flash write routines, `Main_Circulation`, all ECC/crypto hot-path functions). Copied from FLASH to RAM at init. Current size: ~15.4KB.
- **`.ImageFlag`** — OTA dual-bank flag (Image A vs Image B). 0x4004.
- **`.ota_crc`** — `OTA_CrcHeader_t` packed struct 占位。0x4008 (fw_size), 0x400C (CRC32), 0x4010 (magic=0x42594441), 0x4014 (link_base), 0x4018 (reserved)。打包时由 `patch_crc32.py --link-base` 填入实际值。

### RAM layout（典型）

| Section | Address | Size |
|---------|---------|------|
| `.highcode_init` (vectors) | 0x20005000 | 0x208 |
| `.highcode` (runtime code) | 0x20005208 | 0x3D70 (~15.4KB) |
| `.data` (initialized) | 0x20008F78 | ~0xA0C |
| `.sbss` + `.bss` (uninitialized) | 0x20009984 | ~0x4F64 |
| `.stack` (top) | 0x20018000 | — |

Total RAM used: ~39KB / 76KB (51%). Stack space: ~37KB.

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
| `main.c` | Entry, OTA bank selection, BLE+HAL+GAP init, TMOS event loop, .ota_crc section 占位 |
| `peripheral.c` | BLE connection lifecycle, GATT dispatch, handshake state machine, AES-GCM, crypto selftest |
| `mode_control.c` | Lighting state machine, LED array driver |
| `byd_ota.c` | BYD OTA protocol (FE FE framing), stream-skip, CRC32 校验调用 |
| `ota_crc.c` | CRC32 查表法 + Flash 回读校验（查表/逐位交叉验证） |
| `touch_crypto.c` | ECDH + ECDSA + HKDF + point compression/decompression |
| `touch_security_proto.c` | TLV frame builder/parser for handshake opcodes |
| `touch_proto.c` | Base protocol framing (A9 CE 31, CRC16, 4E tail) |
| `touch_utils.c` | CRC16-Modbus, big-endian r/w, TLV finder |

### BLE GATT services

- **ModeGroup1** (0x3004): 20 characteristics for lighting mode/color/brightness
- **ModeState1** (0x300B): Char1 (0x0017) = Virtual Button (sleep_switch), Char3 (0x0018) = State2 sync, Char5 (0x0019) = Race Mode, Char6 (0x001A) = Flicker Frequency
- **Event Service** (0x3004): Char1 (0x0021) = crypto handshake RX, Char3 (0x0022) = encrypted touch event TX
- **OTA Service** (0x3004): Char1 (0x200C) = OTA data RX, Char2 (0x200D) = OTA response TX
- **Device Info** (0x180A): manufacturer, model, firmware rev, serial（BLE MAC 地址，如 `DC:04:5A:31:59:DD`，由 `DevInfoService_InitSerialNumber()` 初始化）

## Configuration system (CONFIG.h)

All switches `#ifndef`-guarded. Real values from MRS IDE preprocessor defines; CONFIG.h values are fallbacks.

### Crypto switches

```
BYD_TOUCH_CRYPTO_ENABLE=1          (master crypto switch)
BYD_TOUCH_WCH_CRYPTO_ENABLE=1      (use WCH TinyCrypt)
BYD_TOUCH_ECDSA_DER_FORMAT=1       (DER encode ECDSA, must be 1 for Java/C# GW)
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
BYD_TEMP_PROTECT_ENABLE=1          (NTC温度保护 master switch)
BYD_TEMP_PROTECT_SHUTDOWN_ENABLE=1 (过热/过冷后进入Halt低功耗，RTC定时唤醒恢复)
BYD_TEMP_ADC_NOTIFY_ENABLE=0       (测试用：通过MG1 CHAR20/0x1016 notify上报ADC原始值)
BYD_OTA_REPORT_TRIGGER_REBOOT=1    (等0x13 REPORT再reboot，否则2s自动reboot)
BYD_TEST_ENABLE=0                  (master test switch, gates BYD_TLOG_* macros)
BYD_TEST_TOUCH_LOCAL_CONTROL=0     (1=触摸条直控灯光，测试用)
BYD_TOUCH_DEV_SN="CH584-DEV-0001" (生产序列号，参与加密握手签名，量产需替换为设备唯一标识)
```

### Microphone parameters

gain=50, EMA alpha=25%, attack step=4, release step=1, debug log divider=20

### Speed mode parameters (CONFIG.h)

```
SPEED_PULSE_R/G/B = 0x7C/0x18/0xD9     // 脉冲色（紫色 #7C18D9）
SPEED_PULSE_BG_R/G/B = 0x24/0x73/0xD7  // 底色（蓝色 #2473D7）
SPEED_PULSE_TRANS_LEN = 3               // 过渡区宽度（灯珠数）
SPEED_PULSE_SUBPIXEL_SHIFT = 7           // 亚像素精度（7=128级, 4=16级, 3=8级）
SPEED_PULSE_TICK_F0~F3 = 4/3/2/1       // 4 档速度（tick数），flicker_freq=0 为静态灯效
```

flicker_freq=0 时为静态灯效：中心1蓝灯 + 两侧各4颗渐变灯 + 其余紫色。

### Breathing parameters (CONFIG.h)

```
BYD_BREATH_STEP = 7                     // 呼吸步进量（越大越快）
BYD_BREATH_BRIGHTNESS_BOOST_PCT = 40    // 呼吸亮度增强%
```

### Temperature protection (CONFIG.h)

电路：`VCC(3V) → R_pullup(51K) → ADC(PA4) → NTC(10K@25°C, B3950) → GND`

```
NTC_HOT_ADC_THRESHOLD     = 125u     // ≤此值=过热(≥73°C)，直接ADC比较，零除法
NTC_HOT_ADC_RECOVER       = 200u     // ≥此值=过热恢复(滞回)
NTC_COLD_ADC_THRESHOLD    = 3069u    // ≥此值=过冷(≤-28°C)
NTC_COLD_ADC_RECOVER      = 3049u    // ≤此值=过冷恢复(滞回)
BYD_TEMP_PROTECT_SAMPLE_DIV   = 10u  // 10ms LED轮询下，10=100ms检测一次
BYD_TEMP_PROTECT_DEBOUNCE_CNT = 3u   // 连续3次异常才触发
BYD_TEMP_PROTECT_SAMPLE_COUNT = 5u   // 丢弃首次+5次采样取平均
```

保护流程：ADC 采样 → 直接比较 ADC 阈值（不计算阻值）→ 关灯珠电源 → Halt 模式（CPU 暂停，~μA）→ RTC 5s 唤醒检查温度 → 恢复后清标志返回 TMOS。

测试功能：`BYD_TEMP_ADC_NOTIFY_ENABLE=1` 时通过 ModeGroup1 CHAR20（UUID: 0x1016）notify 上报 ADC 原始值（2字节小端）。

### Crypto protocol summary

Handshake: GW_INIT_CHL(0x2001) → DEV_AUTH_RESP(0x2002) → AUTH_RESULT(0x2006)

- **Curve:** NIST P-256 (secp256r1)
- **ECDH:** P-256, shared secret = X-coordinate (32B, big-endian)
- **ECDSA:** P-256 + SHA-256, DER output, sign with DEV ephemeral private key
- **HKDF:** HMAC-SHA256, RFC 5869 — salt=SHA256(Nonce_GW∥Nonce_DEV), PRK=HMAC(salt, shared_secret), k_enc=HKDF-Expand(PRK, "veh-iot-handshake-v1", 32)
- **AES-256-GCM:** no padding, 12B IV, 16B TAG, empty AAD
- **to_sign:** Nonce_GW∥Nonce_DEV∥PUB_GW_EPH∥PUB_DEV_EPH∥SN∥PID
- **SN**：生产序列号，由 `BYD_TOUCH_DEV_SN`（CONFIG.h）定义，当前测试值 `CH584-DEV-0001`，量产需替换为设备唯一标识。**注意**：与 Device Info 的 serial（BLE MAC 地址）是两个不同的东西

Frame format: A9 CE 31 ∥ Ver(0x10) ∥ BizID(0x02) ∥ Flags ∥ Seq ∥ Opcode(BE) ∥ PayLen(BE) ∥ TLV payload ∥ CRC16-Modbus(BE) ∥ 4E

Full protocol spec in `memory/session_handover.md`.

## 真 A/B 双分区 OTA

### Flash 布局

```
┌──────────────┐ 0x00000
│  Bootloader  │ (IAP, 独立项目)
├──────────────┤ 0x04000
│  Partition A │ 120K — Link.ld, APP_A.bin
├──────────────┤ 0x22000
│  Partition B │ 120K — Link_B.ld, APP_B.bin
└──────────────┘ 0x3E000
```

### 构建产物

每次构建产出 A/B 两套：

| 文件 | 用途 |
|------|------|
| `APP_A.bin.tmp` | A 裸镜像（手工烧录） |
| `APP_A.hex` | A 烧录文件（从 bin.tmp 导出） |
| `APP_A.bin` | A OTA 镜像（16KB 零 + 裸镜像） |
| `APP_B.bin.tmp` | B 裸镜像 |
| `APP_B.hex` | B 烧录文件 |
| `APP_B.bin` | B OTA 镜像 |

构建入口：`.cproject` postbuildStep / `BackupUpgrade_OTA.wvproj` / `obj/makefile`

### OTA 包格式

`ota_pack.py` 生成 BYD OTA zip：

```
1.7.9.20260724_RIGHT.zip
├── 1.7.9.20260724_A.bin
├── 1.7.9.20260724_B.bin
└── Config.xml (ModelID + 各自 MD5)
```

打包前强制校验：magic=0x42594441、link_base 匹配、MD5_A≠MD5_B、Config.xml 回读、zip 文件集合精确匹配。

### .ota_crc section 布局

```c
typedef struct __attribute__((packed, aligned(4))) {
    volatile uint32_t fw_size;    /* 0x08: 固件大小 */
    volatile uint32_t crc32;      /* 0x0C: CRC32 校验值 */
    volatile uint32_t magic;      /* 0x10: 0x42594441 ("BYDA") */
    volatile uint32_t link_base;  /* 0x14: 0x4000 或 0x22000 */
    volatile uint32_t reserved;   /* 0x18: 保留 */
} OTA_CrcHeader_t;
```

- `patch_crc32.py --link-base 0xXXXX` 写入 magic + link_base + CRC32
- header（0x10~0x1B）参与 CRC32 计算，CRC32 仅跳过 0x08~0x0F
- `main.c` 中 `g_ota_header` 占位，packed struct 保证布局固定

### 镜像分区绑定保护

**APP 侧**（`byd_ota.c`）：CRC32 通过后、REPORT 前，校验 `verify_link_base(s_target_start)`。link_base 不匹配 → 拒绝 reboot。

**IAP 侧**（`peripheral_main.c`）：`partition_runnable()` 统一校验 `validate_partition + verify_crc32 + verify_link_base`。全部通过才算可运行。

防护效果：B bin 写到 A 区 → CRC32 通过但 link_base=0x22000≠0x4000 → 拒绝。

### IAP 启动流程（两层决策）

**Layer 1：物理可运行性**（`partition_runnable()`，永远执行）
- `validate_partition()` — 首字节=0x6F（JAL 指令）
- `verify_crc32()` — Flash 回读 CRC32
- `verify_link_base()` — magic + link_base 匹配

**Layer 2：试运行确认**（Successful/BootCount）
- 已确认分区（Successful=1）→ 直接跳
- 未确认分区 → BootCount++，超限（3次）回滚到对侧

**自修复**：ActiveFlag 指向坏分区 + 对侧可运行 → 自动切换 ActiveFlag + Bootable，不设 Successful（由 APP 健康检查确认）。

**APP 健康检查**：启动后 5 秒内无崩溃 → `Successful |= target`。`OTA_ROLLBACK_TEST_ENABLE` 可在 1.2s 强制重启模拟崩溃。

### OTA 工具链

**主工具**：`BYD_Car_Simulator.exe`（BLE 连接 + OTA 升级 + OTA 打包）

**打包工具**：`obj/ota_pack.py`（读取版本号/左右侧，校验 header，生成 zip）

**辅助工具**：
- `tools/patch_crc32.py` — 裸镜像 CRC32 + header 嵌入（`--link-base` 必填）
- `tools/make_ota_image.py` — 裸镜像前补 16KB 零，生成 OTA 镜像

**关键文件：**
- `APP/ota_crc.c` — CRC32 校验 + `verify_link_base()`
- `APP/include/ota_crc.h` — `OTA_CrcHeader_t` 结构体 + 偏移常量
- `APP/byd_ota.c` — OTA 协议 + stream-skip + link_base 校验
- `APP/main.c` — `g_ota_header` 占位

**IAP Bootloader 项目（独立仓库）：**
- 路径：`D:\AAA_DY\my_project\BYD_LED\AAA_project_OK\4.14\4_27\CH584_4_27_updata\CH584_IAP_BYDLIGHT_V00_SRC`
- 关键文件：`APP/peripheral_main.c` — IAP 主逻辑（`partition_runnable()` + 试运行回滚 + 自修复）
- 注意：IAP 代码不在当前 APP 项目中，修改需单独编译烧录

## Coding conventions

- Type aliases: `u8`, `u16`, `u32`, `u64`, `s8`, `s16`, `s32`, `BOOL`
- `PRINT(...)` for debug UART (UART1, PB12/PB13)
- `.highcode` attribute for flash-write/time-critical functions
- `volatile` for variables shared between main context and TMOS event callbacks (e.g. `g_cache_valid`)
- TMOS event loop, not RTOS threads
- BLE notify 在 GATT 回调中直接调用 `*_Notify()` 同步发送（如 `MODEGROUP1_Char5Notify`），不用 `schedule_char_echo()` 异步队列
- 竞速模式切换 run_mode 时先关闭 race_mode 并 NOTIFY，再设置新 run_mode 并 NOTIFY（车机要求顺序：先关竞速再改模式）
- 亮度统一使用 `manual_bright_val`，不区分自动/手动模式（车机侧控制）
- 亮度映射：车机发 [0,100] 映射到实际 [13%,100%]，公式 `13 + (车机值 * 87 / 100)`，避免灯完全熄灭
- MTU 检查不拒绝握手，只打印警告（兼容车机 MTU 协商时序）
- OTA 写入时截断到 `s_target_end`，不写入超出 Image 分区的垃圾字节
- 温度保护用 ADC 阈值直接比较，不用阻值计算（省掉32位整数除法，消除上拉电阻偏差）
- 温度 ADC 测试上报通过 ModeGroup1 CHAR20（0x1016）notify，由 `BYD_TEMP_ADC_NOTIFY_ENABLE` 宏控制
- OTA 打包用 `obj/ota_pack.py`，自动从 CONFIG.h 读取版本号/左右侧，强制校验 header
- `patch_crc32.py` 必须带 `--link-base` 参数，不允许推断
- hex 从已 patch 的 bin.tmp 导出（`objcopy -I binary -O ihex`），不是从 ELF 直接转
- `OTA_CrcHeader_t` packed struct 保证 .ota_crc 布局固定，不依赖编译器排列顺序
- Successful 只由 APP 健康检查置位，IAP 只清不置
- 温度保护进入 Halt 后 RTC 5s 唤醒检查，恢复阈值 `NTC_HOT_ADC_RECOVER` 需比触发阈值有足够滞回

## Git workflow

Chinese commit messages. `git add <specific files>`, not `-A`. Never push without request.

## 项目状态

当前进度、待办、已知问题见 `task_plan.md`，历史完成记录和性能基准见 `progress.md`。

<!-- gitnexus:start -->
# GitNexus — Code Intelligence

This project is indexed by GitNexus as **CH584_APP_BYDLIGHT** (13396 symbols, 17324 relationships, 300 execution flows). Use the GitNexus MCP tools to understand code, assess impact, and navigate safely.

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
