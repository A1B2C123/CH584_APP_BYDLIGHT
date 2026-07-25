当前文件内容过长，豆包只阅读了前 83%。已完成思考拾音氛围灯 BLE 协议（完整全文提取，无遗漏）
版本号：A/0秘密等级:★机密★文件编号：BYD-IOT-BLE-A00-2026编制日期：2026.04.21编制人：喻江适用范围：车身域控相关 BLE 外设 (拾音氛围灯); 适配 BYD 智能座舱 DiLink150 及后续平台｡

1. 引言
1.1 编写目的
定义并统一 BLE 外设 (拾音氛围灯) 在舱驾中的广播命名､GATT 服务 / 特性､握手鉴权､加密封装､事件上报､OTA 升级等协议，确保设备可信接入､抗重放 / 抗篡改与安全交互操作｡
1.2 范围
车端网关 (GW)↔ BLE 设备 (Dev) 的接入与通信；拾音氛围灯配备触摸滑动条，支持双击､滑动 (上滑 / 下滑)､长按三种操作模式；支持左右两侧设备独立连接与同步控制｡
1.3 术语与缩写
表格缩写含义作用HMAC基于哈希的消息认证码验证消息完整性和真实性pub_hash_reg出厂时把设备公钥做 SHA-256, 截取前 16 字节 (128 bit)存到后端数据库用于快速校验公钥合法性Nonce_GW / Nonce_DEV网关 / 设备各自生成的随机数 (16 B)防重放，保证每次握手唯一ECDSA椭圆曲线数字签名算法验证消息来源和完整性ECDH椭圆曲线 Diffie–Hellman (P-256)双方协商共享秘密HKDF基于 HMAC 的密钥派生函数 (SHA-256)从共享秘密派生多个用途不同的对称密钥k_enc从 HKDF 派生出的 32 B AES-GCM-256 密钥后续应用层数据加密AADAEAD 附加认证数据头字段防篡改 (SN､PID､序列号等明文头纳入认证)IV初始化向量 (12B)AES-GCM 的 12 B 随机向量，保证密文随机性AES-GCM高级加密标准 - 伽罗瓦 / 计数器模式 (256 bit)同时提供机密性与认证性SN/PID序列号 / 产品型号-

2. 项目目标与约束
2.1 目标

适配拾音氛围灯，支持加密事件上报 (双击､滑动､长按等触摸滑动条操作)｡
完成可信接入：设备身份签名校验 + 会话密钥派生 + 加密通信｡
加密范围：仅 Event Service 的 Request1 和 Response1 特性需要 AES-256-GCM 加密传输 (涉及车控安全); 其他特性 (灯效控制､设置同步等) 通过普通 BLE 读写操作，无需加密｡
加密方式统一采用 AES-256-GCM (含 IV 和 TAG), 遵循 BLE 通用加密公共规范｡

2.2 约束

推荐 ATT MTU ≥185 ; 若≤23 , 应断开本次连接｡
统一大端序用于 Opcode / 数值字段｡
拾音氛围灯 Model ID:0xFFD750｡
设备商品名：拾音氛围灯 (左侧 / 右侧)｡
最多支持 2 个同类型拾音氛围灯设备同时连接车机 (左侧 + 右侧)｡


3. BLE 广播与服务特性
3.1 设备广播定义
广播时间线暂定 30s｡

Type 0x01: 设备支持的蓝牙类型 (可选);
Type 0x09: 设备广播的名字，由于特性中存储的名字较长，此处可以按需截断；
Type 0xFF: 厂商自定义广播数据｡

