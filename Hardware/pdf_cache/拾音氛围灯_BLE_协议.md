# 拾音氛围灯 BLE 协议

拾音氛围灯 BLE 协议
版本号：A/0 秘密等级：★机密★ 文件编号：BYD-IOT-BLE-A00-2026

适用范围：车身域控相关 BLE 外设（拾音氛围灯）；适配 BYD 智能座舱 DiLink150 及后续平台。

---

## 1. 引言

### 1.1 编订目的

定义并统一 BLE 外设（拾音氛围灯）在座舱中的广播名称、GATT 服务/特性、握手鉴权如加密敏感、事件上报、OTA 升级等协议，确保设备可接入、可认证、抗重放/防篡改与安全交互操作。

### 1.2 范围

- 车端网关（GW）<=> BLE 设备（Dev）的接入句通信；
- 拾音氛围灯配备触摸滑动条，支持双击、滑动（上滑/下滑），长按三种操作模式；
- 支持左右两侧设备独立连接与同步控制。

### 1.3 术语与缩写

| 缩写 | 含义 | 作用 |
|------|------|------|
| HMAC | 基于哈希的消息认证码 | 验证消息完整性和真实性 |
| pub_hash_reg | 出厂时设备公钥做 SHA-256，取其前 16 字节（128 bit） | 用于判断端侧是否为用户快速校验公钥合法性 |
| Nonce_GW / Nonce_DEV | 网关/设备各自生成的随机数（16 B） | 防重放，保证每次握手唯一 |
| ECDSA | 椭圆曲线数字签名算法 | 验证消息来源和完整性 |
| ECDH | 椭圆曲线 Diffie-Hellman（P-256） | 双方协商共享秘密 |
| HKDF | 基于 HMAC 的密钥派生函数（SHA-256） | 从共享秘密派生出多用途不同的对称密钥 |
| k_enc | 从 HKDF 派生出的 32 B AES-GCM-256 密钥 | 后续交互用层数据加密 |
| AAD | AEAD 附加认证数据 | 头字段防篡改（SN、PID、序列号等明文未纳入认证） |
| IV | 初始化向量（12B） | AES-GCM 的 12 B 随机向量，保证密文随机性 |
| AES-GCM | 高级加密标准-伽罗瓦/计数器模式（256 bit） | 同时提供机密性与认证性 |
| SN/PID | 序列号/产品编号 | |

---

## 2. 项目目标与约束

### 2.1 目标

- 适配拾音氛围灯，支持加密敏感事件上报（双击、滑动、长按等触摸滑动条操作）；
- 完成可连接 BLE 外设身份校验；会话级密钥生成、加密通信；
- 加密范围：Event Service 的 Request1 和 Response1 特性需要 AES-256-GCM 加密传输（涉及整车安全）；其他特性（灯效控制、设备参数等）通过普通 BLE 读写操作即可，无需加密；
- 加密方式统一采用 AES-256-GCM（含 IV 和 TAG），遵循 BLE 通用加密公共规范。

### 2.2 约束

- 推荐 ATT MTU >= 185；若 <= 23，应断开本次连接；
- 统一大端序用于 Opcode/数字/字段；
- 拾音氛围灯 Model ID：0xFFD750；
- 设备商品名：拾音氛围灯（左/右侧）；
- 最多支持 2 个同类型拾音氛围灯设备同时连接车机（左侧 + 右侧）。

---

## 3. BLE 广播与服务特性

### 3.1 设备广播定义

广播时间轮播暂定 30s。

- Type 0x01：设备支持的蓝牙类型（可选）；
- Type 0x09：设备广播的名字，由于特性中存储的名字较长，此处可以投屏截断；
- Type 0xFF：厂商自定义广播数据。

### 3.2 厂商数据（Manufacturer Data）

| 字段 | 长度 | 说明 |
|------|------|------|
| Company ID | 2B | BYD 厂商 ID |
| Model ID | 3B | 0x 参考如下图片 |
| 保留 | nB | 其他厂商自定义字段 |

**生产商：深圳东原电子有限公司 设备商品名：左拾音氛围灯**

