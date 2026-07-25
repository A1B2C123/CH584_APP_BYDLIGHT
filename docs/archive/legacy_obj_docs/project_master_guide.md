# CH584/CH585 BYD 拾音氛围灯项目总手册

> 文档定位：项目总入口、交接手册、验收边界说明，以及后续 Codex/AI 助手的首读资料。
>
> 本文不是官方协议的替代品，也不把“源码已实现”自动等同于“实机已验收”。

---

## 0. 文档快照与使用规则

### 0.1 当前快照

| 项目 | 当前值 |
|---|---|
| 复核日期 | 2026-07-17 |
| APP 工程 | CH584_APP_BYDLIGHT_V00_SRC |
| APP Git 分支 | 123 |
| APP 基线提交 | 8c78c3f |
| IAP 工程 | CH584_IAP_BYDLIGHT_V00_SRC |
| IAP Git 分支 | main |
| IAP 基线提交 | f716e81 |
| 固件版本 | 1.7.9.20260724 |
| 左右侧配置 | RIGHT |
| 右侧 ModelID | 0x167501 |
| 回滚测试宏 | OTA_ROLLBACK_TEST_ENABLE = 0 |
| 温度 ADC Notify | BYD_TEMP_ADC_NOTIFY_ENABLE = 0 |

这些值是文档复核时的快照。后续发布版本变化时，应先更新本表，再更新测试证据。

### 0.2 状态术语

本文统一使用以下状态，避免把实现状态和验收结论混为一谈：

| 状态 | 含义 |
|---|---|
| 已实现 | 源码中存在完整实现，并已做静态核对 |
| 已构建 | 对应版本已在指定工具链中成功生成产物 |
| 已观察 | 对话或临时串口输出中观察到预期行为，但证据未归档进项目 |
| 已归档验证 | 项目目录中存在可复核日志、包或测试报告 |
| 待验证 | 缺少实机或车机闭环证据，不能判定验收通过 |
| 已知风险 | 已发现设计、实现、注释或证据缺口，需要显式管理 |

### 0.3 事实来源优先级

发生冲突时按下面顺序处理：

1. 芯片实物、BOM、原理图和 WCH 官方资料决定硬件事实。
2. BYD 官方协议 PDF 决定外部接口要求，但手册中的明显笔误仍需通过车机联调确认。
3. 链接脚本、工程配置、源码和构建脚本决定当前固件真实行为。
4. 当前版本的实机日志决定“是否已验证”。
5. 本手册用于汇总和导航，不应反过来覆盖源码事实。
6. docs/superpowers/specs 下的设计文档可能记录历史方案，不能直接当作当前实现。

### 0.4 更新责任

以下变化发生时必须同步更新本文：

- 固件版本、左右侧、ModelID 或广播名称变化。
- Flash、DataFlash、链接脚本或 OTA 镜像格式变化。
- APP/IAP 状态结构变化。
- BLE UUID、协议帧、加密算法或测试工具变化。
- 量产宏、阈值、灯珠数量或硬件引脚变化。
- 新增验收日志、关闭风险或出现新的已知问题。

---

## 1. 项目定位

本项目是 BYD 拾音氛围灯 BLE 固件，包含氛围灯控制、拾音灯效、触摸交互、安全握手、状态持久化、NTC 温度保护和 A/B OTA。

当前主要能力：

- BLE 广播、连接、GATT 服务和 Device Information。
- 常亮、呼吸、拾音、主题色、渐变和竞速灯效。
- 24/25 灯珠配置和 5050/4020B 单线 RGB 时序配置。
- 麦克风 ADC、自适应底噪、平滑、Attack/Release 和节拍检测。
- SG3259M 类触摸芯片的软件 I2C 读取和触摸事件上报。
- ECDH、ECDSA、HKDF、AES-256-GCM 安全通信。
- 模式、亮度、颜色和自定义名称的断电记忆。
- BYD FE FE OTA 协议、真 A/B 分区、镜像完整性校验和崩溃回滚。
- DET NTC 过热/过冷保护、RGB 断电、Halt 和 RTC 周期复测。
- OTA 打包、车机模拟、加密联调和错误包测试工具。

当前文档结论：

- OTA A/B 和回滚机制在代码层面已经形成闭环。
- 错误包 01~10 已有项目内日志。
- 正常升级、回滚和 Successful 日志在对话中已观察，但完整证据尚未统一归档。
- NTC 保护代码已实现，但触发、Halt、恢复和恒温箱标定尚不能按现有证据判定正式验收通过。
- 正式车机端 OTA 兼容性仍有协议字段差异需要关闭，见第 17.1 节。

---

## 2. 总体架构

~~~mermaid
flowchart LR
    Car["BYD 车机 / 测试工具"] --> BLE["BLE GATT 服务"]
    BLE --> APP["APP 固件"]
    APP --> Mode["模式与状态机"]
    APP --> Touch["触摸与加密"]
    APP --> RGB["RGB / 麦克风 / NTC"]
    APP --> OTA["OTA 接收与目标分区写入"]
    OTA --> DF["DataFlash A/B 状态"]
    DF --> IAP["IAP Bootloader"]
    IAP --> A["APP A @ 0x04000"]
    IAP --> B["APP B @ 0x22000"]
    A --> Health["5 秒健康确认"]
    B --> Health
    Health --> DF
~~~

系统由两个独立工程配合完成：

| 工程 | 责任 |
|---|---|
| CH584_APP_BYDLIGHT_V00_SRC | BLE、灯效、触摸、安全、NTC、OTA 接收、健康确认 |
| CH584_IAP_BYDLIGHT_V00_SRC | 上电校验、A/B 选择、试运行计数、回滚、最终跳转 |

APP 和 IAP 是两个独立 Git 仓库。任何 A/B 状态结构、Flash 布局、CRC 规则或 link_base 规则变化，都必须同时核对两个仓库。

推荐工程入口：

~~~text
APP: CH584_APP_BYDLIGHT_V00_SRC/BackupUpgrade_OTA.wvproj
IAP: CH584_IAP_BYDLIGHT_V00_SRC/BackupUpgrade_IAP.wvproj
~~~

obj/makefile、obj/subdir.mk 等文件由 MRS 生成，不应当作唯一工程配置来源。

---

## 3. 芯片身份与构建目标

当前工程存在历史命名混用，不能只根据目录名判断目标芯片。

| 证据 | 当前内容 |
|---|---|
| 工程目录 | CH584_* |
| HAL/include/CONFIG.h | CHIP_ID = ID_CH584 |
| BackupUpgrade_OTA.wvproj | series = CH585，mcu = CH585M |
| 启动文件 | Startup/startup_CH585.S |
| ISP 库 | libISP585 |
| SVD | CH585.svd |
| 串口日志 | CH585_BLE_LIB_V1.4.4 |

工程实际构建链明显偏向 CH585M，但 CHIP_ID 仍为 ID_CH584，源码注释称其与 CH585SFR 定义兼容。

量产要求：

- 以实物丝印、BOM 和硬件设计确认最终料号。
- 未确认前不要仅为“名称统一”修改 CHIP_ID。
- 若更改 CHIP_ID、启动文件或 ISP 库，必须重新验证 BLE、Flash、DataFlash、ADC、低功耗和 OTA。
- 交付包中应写明实际芯片料号，而不是只写“CH584/CH585”。

---

## 4. 关键目录与入口文件