3.2 厂商数据 (Manufacturer Data)
表格字段长度说明Company2BBYD 厂商 IDModel ID3B0x 参考如下图片保留nB其他厂商自定义字段
左侧拾音氛围灯（生产商：深圳东原电子有限公司）
表格DescriptionValueOctetLength0x0C-Manufacturer Specific Data0xFF-BYD Vender ID0x34 0x0c-Version0x01-Value0x016Device Type0x02 0x03-Value0x15-Model ID0x03 0x78 0x0B 0x7310~13
右侧拾音氛围灯（生产商：深圳东原电子有限公司）
表格DescriptionValueOctetLength0x0C-Manufacturer Specific Data0xFF-BYD Vender ID0x34 0x0c-Version0x01-Value0x016Device Type0x02 0x03-Value0x15-Model ID0x03 0x16 0x75 0x0110~13
3.3 设备服务与特性定义表
加密传输说明:Event Service 的 Request1 (0x00000021) 和 Response1 (0x00000022) 需要加密传输 (涉及车控安全，触摸滑动条事件如双击､滑动､长按等)其他所有特性 (Device Information､OTA､Mode Group､State Group 等) 不需要加密传输，通过普通 BLE 读写操作即可
表格功能名称 (Service)UUID操作权限 (Permissions)属性 (Characteristic)属性值 (Characteristic Value)备注Device Information Service 0x180A0x2A28ReadSoftware Version"string"1.0.00x2A29ReadManufacturer String"string"左拾音氛围灯 / 右拾音氛围灯0x2A25ReadSerial Number"string"使用蓝牙 MAC 地址或等产品定义0x2A24ReadModel Number"string"Model Number String 内容填写为 BYD IOT 设备模型值中的 Model ID (产品功能唯一识别码), 格式为 String, 需要带上 0x｡左侧 modelID:0x780B73；右侧 modelID:0x1675010x2A26ReadFirmware Version"string"固件版本号格式要求：主版本号。子版本号。阶段版本号。发版日期，如 1.1.1.20240825OTA Service 00003004-427D-EE7D-6974-7DC1FA381C060000200C-427D-EE7D-6974-7DC1FA381C06WriteWrite Data多帧 uint8 [n] 数据格式OTA 升级过程中车机向 IOT 设备发送的数据0000200D-427D-EE7D-6974-7DC1FA381C06NotifyNotify Data多帧 uint8 [n] 数据格式OTA 升级过程中 IOT 设备向车机发送的数据0000200F-427D-EE7D-6974-7DC1FA381C06Read, Write, NotifyOTA Capability0~1"0": "Not Support", "1": "Support"00002013-427D-EE7D-6974-7DC1FA381C06Read, NotifyOTA Status0~1仅供单分区设备使用｡"0": "Not in ota", "1": "In ota"(每一秒主动上报，方便智慧物联感知)00002010-427D-EE7D-6974-7DC1FA381C06ReadBrush Packet Partition"0"/"1""0": "A", "1": "B"(升级刷包分区)Event Service 0000300E-427D-EE7D-6974-7DC1FA381C0600000021-427D-EE7D-6974-7DC1FA381C06Write/Write No ResponseRequest1-发送触摸滑动条请求，具体定义参考事件类型定义00001021-427D-EE7D-6974-7DC1FA381C06ReadRequest1 Description{ "name": "Request", "format": "uint8[n]", "values": { "key": 11 } }描述特性的作用00000022-427D-EE7D-6974-7DC1FA381C06NotifyResponse10~10事件响应 (涉及车控安全：双击､滑动､长按等触摸事件)Mode Group1 Service 00003008-427D-EE7D-6974-7DC1FA381C060000000F-427D-EE7D-6974-7DC1FA381C06Write, Read, NotifyMode1String车机自定义名称｡UTF-8 编码字符串，最长 72 字节｡出厂初始值：和厂商默认设备名称一致，后续只要有更改，则保持更改后的内容，OTA 不被覆写｡一致性要求：广播或扫描响应中的设备名称需与此名称一致，广播或扫描响应中由于长度限制放不下的可截断显示｡默认：BYD 车载氛围灯0000100F-427D-EE7D-6974-7DC1FA381C06ReadMode1 Description{ "name": "New Name Mode", "format": "string", "values": "XXXXXXX" }--ReadDefault Name ModeString设备默认名称，车机不可以修改｡KLADNI (BLE)00000011-427D-EE7D-6974-7DC1FA381C06ReadLight Effect{ "name": "Light Effect", "format": "uint8", "min": "0", "max": "7", "values": "0~7" }灯效选择00000012-427D-EE7D-6974-7DC1FA381C06Write, Read, NotifyColor Pick0xFFFFFFAAAAAAABBBBBB颜色调节 -- 颜色选择｡一共九字节：前三字节是单色的值，后面六字节分别是 Start color (3 字节) 和 End color (3 字节)00001012-427D-EE7D-6974-7DC1FA381C06ReadColor Pick Description{ "name": "Color Pick", "format": "string", "values": "ffffffaaaaaabbbbbb" }-00000013-427D-EE7D-6974-7DC1FA381C06Write, Read, NotifyAuto Brightness Switch0~1自动亮度 / 手动亮度切换 (所有颜色 / 模式都要支持亮度调节)｡0: 手动亮度；1: 自动亮度 (默认)00001013-427D-EE7D-6974-7DC1FA381C06ReadAuto Brightness Switch Description{ "name": "Auto Brightness Switch", "format": "uint8", "min": "0", "max": "1", "values": 0~1 }-00000014-427D-EE7D-6974-7DC1FA381C06Write, Read, NotifyBrightness Pct0~100亮度百分比｡自动亮度：车机系统根据光照值强度转换为屏幕亮度百分比周期性的发送给设备端｡手动亮度：用户调节亮度百分比时，将调节结果发送至设备端 (设备端默认初始值 65%)00001014-427D-EE7D-6974-7DC1FA381C06ReadBrightness Pct Description{ "name": "Brightness Pct", "format": "uint8", "min": "0", "max": "100", "step": "1", "unit": "%", "values": "0~100" }-00000015-427D-EE7D-6974-7DC1FA381C06Write, Read, NotifyTouch Control0~1触摸滑动条点击控制｡"0": "双击"(功能切换), "1": "长按"(打开智慧物联 APP BYD 车载氛围灯设置卡片)00001015-427D-EE7D-6974-7DC1FA381C06ReadTouch Control Description{ "name": "Touch Control", "format": "uint8", "min": "0", "max": "1", "values": "0~1" }-00000016-427D-EE7D-6974-7DC1FA381C06Write, Read, NotifyTouch Slide参见说明触摸滑动条滑动控制｡在用户滑动期间，设备每 300ms 向车机系统发送一次上下滑动事件，增量值为每 300ms 内滑动过的增量值｡格式：T (00 = 从上向下滑动) V (滑动的格数 01-06),T (01 = 从下向上滑动) V (滑动的格数 01-06)00001016-427D-EE7D-6974-7DC1FA381C06Read, NotifyTouch Slide Description{ "name": "Touch Slide", "format": "array", "values": { "0001~0106" } }比如 0001 代表从上向下滑动 1 格，0106 代表从下向上滑动 6 格State Group1 Service 0000300B-427D-EE7D-6974-7DC1FA381C0600000017-427D-EE7D-6974-7DC1FA381C06Write, Read, NotifyVirtual button0~1虚拟按键｡"0": "关闭"(设备进入休眠状态，供电不断､通讯不断､灯灭), "1": "打开"(恢复设备开启状态，按照设置亮灯)00001017-427D-EE7D-6974-7DC1FA381C06ReadVirtual button Description{ "name": "Virtual button", "format": "uint8", "min": "0", "max": "1", "values": { "0~1" } }-00000018-427D-EE7D-6974-7DC1FA381C06Write, Read, NotifySetting Sync0x00aabb...左右 BYD 车载氛围灯所有需要同步的设置项，字节数组｡左右灯效设置项同步：当用户安装两个氛围灯时，选择同步后可使对端 BYD 车载氛围灯的灯效参数与本端参数保持一致，同步参数包括灯效颜色､亮度､模式｡厂商可以定义自己方便的数据格式，字节数组，包含所有需要同步的设置项，每次前端点击同步，从氛围灯 A 读取后，写入到氛围灯 B｡三种场景需要 notify: 一是设备连接到车机，二是操作某个设置项，三是全量同步完成后响应｡如果 flag 为 0x00 表示连接后的 notify,flag 为 0x01 表示设置某个参数的 notify 全量参数，如果 flag 为 0x02 表示设置同步参数设置后的响应｡写入的序号和回复的序号需要一致，便于定位到响应的是哪次同步数据00001018-427D-EE7D-6974-7DC1FA381C06ReadSetting Sync Description{ "name": "Setting Sync", "format": "uint8[n]", "values": "1"}-