| Octet | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 |
|-------|---|---|---|---|---|---|---|---|---|----|----|----|----|
| Value | 0x0C | 0x06 | 0x34 | 0x0C | 0x01 | 0x01 | 0x02 | 0x03 | 0x15 | 0x03 | 0x78 | 0x0B | 0x73 |
| Description | Length | Manufacturer-Specific Data | BYD Vendor ID | Version | Value | Value | Device Type | Value | Value | Model ID | Value | Value | Value |

**生产商：深圳东原电子有限公司 设备商品名：右拾音氛围灯**

| Octet | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 | 13 |
|-------|---|---|---|---|---|---|---|---|---|----|----|----|----|
| Value | 0x0C | 0x06 | 0x34 | 0x0C | 0x01 | 0x01 | 0x02 | 0x03 | 0x15 | 0x03 | 0x16 | 0x75 | 0x01 |
| Description | Length | Manufacturer-Specific Data | BYD Vendor ID | Version | Value | Value | Device Type | Value | Value | Model ID | Value | Value | Value |

### 3.3 设备服务与特性定义表

**加密传输说明：**
- Event Service 的 Request1（0x00000021）和 Response1（0x00000022）需要加密传输（涉及车控安全，触摸滑动条事件如双击、滑动、长按等）；
- 其他所有特性（Device Information、OTA、Mode Group、State Group 等）不需要加密传输，通过普通 BLE 读写操作即可。

#### Device Information Service (0x180A)

| 功能名称（Service） | UUID | 操作权限（Permissions） | 属性（Characteristic） | 属性值（Characteristic Value） | 备注 |
|---------------------|------|------------------------|----------------------|------------------------------|------|
| Device Information Service 0x180A | 0x2A28 | Read | Software Version | "string" | 1.0.0 |
| | 0x2A29 | Read | Manufacturer String | "string" | 左拾音氛围灯/右拾音氛围灯 |
| | 0x2A25 | Read | Serial Number | "string" | 使用蓝牙 MAC 地址或是产品定义 |
| | 0x2A24 | Read | Model Number | "string" | Model Number String，内部硬写为 BYD IoT 设备模型库中的 Model ID（产品功能—识别码），格式为 String，无需前缀 0x，左侧 modelID：0x780B73，右侧 modelID：0x167501 |
| | 0x2A27 | Read | Hardware Version | "string" | 1 |
| | 0x2A26 | Read | Firmware Version | "string" | 固件版本号格式要求：主版本号.子版本号.修订版本号.发布日期，如 1.1.1.20240925 |

#### OTA Service

| 功能名称（Service） | UUID | 操作权限（Permissions） | 属性（Characteristic） | 属性值（Characteristic Value） | 备注 |
|---------------------|------|------------------------|----------------------|------------------------------|------|
| OTA Service 0000200 C-427D- EETD- 6974- 7DC1FA 381C06 | 0000200 C-427D- EETD- 6974- 7DC1FA 381C06 | Write | Write Data | 多段 uint[n] 的数据格式 | OTA 升级过程中车机向 IoT 设备发送的数据 |
| | 0000200 D-427D- EETD- 6974- 7DC1FA 381C06 | Notify | Notify Data | 多段 uint[n] 的数据格式 | OTA 升级过程中 IoT 设备向车机发送的数据 |
| | 0000200 E-427D- EETD- 6974- 7DC1FA 381C06 | Read, Write, Notify | OTA Capability | 0~1 | "0": "Not Support", "1": "Support" |
| | 0000200 F-427D- EETD- 6974- 7DC1FA 381C06 | Read, Notify | OTA Status | 0~1 | 仅提供给设备使用。"0": "Not in ota", "1": "In ota"（每 1s 主动上报，方便智慧屏可知） |
| | 00002010-427D- EETD- 6974- 7DC1FA 381C06 | Read | Brush Packet Partition | "0"/"1"/"2" | "0": "N", "1": "A", "2": "B"（升级包含分区） |

#### Event Service