~~~text
APP/                    APP 主流程、业务状态、OTA、触摸安全
APP/include/            APP 对外结构、事件、OTA 和协议头
HAL/                    MCU、睡眠、RTC 和硬件抽象
HAL/Touch_Key/          RGB、麦克风、NTC、触摸和旧协议实现
HAL/include/CONFIG.h    产品配置和量产宏主要入口
Profile/                BLE GATT 服务实现
Profile/include/        BLE UUID、长度和参数编号
Enc/                    AES、ECC、SHA256、HMAC 等算法实现
Ld/                     A/B 链接脚本
Startup/                RISC-V 启动代码
LIB/                    WCH BLE 库对象
StdPeriphDriver/        WCH 外设和 ISP 库
tools/                  构建后处理、OTA 和测试工具
obj/                    构建产物、打包脚本、验收材料
Hardware/               协议、芯片和硬件资料
docs/superpowers/specs/ 历史设计说明
~~~

重点源码：

| 子系统 | 入口 |
|---|---|
| APP 启动 | APP/main.c |
| BLE/TMOS 主任务 | APP/peripheral.c |
| 模式与持久化 | APP/mode_control.c |
| RGB、麦克风、NTC | HAL/Touch_Key/LED.c |
| 触摸硬件 | HAL/Touch_Key/KEY.c |
| 触摸安全协议 | APP/touch_security_proto.c |
| 触摸密码学 | APP/touch_crypto.c |
| BYD OTA | APP/byd_ota.c |
| 镜像 CRC32/link_base | APP/ota_crc.c |
| IAP 启动回滚 | ../CH584_IAP_BYDLIGHT_V00_SRC/APP/peripheral_main.c |

源码目录中存在 .bak、.tmp、rar 和生成物。评审时以工程实际编译输入和 Git 受控源码为准。

---

## 5. Flash 与 DataFlash 布局

### 5.1 Code Flash

~~~text
0x00000 - 0x03FFF   IAP / Bootloader     16 KB
0x04000 - 0x21FFF   APP Partition A      120 KB
0x22000 - 0x3FFFF   APP Partition B      120 KB
0x40000 ...         BLE ROM/LIB 相关区域
~~~

关键定义：

~~~c
IMAGE_A_START_ADD = 0x00004000
IMAGE_B_START_ADD = 0x00022000
IMAGE_SIZE        = 120 * 1024
~~~

链接脚本：

| 文件 | FLASH origin |
|---|---|
| Ld/Link.ld | 0x00004000 |
| Ld/Link_B.ld | 0x00022000 |
| IAP Ld/Link.ld | 0x00000000 |

这是“真 A/B”结构：A 和 B 都是独立链接、独立运行的 APP，不存在 B 启动后再复制到 A 的步骤。

### 5.2 DataFlash

当前 ISP585 定义：

~~~text
FLASH_ROM_MAX_SIZE = 0x70000
EEPROM_PAGE_SIZE   = 0x100  (256 bytes)
EEPROM_BLOCK_SIZE  = 0x1000 (4096 bytes)
~~~

当前地址计算结果：

| 用途 | 宏 | 当前地址 | 大小/说明 |
|---|---|---:|---|
| OTA A/B 状态 | OTA_DATAFLASH_ADD | 0x6000 | OTADataFlashInfo_t 位于 256 字节页内 |
| 业务状态/名称 | BYD_STATE_STORE_ADDR | 0x6F00 | 256 字节页 |
| BLE SNV | BLE_SNV_ADDR | 0x7000 | 1 x 256 字节 |
| 旧 Access 数据 | FREQ_ACCESS_ADDR | 0x23000 | 旧代码地址，复用前必须单独审计 |

注意：

- 当前 OTA、业务状态和 SNV 页面不重叠。
- BYD_STATE_STORE_ADDR 使用 256 字节页，不是 4 KB 对齐地址。
- 源码中仍有“4KB 擦除”“需 4K 对齐”的旧注释，不能据此推导当前真实页大小。
- 增加新 DataFlash 数据前要检查地址范围，而不只是检查起始地址是否相等。

---

## 6. 主要硬件引脚

以下引脚来自当前源码，不替代原理图：

| 功能 | 端口/引脚 | 源码 |
|---|---|---|
| DET NTC ADC | PA4 / ADC channel 0 | HAL/include/LED.h |
| RGB 单线数据 | PA5 | HAL/include/LED.h |
| RGB 电源使能 | PA14 | HAL/include/LED.h |
| 麦克风 ADC | PA15 / ADC channel 5 | HAL/include/LED.h |
| 触摸 SDA | PB4 | HAL/Touch_Key/KEY.c |
| 触摸 SCL | PB5 | HAL/Touch_Key/KEY.c |
| 触摸 INT | PB6 | HAL/Touch_Key/KEY.c |
| Debug UART1 RX | PB12 | APP/main.c |
| Debug UART1 TX | PB13 | APP/main.c |

触摸通道映射在 HAL/Touch_Key/protocol.h 中定义，共使用 KEY_1 到 KEY_6。

---

## 7. APP 启动与运行主流程

APP/main.c 当前启动顺序：

1. 可选开启 DCDC。
2. 配置 HSE 电容和系统时钟。
3. DEBUG 构建初始化 UART1。
4. 打印 BLE 库和固件版本。
5. 从 DataFlash 读取 ActiveFlag 到 CurrImageFlag。
6. 初始化 BLE 库。
7. 初始化 HAL。
8. 初始化 GAP Peripheral Role。
9. 执行 Peripheral_Init。
10. 进入 TMOS_SystemProcess 主循环。

Peripheral_Init 负责：

- 注册 TMOS 任务。
- 初始化触摸安全会话和 ECC 预计算。
- 注册 GAP、GATT、Device Information 和业务服务。
- 初始化 ModeControl。
- 初始化 BYD OTA。
- 注册 GATT 回调。
- 根据 A/B 状态启动 5 秒健康确认和可选回滚测试。

运行模型以 TMOS 事件驱动为主。长耗时操作应避免直接阻塞 GATT 回调；当前 OTA 擦除和触摸握手已使用任务事件分离部分耗时工作。

---

## 8. BLE 服务地图

Peripheral_Init 当前注册以下服务：

| 模块 | 主要用途 | 关键 UUID |
|---|---|---|
| Device Information | 版本、厂商、ModelID | Profile/devinfo_service.c |
| BYD ModeGroup1 | 名称、模式、亮度、颜色、触摸配置、ADC 调试 | 0x000D~0x0016 及 0x100D~0x1016 |
| BYD ModeState1 | 开关、State2 同步、竞速开关和频率 | 0x0017~0x001A 及描述 UUID |
| BYD Event | 触摸事件和安全握手 | 0x0021、0x0022 及描述 UUID |
| BYD OTA | START/DATA/REPORT、状态和分区 | 0x200C、0x200D、0x200F、0x2013、0x2010 |
| Legacy OTA Profile | 旧 WCH OTA 入口 | Service 0xFEE0 / Char 0xFEE1 |
| Simple Profile | 旧兼容服务 | Service 0xFFE0 / Char 0xFFE1~0xFFE5 |

重要说明：

- 多个 BYD 业务头文件中可见 0x3004 等相同短 Service UUID。
- 实际服务识别还依赖完整 UUID、属性表和 Characteristic UUID，不能只用短 Service UUID 判断业务。
- 修改 UUID、长度或权限后，必须同步车机、测试工具和协议文档。
- OTA CHAR1/CHAR2 长度为 509，当前 BLE_BUFF_MAX_LEN 为 512。

### 8.1 左右侧与 Device Information

配置位置：HAL/include/CONFIG.h。