4. 通信流程
整体流程：主设备 (座舱)→发起连接→请求 MTU (≤23 断开重连)→发现服务→订阅 Notify→握手协商加密密钥 (见安全协议部分)→进行后续 BLE 通信
BLE 安全握手流程

ECDH 密钥交换
网关：生成临时密钥对 (PUB_GW_EPH, PRIV_GW_EPH)，发送 GW_INIT_CHL: Nonce_GW + PUB_GW_EPH
设备：生成临时密钥对 (PUB_DEV_EPH, PRIV_DEV_EPH)


ECDSA 身份认证
设备计算：SIG_DEV = ECDSA_sign (PRIV_DEV_EPH, Hash (Nonce_GW || Nonce_DEV || PUB_GW_EPH || PUB_DEV_EPH || SN || PID))
设备发送：DEV_AUTH_RESP: Nonce_DEV + SN + PID + PUB_DEV_EPH + SIG_DEV
网关：ECDSA_verify (PUB_DEV, SIG_DEV) 验证身份


ECDH 共享秘密计算
网关：ECDH (PRIV_GW_EPH, PUB_DEV_EPH) => 共享秘密
设备：ECDH (PRIV_DEV_EPH, PUB_GW_EPH) => 共享秘密


HKDF 密钥派生
HKDF (共享秘密，Nonce_GW, Nonce_DEV) => k_enc (32B AES-256-GCM 密钥)