| 功能名称（Service） | UUID | 操作权限（Permissions） | 属性（Characteristic） | 属性值（Characteristic Value） | 备注 |
|---------------------|------|------------------------|----------------------|------------------------------|------|
| Event Service 0000300E | 00000002 1-427D- EETD- 6974- 7DC1FA 381C06 | Write/Write No Response | Request 1 | | 发送触摸滑动条请求，具体定义参考事件类型定义 |
| | 00000011 1-427D- EETD- 6974- 7DC1FA 381C06 | Read | Request 1 Description | {"name": "Request", "format": "uint[n]", "values": [{"key": 1}] | 描述特性的作用 |
| | 00000002 2-427D- EETD- 6974- 7DC1FA 381C06 | Notify | Response1 | 0~10 | 事件响应（涉及车控安全：双击、滑动、长按等触摸事件） |
| | 00000012 2-427D- EETD- 6974- 7DC1FA 381C06 | Read | Response1 Description | {"name": "Response", "format": "uint[n]", "values": {"key": 1}] | 响应描述 |
| | 00000000 0-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode1 | String | 车机自定义名称。定义：UTF-8编码字符串，最长72字节。出厂初始值：和厂商默认名称相同，后续只要需要更改，则需要更新后的内容，OTA不能更新。车机在"添加新设备"流程中设备名称需要与此名称一致，厂商或者响应中由于长度限制放不下则截断显示。 |
| | 00000010 0-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode1 Description | {"name": "New Name Mode", "format": "string", "values": "xxxxxxxxxxxx"} | |
| | 00000000 2-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode2 | String | 设备默认名称，车机不可以修改，KLADN|BLE |
| | 00000010 2-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode2 Description | {"name": "Default Name Mode", "format": "string", "values": "BYD车载氛围灯"} | |

#### Mode Group1 Service (0000300B-427D-EETD-6974-7DC1FA381C06)

| 功能名称（Service） | UUID | 操作权限（Permissions） | 属性（Characteristic） | 属性值（Characteristic Value） | 备注 |
|---------------------|------|------------------------|----------------------|------------------------------|------|
| Mode Group1 Service 0000300B-427D-EETD-6974-7DC1FA381C06 | 00000000 3-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode3 | 0~3 | 氛围灯模式："0": "常亮", "1": "呼吸", "2": "拾音/音乐"（从底部到顶部呈现），"3": "速度"（预留） |
| | 00000010 3-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode3 Description | {"name": "Mode Select", "format": "uint8", "min": "0", "max": "3", "values": "0~3"} | 模式选择 |
| | 00000000 4-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode4 | 0~3 | 灯效方向："0": "拾音/音乐(1)"（从底部到顶部呈现），"1": "拾音/音乐(2)"（从顶部到底部呈现），"2": "拾音/音乐(3)"（从中间向两边呈现），"3": "拾音/音乐(4)"（从两边向中间呈现） |
| | 00000010 4-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode4 Description | {"name": "Light Direction", "format": "uint8", "min": "0", "max": "3", "values": "0~3"} | 灯效方向 |
| | 00000001 4-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode5 | 0~7 | 拾音氛围灯灯效（为当下灯效颜色，渐变色和双色参与轮换） "0": "~~流动", "1": "~~渐变", "2": "~~呼吸", "3": "~~篝火", "4": "~~星光", "5": "~~单色", "6": "~~渐变色", "7": "~~" |
| | 00000010 5-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode5 Description | {"name": "Light Effect", "format": "uint8", "min": "0", "max": "7", "values": "0~7"} | 灯效选择 |
| | 00000001 2-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode6 | 0xFFFFFFFF AAAABBBB | 颜色调节——颜色选择。一共九个字节，前三个字节是颜色的值，后六字节分别为 Start color（3字节）和 End color（3字节） |
| | 00000010 1-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode6 Description | {"name": "ColorPick", "format": "string", "values": "aaaaaabbbbbb"} | 颜色选择 |
| | 00000001 3-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode7 | 0~1 | 自动亮度/手动亮度切换（所有颜色/模式下都支持亮度调节）：0：手动亮度 1：自动亮度（默认） |
| | 00000010 3-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode7 Description | {"name": "Auto Brightness Switch", "format": "uint8", "min": "0", "max": "1", "values": "0-1"} | 亮度调节功能支持自动亮度、手动亮度切换 |
| | | | Mode8 | 0~100 | 亮度百分比。 |
| | 00000001 4-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode8 | | 自动亮度：车机系统根据环境值亮度转化为屏幕亮度百分比后发送给设备端。手动亮度：用户调节亮度百分比时，将调节结果发送至设备端（设备端默认初始值65%） |
| | 00000010 1-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode8 Description | {"name": "Brightness Pct", "format": "uint8", "min": "0", "max": "100", "step": "1", "unit": "%", "values": "0-100"} | 亮度百分比 |
| | 00000001 5-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode9 | 0~1 | 触摸滑动条点击控制。"0"（双击）（灯光切换），"1"（长按）（打开智慧互联APP BYD车载氛围灯设置卡片） |
| | 00000010 1-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode9 Description | {"name": "Touch Control", "format": "uint8", "min": "0", "max": "1", "values": "0~1"} | 触摸控制 |
| | 00000001 6-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | Mode10 | 参见说明 | 触摸滑动条滑动控制。在用户滑动期间，设备每300ms向车机系统发送一次以上下滑过的增量值，增量值为每300ms内滑动过的格量。00-07：滑动的格数 01-06，T (01-06) 向下滑过的格量，V：滑动的格数 01-06 |
| | 00000010 1-427D- EETD- 6974- 7DC1FA 381C06 | Read | Mode10 Description | {"name": "Touch Slide", "format": "array", "values": "0001-0106"} | 比如0001代表从上向下滑动1格，0106代表从下向上滑动6格 |

#### State Group1 Service (0000300B)

| 功能名称（Service） | UUID | 操作权限（Permissions） | 属性（Characteristic） | 属性值（Characteristic Value） | 备注 |
|---------------------|------|------------------------|----------------------|------------------------------|------|
| State Group1 Service 0000300B | 00000001 7-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | State1 | 0~1 | 虚拟按键。"0": "关灯"（设备进入休眠状态，供电不断、通讯不断、灯灭），"1": "灯开"（恢复设备离线状态，按照设置灯点亮） |
| | 00000010 1-427D- EETD- 6974- 7DC1FA 381C06 | Read | State1 Description | {"name": "Virtual Button", "format": "uint8", "min": "0", "max": "1", "values": "0~1"} | 虚拟按键 |
| | 00000001 8-427D- EETD- 6974- 7DC1FA 381C06 | Write, Read, Notify | State2 | 0x00aa...bb... | 左右BYD车载氛围灯所有需要同步的设置项，字节数组。左右灯效设置项需同步：当同时安装两个氛围灯时，选择同步后可使对端BYD车载氛围灯灯效及参数与本端相同。包括：颜色、亮度、模式。厂商可以自定义自己的数据格式，字节数组，包含所有需要同步的设置项。每次点击确定同步，从底层ACK写入，写入到底层开始响应。三种场景需要notify，一是设备连接到车机时，二是操作某个设置项，三是全部同步完成后响应。如果flag为0x0表示连接后的notify，flag为0x01表示设置某个参数的全部设置项同步完成notify，flag为0x02表示单个参数修改完成后notify。写入的序号和回复的序号需要一致，便于确定与响应的是哪次同步步数。 |
| | 00000010 8-427D- EETD- 6974- 7DC1FA 381C06 | Read | State2 Description | {"name": "Setting Sync", "format": "uint[n]", "values": "1"} | 左右灯效设置项同步 |

---

## 4. 通信流程

主设备（座舱）--> 发起连接 --> 请求 MTU（<=23 断开重连）--> 发现服务 --> 订阅 Notify --> 握手协商加密密钥（见安全部分）--> 进行后续 BLE 通信

### 整体流程

（参见时序图：GW_QUERY_CAP -> DEV_CAP_RESP -> GW_INIT_CHL -> DEV_AUTH_RESP -> AUTH_RESULT -> HMAP密钥协商 -> 数据加密通信AES-256-GCM）

---

## 5. 帧格式

### 5.1 帧格式内容

| Offset | 字段 | 宽度 | 备注 |
|--------|------|------|------|
| 0~2 | HEADER | 3B | 协议帧头固定 A9 CE 31 |
| 3 | Ver | 1B | 高 4 bit = 主版本；低 4 bit = 次版本（当前 0x10 = v1.0） |
| 4 | BizID | 1B (0-255) | 业务 ID（0x0/0xFF 保留，认证协议为 0x02） |
| 5 | Flags | 1B | bit7: ACK_Req（是否要响应）；bit6: ENC（是否加密传输）；bit5-0 保留 |
| 6 | SeqID | 1B | 主机自增 0-255 循环（id num + 1）% 256 |
| 7-8 | Opcode | 2B | 大端序，业务内命令码 |
| 9-10 | PayLoad Length | 2B | Payload 字节数（0~ MTU-HEAD），包含 CRC 长度 |
| 11--- | Payload | n | 各业务自定义（TLV/TV） |
| CRC | | 2B | Payload 的 CRC16 |
| last | TAIL | 1B | 协议尾缀固定 4E |

### 5.2 操作码（Opcodes）

| Opcode | 名称 | 方向 | 说明 |
|--------|------|------|------|
| 0x2001 | GW_INIT_CHL | GW->Dev | 随机关联本次临时公钥（不加密） |
| 0x2002 | DEV_AUTH_RESP | Dev->GW | 设备签名+身份（不加密） |
| 0x2006 | AUTH_RESULT | GW->Dev | 握手结果通知 |
| 0x2010 | DEV_OP_PUSH | Dev->GW | 设备事件上报（加密） |
| 0x20FF | ERROR | 任意 | 错误/拒绝（见 5.5 错误码） |

### 5.3 事件类型（TV 格式，大端）

#### 5.3.1 触摸滑动条事件

拾音氛围灯配备触摸滑动条，支持四种触摸操作事件：

| 事件类型 | 编码 | 载荷 | 说明 |
|---------|------|------|------|
| 单击 | T=0x03 | — | 单次点击触摸滑动条，触发灯光开关切换 |
| 双击 | T=0x04 | — | 400ms 内连续两次点击，触发功能开关切换 |
| 长按 | T=0x05 | — | 长按触摸滑动条 > 1秒，打开智慧互联 APP 拾音灯设置卡片 |
| 上滑 | T=0x06 | V=1B 增量值 | 向上滑动，增量值表示调节幅度（1-6） |
| 下滑 | T=0x07 | V=1B 增量值 | 向下滑动，增量值表示调节幅度（1-6） |

#### 5.3.2 数据包示例（明文 TV）

**单击事件：**

```
代码块
1  [0x03]          --> 单击
```

**双击事件：**

```
代码块
1  [0x04]          --> 双击
```

**长按事件：**

```
代码块
1  [0x05]          --> 长按
```

**上滑事件：**

```
代码块
1  [0x06, 0x05]    上滑，增量 5
```

**下滑事件：**

```
代码块
1  [0x07, 0x03]    --> 下滑，增量 3
```

### 5.4 错误码定义

#### 错误码 TLV 定义

| Type | 名称 | 长度 | 用途 |
|------|------|------|------|
| 0x01 | VOICE_ERROR | 1B | 语音业务错误码，供语音 TTS 使用 |
| 0x02 | CRYPTO_ERROR | 1B | 加密协议错误码，供加密通信使用 |

#### T=0x01 语音业务错误码值定义

| Value | 名称 | 含义 | TTS |
|-------|------|------|-----|
| 0x00 | NULL | 空 | 云端回调 TTS |
| 0x01 | EXECUTE_SUCCESS | 执行成功 | 云端对应 TTS |
| 0x02 | EXECUTE_FAIL | 执行失败 | 抱歉，操作失败了，请稍后再试 |
| 0x03 | INSTRUCTION_REPEAT | 重复指令 | 已经在做这个状态了呢 |
| 0x04 | LOW_BATTERY | 低电量执行 | 当前设备电量低，无法执行操作 |
| 0x05 | UNSUPPORTED | 指令不支持 | 抱歉，不支持该指令 |
| 0x06 | CONDITION_NOT_MET | 条件不满足 | 抱歉，执行条件不满足 |
| 0x07 | INVALID_PARAM | 非法参数 | 抱歉，超出设置范围了 |
| 0x08 | DEVICE_OFF | 设备未开机 | 当前设备未开机 |
| 0x09 | SYNC_FAIL | 同步失败 | 同步失败，稍后再试 |

#### T=0x02 加密协议错误码值定义

| Value | 名称 | 含义 |
|-------|------|------|
| 0x01 | SIGNATURE_VERIFY_FAIL | 签名验证失败 |
| 0x02 | SUITE_NOT_SUPPORTED | 加密套件不支持 |
| 0x03 | PUBKEY_FORMAT_ERROR | 公钥格式错误 |
| 0x04 | DEVICE_NOT_REGISTERED | 设备未注册 |
| 0x05 | HANDSHAKE_INCOMPLETE | 握手未完成 |
| 0xFF | UNKNOWN_ERROR | 未知错误 |

#### T=0x03 分片错误

| Value | 名称 | 含义 |
|-------|------|------|
| 0xFF | UNKNOWN_ERROR | 未知错误 |

---

## 6. 数据帧样例

### 6.1 GW_QUERY_CAP（主-->从）不加密

用途：网关查询设备支持的加密套件列表。

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 1.0
 3  02              # BizID = 0x02（认证）
 4  80              # Flags = 1000 0000 (ACK_Req=1, Encrypt=0)
 5  00              # SeqID = 0x00
 6  20 01           # Opcode = 0x2001 (GW_INIT_CHL)  [注: 实际为GW_QUERY_CAP]
 7  00 02           # Len = 2 (无Payload，仅CRC)
 8  XX XX           # CRC16
```

### 6.2 DEV_CAP_RESP（从-->主）不加密

用途：设备回应支持的加密套件列表，拾音氛围灯仅支持 Suite 0x01（AES-256-GCM）。

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 1.0
 3  02              # BizID = 0x02（认证）
 4  80              # Flags = 1000 0000 (ACK_Resp, Encrypt=0)
 5  00              # SeqID = 0x00（与请求对应）
 6  20 00           # Opcode = 0x2000 (DEV_CAP_RESP)
 7  00 07           # Len = 7 (5B Payload + 2B CRC)
 8
 9  DF 00 01 01     # T=0xDF, L=1, V=[0x01] 支持加密套件 AES-256-GCM
10
11  XX XX           # CRC16
12  4E              # EOF
```

### 6.3 GW_INIT_CHL（主-->从）不加密

用途：网关抛出随机数和本次会话的公钥，让设备绑定此会话，防重放。

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 1.0
 3  02              # BizID = 0x02（认证）
 4  80              # Flags = 1000 0000 (ACK_Req=1, Encrypt=0)
 5  B1              # SeqID
 6  20 01           # Opcode = 0x2001 (GW_INIT_CHL)
 7  00 50           # Len（无明文长度需要计算内客）
 8
 9  01 D0 18 9F 4C 6A 72 21 38 5E 99 01 22 7A C4 55 D8    # T=0x01 Nonce_GW 16B
10  02 20 XX XX XX XX XX XX XX XX XX XX XX XX XX XX    # T=0x02, L=32B, PUB_GW_EPH (32B)
11  03 59 XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX    # T=0x03, L=89, ...（约89字节）
12  DF 00 01 01     # T=0xDF 支持套件: V=0x01=AES-256-GCM
13
14  XX XX           # CRC16
```

### 6.4 DEV_AUTH_RESP（从-->主）不加密

用途：设备给出序列号、型号、自己的随机数、公钥、签名。

签名内容（设备侧）：

```
代码块
1  to_sign = Nonce_GW || Nonce_DEV || PUB_GW_EPH || PUB_DEV_EPH || SN || PID
2  hash    = SHA256( to_sign )
3  SIG_DEV = ECDSA_Sign( dev_LTSK, hash )
```

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 1.0
 3  02              # BizID = 0x02（认证）
 4  80              # Flags = 0000 0000（无ACK，未加密）
 5  02              # SeqID = 0x02
 6  20 02           # Opcode = DEV_AUTH_RESP (0x2002)
 7  00 8B           # Len = 0x008B（示例，包括CRC长度）
 8
 9  02 00 10 [Nonce_DEV]    # T=0x02, 16B 随机数
10  03 00 03 [SN bytes]    # T=0x03, SN（ASCII）
11  04 00 03 [PID]          # T=0x04, PID（3字节）
12  05 00 00 03 [PUB_GW_EPH]    # T=0x05=30, 3B设备长期身份公钥（压缩）
13  06 00 21 [PUB_DEV_EPH]    # T=0x06, 33字节本次会话临时公钥（压缩）
14  07 00 48 [SIG_DEV]      # T=0x07, 72B ECDSA 签名
15
16  XX XX           # CRC16
17  4E              # EOF
```

### 6.5 握手结果 AUTH_RESULT (0x2006)

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 1.0
 3  02              # BizID = 0x02（认证）
 4  00              # Flags = 0（无需ACK，未加密）
 5  03              # SeqID = 0x03
 6  20 06           # Opcode = 0x2006 (AUTH_RESULT)
 7  00 06           # Len = 6（无CRC）
 8
 9  10 00 01 01     # T=0x10, L=1, V=0x01（01成功 00失败）
10  XX XX           # CRC16
11  4E              # EOF
```

### 6.6 后续数据帧（AES-256-GCM 加密）

后续双向普通业务帧 Flags 的 Encrypt=1，对简单 TVL 帧 AES-256-GCM 封装。

拾音氛围灯使用 Suite 0x01（AES-256-GCM），加密帧包含 IV（12B）和 TAG（16B）字段。

TLV 类型与 Tbox 通用文件分片传输协议）保持一致，避免类型冲突。

| Type | 名称 | 说明 |
|------|------|------|
| 0x23 | ENC_IV | AES-GCM IV (12B)，同分片协议 FILE_IV |
| 0x24 | ENC_TAG | AES-GCM TAG (16B)，同分片协议 FILE_TAG |
| 0x25 | ENC_DATA | 密文数据，同分片协议 FILE_FRAG_DATA |

#### 通用加密帧结构

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 1.0
 3  02              # BizID = 0x02
 4  C0              # Flags: ACK_Req=1, ENC=1
 5  XX              # SeqID
 6  20 10           # Opcode = DEV_OP_PUSH (0x2010)
 7  00 XX           # Len (Payload + CRC)
 8
 9  23 00 0C [IV 12B]    # T=0x23, L=12，IV = 12B 随机数 (AES-GCM-256 使用)
10  24 00 10 [TAG 16B]    # T=0x24, L=16，AES-GCM TAG (16B)
11  25 00 XX [Cipher Data]    # T=0x25, L=密文长度，密文数据
12  XX XX           # CRC16
13  4E              # EOF
```

---

## 7. 触摸事件数据帧示例（会话态 / AES-256-GCM）

### 7.1 单击事件 (T=0x03)

明文TV：03 (1B)

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 0x10 (v1.0)
 3  02              # BizID = 0x02
 4  40              # Flags = 0100 0000 (ENC=1, ACK=0)
 5  10              # SeqID = 0x10
 6  20 10           # Opcode = 0x2010 (DEV_OP_PUSH)
 7  00 25           # Len = 37 (Payload + CRC)
 8
 9  23 00 0C 0C A1 B2 C3 D4 00 00 00 00 00 00 00 10    # T=0x23, L=12, IV(12B)
10  24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX    # T=0x24, L=16, TAG(16B)
    XX XX
11  25 00 01 XX    # T=0x25, L=1, CT(1B) = Enc(03)
12
13  XX XX           # CRC16
14  4E              # EOF
15
16  ; 明文TV: 03 (单击)
```

### 7.2 双击事件 (T=0x04)

明文TV：04 (1B)

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 0x10 (v1.0)
 3  02              # BizID = 0x02
 4  40              # Flags = 0100 0000 (ENC=1)
 5  11              # SeqID = 0x11
 6  20 10           # Opcode = 0x2010 (DEV_OP_PUSH)
 7  00 25           # Len = 37
 8
 9  23 00 0C 0C A1 B2 C3 D4 00 00 00 00 00 00 00 11    # T=0x23, L=12, IV(12B)
10  24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX    # T=0x24, L=16, TAG(16B)
    XX XX
11  25 00 01 XX    # T=0x25, L=1, CT(1B) = Enc(04)
12
13  XX XX           # CRC16
14  4E              # EOF
15
16  ; 明文TV: 04 (双击)
```

### 7.3 长按事件 (T=0x05)

明文TV：05 (1B)

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 0x10 (v1.0)
 3  02              # BizID = 0x02
 4  40              # Flags = 0100 0000 (ENC=1)
 5  12              # SeqID = 0x12
 6  20 10           # Opcode = 0x2010 (DEV_OP_PUSH)
 7  00 25           # Len = 37
 8
 9  23 00 0C 0C A1 B2 C3 D4 00 00 00 00 00 00 00 12    # T=0x23, L=12, IV(12B)
10  24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX    # T=0x24, L=16, TAG(16B)
    XX XX
11  25 00 01 XX    # T=0x25, L=1, CT(1B) = Enc(05)
12
13  XX XX           # CRC16
14  4E              # EOF
15
16  ; 明文TV: 05 (长按)
```

### 7.4 上滑事件，增量 5 (T=0x06, V=0x05)

明文TV: 06 05 (2B)

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 0x10 (v1.0)
 3  02              # BizID = 0x02
 4  40              # Flags = 0100 0000 (ENC=1)
 5  13              # SeqID = 0x13
 6  20 10           # Opcode = 0x2010 (DEV_OP_PUSH)
 7  00 26           # Len = 38
 8
 9  23 00 0C 0C A1 B2 C3 D4 00 00 00 00 00 00 00 13    # T=0x23, L=12, IV(12B)
10  24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX    # T=0x24, L=16, TAG(16B)
    XX XX
11  25 00 02 XX XX    # T=0x25, L=2, CT(2B) = Enc(06 05)
12
13  XX XX           # CRC16
14  4E              # EOF
15
16  ; 明文TV: 06 05 (上滑，增量5)
```

### 7.5 下滑事件，增量 3 (T=0x07, V=0x03)

明文 TV: 07 03 (2B)

```
代码块
 1  A9 CE 31        # SOF
 2  10              # Ver = 0x10 (v1.0)
 3  02              # BizID = 0x02
 4  40              # Flags = 0100 0000 (ENC=1)
 5  14              # SeqID = 0x14
 6  20 10           # Opcode = 0x2010 (DEV_OP_PUSH)
 7  00 26           # Len = 38
 8
 9  23 00 0C 0C A1 B2 C3 D4 00 00 00 00 00 00 00 14    # T=0x23, L=12, IV(12B)
10  24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX    # T=0x24, L=16, TAG(16B)
    XX XX
11  25 00 02 XX XX    # T=0x25, L=2, CT(2B) = Enc(07 03)
12
13  XX XX           # CRC16
14  4E              # EOF
15
16  ; 明文TV: 07 03 (下滑，增量3)
```

---

## 密钥派生说明

双方独立计算：

```
代码块
1 、共享秘密（ECDH）
  shared_secret = ECDH( priv_local_eph, pub_peer_eph )

2、HKDF-Extract:
  salt    = SHA256( Nonce_GW || Nonce_DEV )
  PRK     = HMAC_SHA256( key=salt, data=shared_secret )

3、HKDF-Expand:
  k_enc = hkdfExpand(PRK, info="veh-iot-handshake-v1", 32)   // 32 字节（256 位）
```

生成的 32 字节 k_enc 直接作为 AES-256-GCM 密钥使用（不截断）。

### 解密（GW 侧）

```
代码块
  plaintext = AES-256-GCM-Decrypt(k_enc, IV, cipherText, TAG)
```

其中：

- k_enc：32B 会话密钥
- IV：T=0x23 中的 12B
- TAG：T=0x24 中的 16B
- cipherText：T=0x25 中的密文

注意：AAD（附加认证数据）暂不使用，后续如有安全需求可扩展。

---

文档提取完毕，共 23 页。