| BYD_AMBIENT_RIGHT_SIDE | 产品侧 | ModelID |
|---:|---|---|
| 0 | LEFT | 0x780B73 |
| 1 | RIGHT | 0x167501 |

当前配置为 RIGHT。版本号由 BYD_FIRMWARE_VERSION 统一提供给 BLE Device Information 和 OTA。

---

## 9. 氛围灯协议、模式和状态

业务帧定义位于 APP/include/mode_control.h。

~~~text
Header      A9 CE 31
Version     0x10
Biz ID      0x15
Opcode      0x0001
Wire data   显式序列化的 18 bytes
CRC16       Wire payload CRC
Tail        0x4E
~~~

LightPayload_t 主要字段：

| 类别 | 字段 |
|---|---|
| 开关 | sleep_switch |
| 主题 | color_mode |
| 运行模式 | run_mode |
| 拾音方向 | light_dir |
| 亮度 | auto_bright_switch、auto_bright_val、manual_bright_val |
| 颜色 | custom_rgb、grad_start_rgb、grad_end_rgb |
| 竞速 | race_mode、flicker_freq |

运行模式：

| 值 | 模式 |
|---:|---|
| 0 | 常亮 |
| 1 | 呼吸 |
| 2 | 拾音 |

主题色模式包括运动、浪漫、冥想、森系、奇幻、单色和渐变。竞速由 race_mode 独立控制，flicker_freq 为 0~3。

State2 同步由 MODESTATE1 CHAR3 / UUID 0x0018 承载。BYD_STATE2_SYNC_NOTIFY_ENABLE = 1 时，连接和状态变化可触发主动同步。

### 9.1 C 结构体与线格式不是同一尺寸

APP/include/mode_control.h 注释把 LightPayload_t 写成“packed 18 字节”，但当前结构包含 LightEffect、AmbientLightMode 等 enum。当前编译命令没有 -fshort-enums，A/B map 中全局 frame 的实际大小均为 0x26，也就是 38 字节：

~~~text
LightFrame_t 固定字段和尾部 14 bytes
LightPayload_t 实际 C ABI      24 bytes
LightFrame_t 总大小            38 bytes
~~~

业务持久化和 State2 主收发链没有直接 memcpy 整个 LightPayload_t，而是逐字段显式转换为 payload18[18]，因此线格式仍保持 18 字节。

但 ModeControl_SyncSettings 当前使用 sizeof(LightPayload_t) 计算 frame.payload 的 CRC，同时 payload_len 又固定写 18+2。这个函数目前主要更新运行时 frame，State2 回包另有显式 18 字节构造器；即便如此，它仍是一个真实 ABI 风险。

TouchFrame_t 也包含 enum，不能假设 packed 会自动把 enum 压缩为 1 字节。

后续处理原则：

- 线协议结构优先使用 uint8_t、显式字节数组和编码/解码函数。
- 不要通过开启 -fshort-enums 悄悄改变整个工程 ABI。
- 如需保留 C 结构，应增加编译期 sizeof 断言并修正 ModeControl_SyncSettings 的 CRC 输入。

---

## 10. RGB 灯效

核心文件：

~~~text
HAL/Touch_Key/LED.c
HAL/include/LED.h
HAL/include/CONFIG.h
APP/mode_control.c
~~~

当前关键配置：

| 配置 | 当前值 |
|---|---:|
| BYD_FEATURE_RGB_ENABLE | 1 |
| BYD_RGB_LED_COUNT | 24 |
| BYD_RGB_LED_TYPE | 0，5050 |
| BYD_BRIGHT_MIN_NORMAL | 30 |
| BYD_BRIGHT_MIN_RACE | 23 |
| BYD_BRIGHT_MAX | 80 |
| BYD_TEST_COLOR_CYCLE_ENABLE | 0 |

RGB 数据使用单线时序发送，发送前执行 Gamma 2.2 查表和亮度映射。24 灯与 25 灯的中心点定义不同，修改灯珠数量后必须回归竞速、拾音方向和中心扩散效果。

当前主要灯效：

- 常亮。
- 呼吸。
- 拾音四方向。
- 主题预设。
- 自定义单色和渐变。
- 竞速中心扩散/扫描类效果。
- 测试用七色循环。

风险与注意事项：

- RGB 时序与 CPU 时钟、编译优化和中断抖动相关。
- 4020B 参数主要来自比例推算，不能直接视为实测通过。
- BYD_TEST_COLOR_CYCLE_ENABLE 量产必须为 0。
- 修改 BYD_BRIGHT_MAX 会影响亮度、发热和整机电流，需要同步温升验证。

---

## 11. 麦克风拾音

麦克风输入为 PA15 / ADC channel 5，核心逻辑位于 HAL/Touch_Key/LED.c。

当前处理链：

~~~text
ADC 采样
  -> 软件增益
  -> 动态底噪跟踪
  -> 自适应动态范围
  -> EMA 平滑
  -> Attack/Release 包络
  -> 0~36 档映射
  -> 不同方向的灯珠显示
~~~

当前主要参数：

| 参数 | 当前值 |
|---|---:|
| BYD_MIC_EFFECT_GAIN | 100 |
| BYD_MIC_SMOOTH_ALPHA_PCT | 60 |
| BYD_MIC_ATTACK_STEP | 14 |
| BYD_MIC_RELEASE_STEP | 7 |
| BYD_MIC_NOISE_GUARD_BAND | 50 |
| BYD_MIC_MIN_DYNAMIC_RANGE | 500 |
| BYD_MIC_BEAT_EMA_ALPHA_PCT | 6 |
| BYD_MIC_BEAT_THRESHOLD_RATIO | 150 |
| BYD_MIC_BEAT_COOLDOWN_FRAMES | 5 |
| BYD_MIC_DEBUG_LOG_ENABLE | 0 |

历史设计文档 docs/superpowers/specs/2026-06-06-mic-adaptive-threshold-design.md 记录了设计背景，但其行号和部分旧实现描述可能已过期。

验收建议：

- 安静环境下确认灯珠不会持续误亮。
- 小音量、中音量和大音量分别验证动态范围。
- 发动机/路噪变化时验证底噪跟踪不会吞掉音乐信号。
- 24/25 灯、四种拾音方向分别验证。
- 检查麦克风 ADC 与 NTC ADC 切换后通道恢复是否稳定。

---

## 12. 触摸与安全通信

### 12.1 触摸硬件

触摸芯片通过软件 I2C 连接：

~~~text
PB4 = SDA
PB5 = SCL
PB6 = INT
~~~

触摸事件包括单击、双击、长按和上下滑动。BYD_TEST_TOUCH_LOCAL_CONTROL = 0 时，触摸主要上报车机，不直接本地修改灯效。

### 12.2 安全协议

核心文件：

~~~text
APP/touch_proto.c
APP/touch_security_proto.c
APP/touch_crypto.c
APP/peripheral.c
Enc/
~~~

主要 opcode：

| Opcode | 含义 |
|---:|---|
| 0x2000 | QUERY_CAP |
| 0x2001 | GW_INIT_CHL |
| 0x2002 | DEV_AUTH_RESP |
| 0x2006 | AUTH_RESULT |
| 0x2010 | DEV_OP_PUSH |
| 0x20FF | ERROR |

当前安全配置：