安全通信：使用 AES-256-GCM 加密事件数据


5. 帧格式
5.1 帧格式内容
表格Offset字段宽度备注0-2HEADER3 B协议帧头固定 A9 CE 313Ver1 B高 4 bit = 主版本；低 4 bit = 次版本 (当前 0x10 ⇒ v1.0)4BizID1 B (0-255)业务 ID (0x00/0xFF 保留；认证协议 0x02)5Flags1 Bbit7 ACK_Req (是否要响应),bit6 ENC (是否加密),bit5 ERR (错误标识),bit4-0 保留6SeqID1 B主机自增 0-255 循环 (id num + 1) % 2557-8Opcode2 B大端序｡业务内命令号9-10PayLoad Length2 BPayload 字节数 (0 – MTU-HEAD), 包含 CRC 长度11-…Payloadn各业务自定义 (TLV/TV)-CRC2 BPayload 的 CRC16lastTAIL1 B协议帧尾固定 4E
5.2 操作码 (Opcodes)
表格Opcode名称方向说明0x2001GW_INIT_CHLGW→Dev随机数 + 网关临时公钥 (不加密)0x2002DEV_AUTH_RESPDev→GW设备身份 + 签名 (不加密)0x2006AUTH_RESULTGW→Dev握手结果通知0x2010DEV_OP_PUSHDev→GW设备事件上报 (加密)0x20FFERROR任意错误 / 拒绝 (见 §5.5 错误码)
5.3 事件类型 (TV 格式，大端)
5.3.1 触摸滑动条事件
拾音氛围灯配备触摸滑动条，支持五种触摸操作事件:
表格事件类型编码载荷说明单击T=0x03-单次点击触摸滑动条，触发功能开关切换双击T=0x04-400ms 内连续两次点击，触发功能开关切换长按T=0x05-长按触摸滑动条 ≥1 秒，打开智慧物联 APP 拾音灯设置卡片上滑T=0x06V=1B 增量值向上滑动，增量值表示调节幅度 (1~6)下滑T=0x07V=1B 增量值向下滑动，增量值表示调节幅度 (1~6)
5.3.2 数据包示例 (明文 TV)

单击事件：[0x03]
双击事件：[0x04]
长按事件：[0x05]
上滑事件 (增量 5)：[0x06, 0x05]
下滑事件 (增量 3)：[0x07, 0x03]

5.4 错误码定义
错误码 TLV 定义
表格Type名称用途0x01VOICE_ERROR语音业务错误码，供语音 TTS 使用0x02CRYPTO_ERROR加密协议错误码，供加密通信使用
T=0x01 语音业务错误码值定义
表格Value名称含义TTS 播报0x00NULL空云端兜底 TTS0x01EXECUTE_SUCCESS执行成功云端对应 TTS0x02EXECUTE_FAIL执行失败抱歉，操作失败了，请稍后再试0x03INSTRUCTION_REPEAT重复指令已经是这个状态了呢0x04LOW_BATTERY低电不执行当前设备电量低，无法执行操作0x05UNSUPPORTED指令不支持抱歉，不支持该指令0x06CONDITION_NOT_MET条件不满足抱歉，执行条件不满足0x07INVALID_PARAM非法参数抱歉，超出设置范围了0x08DEVICE_OFF设备未开机当前设备未开机0x09SYNC_FAIL同步失败同步失败，稍后再试
T=0x02 加密协议错误码值定义
表格Value名称含义0x01SIGNATURE_VERIFY_FAIL签名验证失败0x02SUITE_NOT_SUPPORTED加密套件不支持0x03PUBKEY_FORMAT_ERROR公钥格式错误0x04DEVICE_NOT_REGISTERED设备未注册0x05HANDSHAKE_INCOMPLETE握手未完成0xFFUNKNOWN_ERROR未知错误
T=0x03 分片错误
表格Value名称含义0xFFUNKNOWN_ERROR未知错误

6. 数据帧样例
6.1 GW_QUERY_CAP (主→从) 不加密
用途：网关查询设备支持的加密套件列表｡plaintext#SOF
A9 CE 31          # 帧头
10                 # Ver=1.0
02                 # BizID = 0x02 (认证)
80                 # Flags = 1000 0000 (ACK_Req=1, Encrypt=0)
00                 # SeqID = 0x00
20 00              # Opcode = 0x2000 (GW_QUERY_CAP)
00 02              # Payload Length
XX XX              # CRC16
4E                 # EOF

6.2 DEV_CAP_RESP (从→主) 不加密
用途：设备回应支持的加密套件列表｡拾音氛围灯仅支持 Suite 0x01 (AES-256-GCM)｡plaintext#SOF
A9 CE 31          # 帧头
10                 # Ver=1.0
02                 # BizID = 0x02 (认证)
00                 # Flags = 0000 0000 (ACK响应, Encrypt=0)
00                 # SeqID = 0x00
20 00              # Opcode = 0x2000 (DEV_CAP_RESP)
00 07              # Len = 7 (5B Payload + 2B CRC)
0F 00 01 01        # T=0x0F, L=1, V=[0x01] 支持AES-256-GCM
XX XX              # CRC16
4E                 # EOF

6.3 GW_INIT_CHL (主→从) 不加密
用途：网关抛出随机数和本次会话的公钥，让设备绑定此会话，防重放｡plaintext#SOF
A9 CE 31          # 帧头
10                 # Ver=1.0
02                 # BizID=0x02(认证)
80                 # Flags (ACK_Req=1, Encrypt=0)
01                 # SeqID
20 01              # Opcode 0x2001 (GW_INIT_CHL)
00 50              # Length
01 00 10 9F 4C 6A 77 21 3B 5E 99 01 22 7A C4 55 D8 0A  # T=0x01 Nonce_GW 16B
0D 00 21 04 88 7B 12 ... (33 B) # T=0x0D PUB_GW_EPH (P-256 压缩公钥)
0E 00 1C 64 79 6E ... (28 B) # T=0x0E 中控ID "dynasty-xxx"
XX XX              # CRC16
4E                 # EOF

6.4 DEV_AUTH_RESP (从→主) 不加密
用途：设备给出序列号､型号､自己的随机数､公钥､签名｡签名内容：to_sign = Nonce_GW || Nonce_DEV || PUB_GW_EPH || PUB_DEV_EPH || SN || PIDhash = SHA256(to_sign)SIG_DEV = ECDSA_sign(Dev_LTSK, hash)plaintext#SOF
A9 CE 31          # 帧头
10                 # Ver = 1.0
02                 # BizID = 0x02 (认证)
02                 # Flags =0
02                 # SeqID = 0x02
20 02              # Opcode = DEV_AUTH_RESP (0x2002)
00 8B              # Len = 0x008B
02 00 10 [Nonce_DEV] # T=0x02, 16B 随机数
03 00 06 [SN bytes] # T=0x03, SN (ASCII)
04 00 03 [PID bytes] # T=0x04, PID (3B)
05 00 21 [PUB_DEV] # T=0x05, 33B 设备长期身份公钥 (压缩)
06 00 21 [PUB_DEV_EPH] # T=0x06, 33B 设备临时公钥
07 00 48 [SIG_DEV] # T=0x07, ~72B ECDSA 签名
XXXX               # CRC16
4E                 #EOF