| 配置 | 当前值 |
|---|---:|
| BYD_TOUCH_CRYPTO_ENABLE | 1 |
| BYD_TOUCH_WCH_CRYPTO_ENABLE | 1 |
| BYD_TOUCH_ECDSA_DER_FORMAT | 1 |
| BYD_TOUCH_EVENT_ENCRYPT_ENABLE | 1 |
| BYD_TOUCH_AES_GCM_ENABLE | 强制 1 |
| BYD_TOUCH_EVENT_REQUIRE_AUTH | 1 |
| BYD_TOUCH_CRYPTO_SELFTEST_ENABLE | 0 |
| BYD_TOUCH_GCM_TEST_TRIGGER | 0 |

安全流程：

1. 车机发送 GW_INIT_CHL，包含 Nonce_GW 和车机临时公钥。
2. 设备生成临时 P-256 密钥对和 Nonce_DEV。
3. 设备执行 ECDH 并通过 HKDF-SHA256 派生 32 字节 k_enc。
4. 设备生成 ECDSA DER 签名并发送 DEV_AUTH_RESP。
5. 车机验证后发送 AUTH_RESULT。
6. 后续触摸事件使用 AES-256-GCM，包含 12 字节 IV 和 16 字节 TAG。

AUTH_RESP 有超时重发机制：首发后等待，未收到 AUTH_RESULT 时最多重发两次。当前事件位和实现以 APP/include/peripheral.h、APP/peripheral.c 为准，历史设计文档中的旧事件位可能已经变化。

### 12.3 量产安全风险

当前 BYD_TOUCH_DEV_SN 为固定测试值 CH584-DEV-0001。源码注释已经明确要求量产替换为设备唯一标识。

量产前必须确认：

- SN 是否使用芯片唯一 ID、烧录序列号或 BLE MAC。
- 固定测试私钥、测试向量和敏感日志是否从量产配置中清除。
- ECDSA DER 格式与车机端一致。
- RNG 熵源、断连重建会话和重放处理经过评审。
- 自测关闭后仍有量产抽检或离线向量验证。

tools/README.md 声明 ble_crypto_test.py 已连续三轮通过，但本次复核未把原始三轮日志作为正式证据归档。

---

## 13. 业务状态持久化

ModeControl_Init 先加载默认值，再调用 ModeControl_LoadState 恢复断电状态。

持久化记录：

~~~text
magic       = "BYDS"
version     = 0x03
payload18   = 业务字段显式编码后的固定 18 字节线格式
custom_name = 72 bytes
crc16       = payload18 + custom_name 的 CRC
~~~

实现支持旧版本 0x01、0x02 迁移到 0x03。

当前保存策略：

- 业务变化后不是所有路径都立即直接擦写。
- peripheral.c 中存在延迟保存和最小保存间隔，用于合并连续写入。
- ModeControl_SaveState 会写后回读并校验 CRC。

注意：

- DataFlash 擦写会阻塞 CPU，不能在高频交互中无限调用。
- 修改 payload18 的字段顺序、编码长度或 custom_name 长度时必须升级存储版本。
- 新增状态字段要设计向前/向后迁移，不可直接扩大结构后继续使用旧版本号。

---

## 14. 电源、看门狗和低功耗

当前配置：

| 配置 | 当前值 |
|---|---:|
| DCDC_ENABLE | FALSE |
| HAL_SLEEP | FALSE |
| CLK_OSC32K | 1，内部 32K |
| BLE_CALIBRATION_ENABLE | TRUE |
| BLE_CALIBRATION_PERIOD | 120000 ms |

HAL_SLEEP = FALSE 表示常规 TMOS 空闲睡眠未打开，但 NTC 保护中的 Halt 是独立保护路径，仍会主动进入深睡并通过 RTC 唤醒。

OTA 期间 Flash 擦除和写入时间较长，APP 会暂时调整看门狗复位行为，OTA 会话退出后恢复。修改 OTA 异常路径时要检查每个 return 是否恢复看门狗状态。

IAP 跳转前需要清理中断、外设和系统状态。跳转目标是 RISC-V 分区起始的 JAL 入口，不使用 ARM 的 MSP/Reset_Handler 向量表模型。

---

## 15. NTC 温度保护

### 15.1 硬件与配置

源码中的硬件模型：

~~~text
VCC(3V) -> 51K pull-up -> PA4 ADC -> NTC(10K@25C, B3950) -> GND
~~~

NTC 温度升高时阻值下降，ADC 下降；温度降低时阻值上升，ADC 上升。

当前配置：

| 参数 | 当前值 |
|---|---:|
| BYD_TEMP_PROTECT_ENABLE | 1 |
| BYD_TEMP_PROTECT_SHUTDOWN_ENABLE | 1 |
| BYD_TEMP_ADC_NOTIFY_ENABLE | 0 |
| NTC_HOT_ADC_THRESHOLD | 500（当前上板测试值；量产原值 55） |
| NTC_HOT_ADC_RECOVER | 520（当前上板测试值；量产原值 60） |
| NTC_COLD_ADC_THRESHOLD | 1450 |
| NTC_COLD_ADC_RECOVER | 1229 |
| BYD_TEMP_PROTECT_SAMPLE_DIV | 10 |
| BYD_TEMP_PROTECT_DEBOUNCE_CNT | 3 |
| BYD_TEMP_PROTECT_SAMPLE_COUNT | 5 |

### 15.2 执行流程

1. LED 轮询按分频周期触发温度采样。
2. 首次采样初始化 PA4 ADC，并执行 rough calibration。
3. 每次采样前恢复 DET ADC 通道，避免麦克风 ADC 覆盖配置。
4. 丢弃第一次转换，多次采样取平均。
5. 正常检测和 Halt 复测共用同一采样函数，对平均值叠加 rough calibration 并限幅。
6. 达到过热或过冷条件并连续去抖后，关闭 RGB 电源。
7. 清空 RGB 数据并进入 Halt 保护循环。
8. 暂停非 RTC 中断，通过 RAM 中的官方 LowPower_Halt 进入 Halt，RTC 每 5 秒唤醒复测。
9. 恢复条件满足后退出 Halt，恢复原 RTC/中断状态和 RGB 电源，不复位设备。

BYD_TEMP_PROTECT_SHUTDOWN_ENABLE 的真实语义：

~~~text
1 = 触发实际关灯和 Halt 保护
0 = 只采样/上报，不触发关断
~~~

CONFIG.h 中“1关闭”的旧注释是错误的。

### 15.3 当前验收边界

已实现：

- ADC 初始化、通道恢复、丢首样和多样本平均。
- 阈值、去抖、RGB 断电。
- 官方 LowPower_Halt、RTC 独占唤醒和原地恢复路径。
- 正常检测与 Halt 复测统一 ADC 校准和边界语义。
- A/B 编译、链接、map、反汇编和镜像 CRC 静态验收通过（2026-07-17）。
- 可选 BLE CHAR20 / UUID 0x1016 ADC Notify。

待归档验证：

- 恒温箱中实际触发温度。
- 过热和过冷分别触发。
- Halt 功耗。
- RTC 5 秒唤醒周期。
- 恢复阈值和防抖。
- 恢复后 BLE、灯效和触摸功能。

当前注意事项：

- `LED.c` 中公式示例为理论参考值 125/3069，`CONFIG.h` 当前使用 500/520 和 1450/1229 做上板恢复测试，不能混作量产温度结论。
- 静态验收不能替代连续 RTC 唤醒、BLE 重连、冷热边界和 Halt 功耗的真机测试。
- 设计和验收标准见 `docs/superpowers/specs/2026-07-17-temperature-halt-recovery-design.md`。

在完成硬件标定前，不应把当前 ADC 阈值直接写成确定的摄氏温度验收值。

---

## 16. BYD OTA BLE 特征与分区选择

OTA Service 关键特征：

| 参数 | UUID | 方向/用途 |
|---|---:|---|
| OTA CHAR1 | 0x200C | 车机写 START、DATA、REPORT |
| OTA CHAR2 | 0x200D | 设备 Notify 应答 |
| OTA CHAR3 | 0x200F | OTA capability |
| OTA CHAR4 | 0x2013 | OTA status |
| OTA CHAR5 | 0x2010 | 当前运行/刷包分区 |

当前分区上报：

| 当前 APP | CHAR5 值 | 车机应选择 |
|---|---:|---|
| A | 0 | B 包 |
| B | 1 | A 包 |

车机依据 CHAR5 选择包；设备仍固定把数据写到当前运行分区的对侧。

保护关系：

- 当前运行 A 时，设备目标地址固定为 B 的 0x22000。
- 当前运行 B 时，设备目标地址固定为 A 的 0x04000。
- 运行地址检查防止误擦当前正在执行的分区。
- 最终 link_base 校验防止 A 包写入 B 或 B 包写入 A。

---

## 17. OTA 命令与传输流程

当前固件实现的命令：

| 命令 | 值 | 当前实现 |
|---|---:|---|
| START | 0x11 | 版本 16B + chunk 2B + 总帧数 2B + 包 CRC16 2B |
| DATA | 0x12 | frame_no 2B + 保留/地址 4B + 数据 |
| REPORT | 0x13 | 完成确认并触发状态写入和复位 |

实验室工具与固件当前约定：

- frame_no 从 0 开始。
- DATA 元数据长度为 6 字节。
- 4 字节地址/保留字段当前固件不使用。
- 最大 chunk 为 495 字节。
- 位图最多记录 512 帧。
- OTA .bin 前 0x4000 字节零前缀也参与传输和包级 CRC。
- 固件写 Flash 时跳过这 0x4000 字节前缀。

流程：

1. 连接 BLE 并读取当前分区。
2. 选择对侧 A/B 包。
3. 发送 START。
4. 设备检查长度、chunk、帧数、版本和目标分区。
5. 异步擦除目标分区。
6. 逐帧发送 DATA，设备按 frame_no 计算写地址。
7. 重复帧通过位图识别并直接应答，不重复写 Flash。
8. 所有唯一帧完成后比较包级 CRC16。
9. 从 Flash 回读并校验镜像 CRC32。
10. 校验 magic 和 link_base。
11. 等待车机发送 REPORT。
12. 写入 A/B 试运行状态并复位。

BYD_OTA_REPORT_TRIGGER_REBOOT 当前为 1，因此校验成功后不会立即自动重启，而是等待 REPORT。

### 17.1 官方手册与当前实现的差异

Hardware/pdf_cache/byd_ota_加水印_加水印.md 中的 DATA 描述为：

~~~text
包序号 2B，从 1 开始
数据长度 2B
程序数据 N
数据区长度 = 4 + N
~~~

当前固件和项目内工具实现为：

~~~text
frame_no 2B，从 0 开始
地址/保留 4B
程序数据 N
数据区长度 = 6 + N
~~~

这是正式车机兼容性的高优先级差异。现有项目工具通过只能证明“工具与固件一致”，不能单独证明“固件与量产车机一致”。

关闭方式：

- 保存真实车机 0x12 原始帧。
- 确认序号起点、4/6 字节元数据和最后一帧填充规则。
- 若正式车机与手册一致，应设计兼容解析，而不是直接破坏当前工具链。

---

## 18. 校验体系

项目不是简单的“两个 CRC”，而是多层校验。

| 层级 | 算法/检查 | 覆盖对象 | 目的 |
|---|---|---|---|
| OTA 帧 | CRC16 | 完整 FE FE 帧，CRC 字段计算时置 0 | 检查单帧传输 |
| OTA 整包 | CRC16 | 按 DATA 数据部分链式累计 | 检查传输数据集合 |
| Flash 写后 | FLASH_ROM_VERIFY | 本次写入区域 | 检查写入结果 |
| 镜像 | CRC32 | fw_size 范围，offset 8~15 视为 0 | 检查最终镜像内容 |
| 分区绑定 | magic + link_base | 镜像头 | 防止错分区镜像 |
| IAP 入口 | 首字节 JAL + CRC32 + link_base | A/B 分区 | 启动前物理可运行性 |
| DataFlash | CRC16 | OTADataFlashInfo_t 除最后 CRC 字段 | 检查启动状态结构 |

关键认识：

- 帧 CRC16 通过不代表整包完整。
- 整包 CRC16 通过不代表 Flash 中镜像可启动。
- 镜像 CRC32 通过不代表链接基址正确。
- magic/link_base 通过不代表代码内容完整。
- IAP 每次启动重新组合这些校验，不完全信任 DataFlash 标志。

### 18.1 整包 CRC16 与乱序约束

当前代码可以：

- 去除重复帧。
- 按 frame_no 计算 Flash 地址。
- 在物理写入层面接受不同 frame_no。

但包级 CRC16 在唯一帧首次到达时按到达顺序链式累计。因此：

- 同一帧重传不会重复进入 CRC，行为正确。
- 有效唯一帧如果乱序到达，Flash 最终内容可能正确，但包级 CRC16 仍可能失败。
- 当前实现应明确要求车机按顺序发送唯一帧，只允许对当前/历史帧做重复重传。

这不是镜像 CRC32 设计错误，而是传输层包 CRC16 的顺序约束。

---

## 19. 镜像头、CRC32 与 link_base

裸镜像 APP_A.bin.tmp / APP_B.bin.tmp 的头部：

~~~text
offset 0x00~0x07   RISC-V 启动入口相关内容
offset 0x08~0x0B   fw_size
offset 0x0C~0x0F   crc32
offset 0x10~0x13   magic = 0x42594441 ("BYDA")
offset 0x14~0x17   link_base
offset 0x18~0x1B   reserved = 0
offset 0x1C...     固件代码/数据
~~~

CRC32 规则：

- 范围为裸镜像前 fw_size 字节。
- fw_size 和 crc32 字段，也就是 offset 8~15，在计算时视为 0。
- magic、link_base 和 reserved 参与 CRC32。

link_base：

| 镜像 | 期望值 |
|---|---:|
| A | 0x00004000 |
| B | 0x00022000 |

APP OTA 完成后先做 CRC32，再做 link_base。IAP 每次启动前再次检查 JAL、CRC32 和 link_base。

---

## 20. A/B DataFlash 状态 ABI

APP 和 IAP 必须使用完全一致的 OTADataFlashInfo_t。

~~~c
typedef struct
{
    unsigned char  ActiveFlag;
    unsigned char  Bootable;
    unsigned char  Successful;
    unsigned char  BootCount;
    unsigned char  VersionMajor;
    unsigned char  VersionMinor;
    unsigned char  Reserved[2];
    unsigned short Crc16;
} OTADataFlashInfo_t;
~~~

按当前编译器自然对齐，真实布局为 10 字节：

| Offset | 字段 | 大小 |
|---:|---|---:|
| 0 | ActiveFlag | 1 |
| 1 | Bootable | 1 |
| 2 | Successful | 1 |
| 3 | BootCount | 1 |
| 4 | VersionMajor | 1 |
| 5 | VersionMinor | 1 |
| 6 | Reserved | 2 |
| 8 | Crc16 | 2 |

DataFlash CRC16 实际覆盖前 8 字节，即 sizeof(OTADataFlashInfo_t) - 2。