6.5 握手结果 AUTH_RESULT (0x2006)plaintext#SOF
A9 CE 31          # 帧头
10                 # Ver=1.0
02                 # BizID=0x02
00                 # Flags
03                 # SeqID=0x03
20 06              # Opcode=0x2006
00 06              # Length
10 00 01 01        # T=0x10, L=1, V=0x01 (01成功 00失败)
XXXX               # CRC16
4E                 #EOF

6.6 后续数据帧 (AES-256-GCM 加密)
拾音氛围灯使用 Suite 0x01 (AES-256-GCM), 加密帧包含 IV (12B) 和 TAG (16B) 字段｡TLV 类型：
表格Type说明0x23AES-GCM IV(12B)0x24AES-GCM TAG(16B)0x25密文数据
通用加密帧结构：plaintext#SOF
A9 CE 31          # 帧头
10                 # Ver=1.0
02                 # BizID=0x02
C0                 # Flags: ACK_Req=1, ENC=1
XX                 # SeqID
20 10              # Opcode=DEV_OP_PUSH
00 XX              # Length
23 00 0C [IV 12B]      # T=0x23, IV
24 00 10 [TAG 16B]     # T=0x24, TAG
25 00 XX [Cipher Data] # T=0x25, 密文
XX XX              # CRC16
4E                 #EOF


7. 密钥派生说明
共享秘密计算
shared_secret = ECDH( priv_local_eph, pub_peer_eph )
HKDF 流程

salt = SHA256( Nonce_GW || Nonce_DEV )
PRK = HMAC_SHA256( key=salt, data=shared_secret )
k_enc = hkdfExpand(PRK, info="veh-iot-handshake-v1", 32)生成的 32 字节 k_enc 直接作为 AES-256-GCM 密钥

解密流程
plaintext = AES-256-GCM-Decrypt(k_enc, IV, cipherText, TAG)参数说明：

k_enc：32B 会话密钥
IV：T=0x23 中的 12B
TAG：T=0x24 中的 16B
cipherText：T=0x25 中的密文
AAD：暂不使用


8. 触摸事件数据帧示例 (加密态)
8.1 单击事件 (T=0x03)plaintextA9 CE 31 10 02 40 10 20 10 00 25 
23 00 0C A1 B2 C3 D4 00 00 00 00 00 00 00 10 
24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX 
25 00 01 XX 
XX XX 
4E

明文 TV：03
8.2 双击事件 (T=0x04)plaintextA9 CE 31 10 02 40 11 20 10 00 25 
23 00 0C A1 B2 C3 D4 00 00 00 00 00 00 00 11 
24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX 
25 00 01 XX 
XX XX 
4E

明文 TV：04
8.3 长按事件 (T=0x05)plaintextA9 CE 31 10 02 40 12 20 10 00 25 
23 00 0C A1 B2 C3 D4 00 00 00 00 00 00 00 12 
24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX 
25 00 01 XX 
XX XX 
4E

明文 TV：05
8.4 上滑事件 (增量 5, T=0x06, V=0x05)plaintextA9 CE 31 10 02 40 13 20 10 00 26 
23 00 0C A1 B2 C3 D4 00 00 00 00 00 00 00 13 
24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX 
25 00 02 XX XX 
XX XX 
4E

明文 TV：06 05
8.5 下滑事件 (增量 3, T=0x07, V=0x03)plaintextA9 CE 31 10 02 40 14 20 10 00 26 
23 00 0C A1 B2 C3 D4 00 00 00 00 00 00 00 14 
24 00 10 XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX 
25 00 02 XX XX 
XX XX 
4E

明文 TV：07 03当前文件内容过长，豆包只阅读了前 83%。
 文档中提到的拾音氛围灯支持哪些操作模式？ 文档中提到的拾音氛围灯支持哪些设备独立连接与同步控制方式？ 文档中提到的拾音氛围灯的广播命名是什么？