源码中“12 字节、CRC 覆盖前 10 字节”的注释是旧注释。后续建议在 APP 和 IAP 增加编译期断言，防止编译器或字段变化悄悄破坏 ABI。

字段语义：

| 字段 | 含义 |
|---|---|
| ActiveFlag | IAP 本次目标启动分区 |
| Bootable | 允许启动的分区位图，bit0=A、bit1=B |
| Successful | 已通过 APP 健康确认的分区位图 |
| BootCount | 当前未确认目标的试运行计数 |
| Crc16 | 状态结构完整性 |

分区标志：

~~~text
PART_FLAG_A    = 0x01
PART_FLAG_B    = 0x02
BOOT_COUNT_MAX = 3
~~~

典型状态：

| 状态 | 含义 |
|---|---|
| Active=01 Boot=03 OK=02 cnt=0 | 准备试运行 A，B 已确认 |
| Active=02 Boot=03 OK=01 cnt=0 | 准备试运行 B，A 已确认 |
| Active=01 Boot=01 OK=01 cnt=0 | B 已被回滚策略移除，A 稳定 |

---

## 21. IAP 启动和回滚

IAP 核心函数：

| 函数 | 责任 |
|---|---|
| OTA_ReadStatus | 读取并校验 DataFlash；CRC 错误时扫描 A/B 重建内存状态 |
| partition_runnable | 组合 validate、CRC32 和 link_base |
| jump_APP | 执行启动策略、试运行计数和回滚 |
| OTA_WriteStatus | 读改写 256 字节 DataFlash 页 |

partition_runnable 要求：

1. 分区首指令可识别为 RISC-V JAL，不是全 0 或全 FF。
2. fw_size 合法。
3. CRC32 正确。
4. magic 正确。
5. link_base 与分区地址相同。

试运行流程：

1. OTA 将新目标设置为 Active。
2. 目标 Bootable 置位。
3. 目标 Successful 清零。
4. BootCount 清零。
5. IAP 上电发现目标 runnable 但未 confirmed。
6. BootCount 小于 3 时先加 1，再跳新分区。
7. APP 5 秒内成功确认则置位 Successful，并清零 BootCount。
8. 如果 APP 在确认前反复复位，三次试运行后 IAP 回滚。
9. 回滚时清除失败目标的 Bootable 和 Successful，恢复旧分区 Active。

目标物理不可运行时：

- 对侧必须同时满足 runnable 和 Bootable，IAP 才自动切换。
- 对侧即使物理 runnable，但 Bootable 被策略清除，当前实现不会自动“复活”它。
- 两侧都不可启动时停在 IAP 等待重新烧录。

---

## 22. APP 健康确认与崩溃测试

### 22.1 Successful 确认

APP 在 Peripheral_Init 主要初始化完成后读取当前状态。

条件：

~~~text
当前分区 Bootable = 1
当前分区 Successful = 0
~~~

满足后启动 OTA_VERIFY_PASS_EVT，5 秒后：

- 再次读取并校验 DataFlash CRC16。
- 若状态仍处于试运行，置位当前分区 Successful。
- BootCount 清零。
- 读改写状态页。

这 5 秒只证明“APP 完成初始化并存活到定时器触发”，不等于：

- BLE 一定成功连接。
- 灯效、麦克风、触摸、加密全部通过。
- NTC 保护全部通过。
- 所有业务线程长期稳定。

### 22.2 回滚测试宏

~~~c
OTA_ROLLBACK_TEST_ENABLE   = 0
OTA_ROLLBACK_TEST_TARGET   = 0
OTA_ROLLBACK_TEST_DELAY_MS = 1200
~~~

打开后，仅在当前分区 Bootable=1 且 Successful=0 时，1.2 秒后强制复位。因为 1.2 秒小于 5 秒，Successful 来不及置位，IAP 会累计试运行次数并最终回滚。

量产要求：

- OTA_ROLLBACK_TEST_ENABLE 必须为 0。
- 若调整健康确认时间，必须确保测试复位时间仍小于确认时间。
- 开启测试宏前应确认 Peripheral_TaskID 已初始化声明，当前编译问题已经通过提前声明修复。

---

## 23. 构建和镜像产物

### 23.1 关键产物

| 文件 | 内容 | 使用方式 |
|---|---|---|
| APP_A.bin.tmp | A 裸镜像 | 手工烧到 0x04000，或用于校验 |
| APP_A.hex | A 正式 HEX | 烧录工具 |
| APP_A.bin | 0x4000 零前缀 + A 裸镜像 | OTA 传输 |
| APP_B.bin.tmp | B 裸镜像 | 手工烧到 0x22000，或用于校验 |
| APP_B.hex | B 正式 HEX | 烧录工具 |
| APP_B.bin | 0x4000 零前缀 + B 裸镜像 | OTA 传输 |

不能把 APP_B.bin 当裸镜像直接烧到 0x22000。它前面带 0x4000 零前缀。

### 23.2 后处理链

主要工具：

~~~text
tools/patch_crc32.py
tools/make_ota_image.py
obj/ota_pack.py
obj/build_AB.sh
obj/build_B.sh
~~~

A 构建：

1. 使用 Ld/Link.ld 链接。
2. objcopy 并减去 0x4000 得到 APP_A.bin.tmp。
3. patch_crc32 写入 fw_size、CRC32、magic 和 link_base=0x4000。
4. 从补丁后的裸镜像生成 APP_A.hex。
5. 添加 0x4000 零前缀生成 APP_A.bin。

B 构建：

1. 使用 Ld/Link_B.ld 重新链接。
2. objcopy 并减去 0x22000 得到 APP_B.bin.tmp。
3. patch_crc32 写入 link_base=0x22000。
4. 生成 APP_B.hex。
5. 添加同样的 0x4000 零前缀生成 APP_B.bin。

BackupUpgrade_OTA.hex 是 MRS 默认产物，不应替代 APP_A.hex / APP_B.hex 作为真 A/B 交付依据。

---

## 24. OTA 打包与发布文件

执行：

~~~powershell
cd obj
python ota_pack.py
~~~

输出：

~~~text
ota升级包/<version>_<LEFT|RIGHT>.zip
~~~

zip 根目录只能包含：

~~~text
<version>_A.bin
<version>_B.bin
Config.xml
~~~

ota_pack.py 当前检查：

- A/B 裸镜像存在。
- magic 正确。
- A link_base=0x4000。
- B link_base=0x22000。
- OTA A/B 文件存在。
- A/B MD5 不同。
- 版本、左右侧和 ModelID 一致。
- Config.xml 回读一致。
- zip 文件集合精确匹配且无子目录。

ModelID：

| 侧 | ModelID |
|---|---|
| LEFT | 0x780B73 |
| RIGHT | 0x167501 |

---

## 25. 测试工具

| 工具 | 用途 |
|---|---|
| tools/ota_tool/byd_ota_tool.py | BLE OTA 桌面工具 |
| tools/test_tools/car_simulator/ | 双侧车机模拟和 OTA |
| tools/test_tools/car_simulator_mini/ | 小程序端模拟 |
| tools/test_tools/car_simulator_web/ | Web/BLE 方向的模拟工具，当前未纳入 Git |
| tools/test_tools/ota_tool/ | OTA 打包 GUI |
| tools/test_tools/ble_crypto_test.py | BLE 加密握手和事件测试 |
| tools/test_tools/touch_crypto_test_tool.html | 手工帧解析、签名和解密 |
| tools/test_tools/touch_fsm_simulator*.py | 触摸状态机模拟 |
| obj/test_error_packages/ | OTA 错误包和日志 |

依赖提示：

- Python BLE 工具通常依赖 bleak。
- 加密工具通常依赖 cryptography。
- GUI 打包产物可能依赖 pywebview、PyInstaller。
- MRS/WCH RISC-V 工具链负责正式固件构建。

dist、build、__pycache__、.exe 和大日志通常是生成物，不应默认纳入源码提交。

---

## 26. OTA 错误包结果

项目目录：

~~~text
obj/test_error_packages/
obj/test_error_packages/logs/
~~~

现有结果：

| 包 | 实际观察结果 | 结论 |
|---|---|---|
| 01_wrong_side | 镜像 CRC32 通过，link_base 与目标 B 不匹配 | link_base 拦截有效 |
| 02_truncated | 镜像 CRC32 不匹配 | 拒绝 |
| 03_all_zeros | fw_size=0 | APP 侧拒绝 |
| 04_wrong_magic | 修改 magic 后未重算 CRC32，先在 CRC32 层失败 | 未单独覆盖 magic 层 |
| 05_wrong_link_base | 修改 link_base 后未重算 CRC32，先在 CRC32 层失败 | 未单独覆盖 link_base 层 |
| 06_old_format | CRC32 失败 | 旧格式未启动 |
| 07_half_ff | APP 调试读取异常后复位，IAP 判定 B 不可运行并启动 A | 安全兜底有效，但不是优雅拒绝 |
| 08_swapped_ab | CRC32 失败 | 拒绝 |
| 09_wrong_magic_crc_ok | CRC32 通过，magic=DEADBEEF 被拒绝 | 第二层 magic 拦截有效 |
| 10_wrong_link_base_crc_ok | CRC32 通过，link_base=12345678 被拒绝 | 第二层 link_base 拦截有效 |

注意：

- README.txt 和生成器末尾仍写“8 个错误包”，与当前 10 个文件不一致。
- 03 的实际拒绝层是 fw_size，不是 README 所写的 JAL。
- 04、05 本身不能证明 link_base 层，真正证明第二层的是 09、10。
- 07 暴露 APP/ota_crc.c 的 fw_size 校验顺序问题。

---

## 27. 验证证据矩阵

| 场景 | 当前状态 | 证据 |
|---|---|---|
| A/B 链接脚本和后处理 | 已实现 | 工程配置和脚本静态核对 |
| A/B magic/link_base | 已实现 | APP_A/B.bin.tmp、ota_pack.py |
| IAP runnable 校验 | 已实现 | IAP peripheral_main.c |
| A -> B 试运行和崩溃回滚 | 已观察 | 对话串口日志，项目内待归档 |
| B -> A 正常升级和 5 秒 Successful | 已观察 | 对话串口日志，项目内待归档 |
| Successful 后再次复位显示 confirmed | 待验证 | 缺少归档日志 |
| A -> B 正常成功并长期运行 | 待归档验证 | 当前项目未发现独立正式日志 |
| A -> B -> A 连续三轮 | 待验证 | 缺少完整循环证据 |
| 错误包 01~10 | 已归档验证 | obj/test_error_packages/logs |
| 07_half_ff 优雅拒绝 | 未通过 | 当前发生复位，由 IAP 兜底 |
| NTC ADC 初始化 | 已观察 | 正常启动日志中可见初始化 |
| NTC 过热/过冷触发 | 待验证 | 缺少恒温箱日志 |
| NTC Halt/RTC/恢复 | 静态通过，真机待复测 | A/B 构建、map、反汇编和镜像 CRC 已通过；缺连续 10 次唤醒、BLE 重连和功耗日志 |
| 加密握手连续三轮 | 文档声明已通过 | tools/README.md，原始证据待统一 |
| 正式 BYD 车机 OTA DATA 帧兼容 | 待验证 | 手册与当前实现存在 4/6 字节及 1/0 起始差异 |

因此，当前不能仅凭这份文档宣布“企业级最终验收全部通过”。更准确的说法是：

> 核心机制已实现，错误包防护已有较完整证据；正式车机兼容、完整双向稳定性、Successful 二次重启、NTC 标定和量产安全项仍需关闭。

---

## 28. 已知风险与优先级

### P0：量产或车机验收前必须关闭

1. OTA DATA 格式与缓存手册不一致：当前 0-based + 6B 元数据，手册为 1-based + 4B 元数据。
2. BYD_TOUCH_DEV_SN 仍是固定测试值，量产设备身份不唯一。
3. 实际芯片料号与 CHIP_ID/工程目标命名需要硬件确认并形成交付结论。

### P1：建议正式验收前修复或形成书面接受

1. OTA_VerifyCRC32 在 fw_size 合法性检查前读取 image_start + fw_size - 16。
2. 包级 CRC16 依赖唯一帧到达顺序，当前未显式拒绝乱序帧。
3. NTC 校准规则和 Halt RAM 路径已修复；仍缺连续 RTC 唤醒、冷热边界、BLE 重连和功耗证据。
4. OTADataFlashInfo_t 源码注释尺寸错误，且缺少 APP/IAP 编译期 ABI 断言。
5. LightPayload_t 实际为 24 字节而不是注释中的 18 字节，ModeControl_SyncSettings 仍按 sizeof 计算 CRC。
6. TouchFrame_t 同样包含 enum，禁止把 packed 等同于 1 字节 enum。
7. 正常升级、回滚和 Successful 的关键日志尚未完整放入项目证据目录。

### P2：维护性和交付质量

1. CONFIG.h、LED.c、IAP 中存在旧阈值、旧页大小和旧结构尺寸注释。
2. obj、dist、build、__pycache__、.bak、.tmp、rar 和安装包混在工程目录。
3. 部分历史设计文档与当前事件位、行号和实现不同。
4. Debug 日志较多，量产前需要评估串口时序、功耗和信息暴露。
5. APP 侧读取 CurrImageFlag 时没有像 IAP 那样完整校验 DataFlash CRC，当前依赖 IAP、运行地址保护和 Flash 简单校正兜底。

---

## 29. 量产验收清单

### 29.1 身份和配置

- 确认实物芯片料号。
- 确认 BYD_FIRMWARE_VERSION。
- 确认 LEFT/RIGHT 和 ModelID。
- 为每台设备配置唯一 SN。
- OTA_ROLLBACK_TEST_ENABLE = 0。
- BYD_TEST_COLOR_CYCLE_ENABLE = 0。
- BYD_TEST_TOUCH_LOCAL_CONTROL = 0。
- BYD_TOUCH_GCM_TEST_TRIGGER = 0。
- BYD_TEMP_ADC_NOTIFY_ENABLE = 0。
- BYD_MIC_DEBUG_LOG_ENABLE = 0。

### 29.2 构建

- APP A 编译成功。
- APP B 独立链接成功。
- IAP 编译成功。
- APP_A/B.bin.tmp 头部正确。
- APP_A/B.hex 地址正确。
- A/B map 未溢出 120 KB。
- APP 和 IAP 的 Flash/DataFlash/状态 ABI 一致。
- map 中核对 LightFrame_t/TouchFrame_t 尺寸，并确认线协议全部使用显式序列化。

### 29.3 OTA

- A -> B 正常成功。
- B -> A 正常成功。
- 每个方向重启后进入正确分区。
- 5 秒后置位 Successful。
- 再次手工复位显示 target confirmed，不再增加 BootCount。
- 崩溃测试达到 3 次后回滚。
- A -> B -> A 至少连续三轮。
- 正式车机原始 DATA 帧与固件解析一致。

### 29.4 异常保护

- 错侧包。
- 截断包。
- 全 0。
- 全 FF。
- bit flip。
- 错 magic 且 CRC 正确。
- 错 link_base 且 CRC 正确。
- 旧格式包。
- 断电中断 OTA。
- 重复帧。
- 丢帧后顺序重传。
- 若需求包含乱序，必须先修复或明确拒绝乱序。

### 29.5 业务功能

- BLE 广播、连接和自动重连。
- 左右侧名称和 ModelID。
- 常亮、呼吸、拾音和竞速。
- 24/25 灯配置对应产品。
- 触摸单击、双击、长按和滑动。
- ECDH/ECDSA/HKDF/AES-GCM 握手。
- AUTH_RESP 重传。
- 状态和自定义名称断电恢复。

### 29.6 NTC

- 过热触发。
- 过冷触发。
- RGB 电源真正关闭。
- Halt 功耗测量。
- RTC 5 秒唤醒。
- 热恢复和冷恢复。
- 恢复后 BLE、触摸和灯效正常。
- 阈值来源、样机数量和环境温度记录入报告。

---

## 30. 推荐发布流程

1. 确认需求和硬件版本。
2. 更新版本号、左右侧、ModelID 和设备身份策略。
3. 检查所有量产测试宏。
4. 分别构建 APP 和 IAP。
5. 检查 A/B map、header 和 link_base。
6. 执行 ota_pack.py。
7. 保存包 MD5、Config.xml 和 zip 文件列表。
8. 完成正常双向 OTA。
9. 完成 Successful 二次重启确认。
10. 完成崩溃回滚。
11. 完成错误包和断电测试。
12. 完成 NTC、触摸、加密和主要灯效回归。
13. 将串口日志、测试版本、左右侧和测试日期放入固定证据目录。
14. APP 和 IAP 分别提交 Git。
15. 打标签并生成交付说明。

建议证据目录按版本组织：

~~~text
obj/acceptance_evidence/<version>/
  build/
  ota_a_to_b/
  ota_b_to_a/
  rollback/
  error_packages/
  temperature/
  crypto_touch/
  release_manifest.md
~~~

---

## 31. Git 与交付注意事项

APP 和 IAP 是两个仓库：

~~~text
CH584_APP_BYDLIGHT_V00_SRC/.git
CH584_IAP_BYDLIGHT_V00_SRC/.git
~~~

源码版本提交通常不应包含：

~~~text
obj/*.o
obj/*.d
obj/*.elf
obj/*.map
obj/*.lst
__pycache__/
tools/**/build/
tools/**/dist/
_build_check/
*.log
python-3.12.10-amd64.exe
~~~

交付归档版本可以保留必要 HEX、BIN、ZIP、日志和工具 EXE，但提交说明应明确“这是交付归档”，并记录这些生成物对应的源码提交。

提交前：

~~~powershell
git status --short
git diff --check
git diff --stat
~~~

不要使用 git reset --hard 或 git checkout -- 清理未确认改动。

---

## 32. 文档索引

建议阅读顺序：

1. obj/project_master_guide.md
2. obj/ota_final_acceptance_checklist.md
3. obj/project_handover.md
4. obj/ab_partition_plan.md
5. obj/link_base_protection.md
6. docs/superpowers/specs/2026-07-13-ota-ab-rollback-design.md
7. Hardware/pdf_cache/byd_ota_加水印_加水印.md
8. tools/README.md

源码阅读：

1. APP/main.c
2. APP/peripheral.c
3. APP/mode_control.c
4. HAL/Touch_Key/LED.c
5. HAL/Touch_Key/KEY.c
6. APP/touch_security_proto.c
7. APP/touch_crypto.c
8. APP/byd_ota.c
9. APP/ota_crc.c
10. ../CH584_IAP_BYDLIGHT_V00_SRC/APP/peripheral_main.c

注意：历史设计文档用于理解背景，当前实现必须回到源码和现行日志确认。

---

## 33. 典型日志速查

OTA 镜像通过：

~~~text
BYD OTA: CRC32 OK
link_base: OK
BYD OTA: CRC32 + link_base OK
BYD OTA: all done, wait for REPORT(0x13) to reboot
~~~

试运行：

~~~text
IAP: target 0x02 trial boot count=1
IAP: Jump to B @ 0x00022000
~~~

健康确认：

~~~text
OTA VERIFY: Active=0x02 bootable but not successful, start 5s timer
OTA VERIFY: 5s passed, mark successful (Active=0x02)
~~~

确认后再次启动：

~~~text
IAP: target 0x02 confirmed, jump
~~~

崩溃回滚：

~~~text
IAP: target 0x02 failed 3 trials, rollback to 0x01
IAP: rolled back to 0x01
IAP: final state Active=0x01 Boot=0x01 OK=0x01 cnt=0
~~~

错分区：

~~~text
link_base: 0x00004000 != target 0x00022000
BYD OTA: link_base mismatch, reject
~~~

NTC：

~~~text
TEMP DET: ADC initialized
HALT WAKE: adc=...
TEMP RECOVERED: normal temperature, resuming
~~~

---

## 34. 后续 Codex/AI 工作约定

进入本项目后先读本文件，再根据任务读取对应源码。

OTA 任务：

~~~text
APP/byd_ota.c
APP/ota_crc.c
APP/include/ota.h
APP/include/ota_crc.h
APP/peripheral.c
../CH584_IAP_BYDLIGHT_V00_SRC/APP/peripheral_main.c
~~~

灯效/拾音/NTC：

~~~text
HAL/Touch_Key/LED.c
HAL/include/LED.h
HAL/include/CONFIG.h
APP/mode_control.c
~~~

触摸/加密：

~~~text
HAL/Touch_Key/KEY.c
APP/touch_proto.c
APP/touch_security_proto.c
APP/touch_crypto.c
APP/peripheral.c
Enc/
~~~

BLE 协议：

~~~text
Profile/
Profile/include/
APP/peripheral.c
APP/include/mode_control.h
Hardware/pdf_cache/
~~~

工作原则：

- 先确认任务属于 APP、IAP、工具、文档还是硬件。
- 修改 A/B 状态、Flash、CRC 和 link_base 时同时核对 APP 与 IAP。
- 区分“源码实现”“实验室工具通过”“正式车机通过”和“证据已归档”。
- 不根据旧注释直接修改关键常量。
- 不把生成物、测试包和源码混成一次无法审计的提交。
- 新发现的风险和验收证据要回写本手册。

---

## 35. 当前结论

项目已经具备较完整的产品功能和 A/B OTA 安全框架，尤其是：

- A/B 独立链接和对侧写入。
- 镜像 CRC32、magic 和 link_base。
- IAP 每次启动重新校验。
- Successful 试运行确认。
- 三次失败自动回滚。
- 10 类错误包验证。
- RGB、拾音、触摸加密、状态持久化和 NTC 保护代码。

但企业级最终签收仍应以第 27、28、29 章为准。当前最需要关闭的是：

1. 正式车机 OTA DATA 格式兼容。
2. 量产唯一 SN 和芯片身份确认。
3. 07_half_ff 的非法调试读取。
4. NTC 量产标定与连续 Halt/RTC/恢复真机证据。
5. 正常双向 OTA、二次重启、回滚和温度测试证据归档。

只有这些项目形成可复核证据后，才能将“设计合理、机制可用”提升为“企业级验收通过”。
