# ble 通用加密部分协议

## 文件变更履历

| 序号 | 版本号 | 修改内容 | 修改日期 | 编制 | 审核 | 批准 |
|------|--------|----------|----------|------|------|------|
| 1 | A/0 | 首次发布 | 2025/11/17 | FENG PENG |  | — |

## 背景

随看业务需求发展，要求某些IOT设备跟设备Ble通信需要加密，主要涉及通过ble发送控制指令，提供可信安全的交互流程，防止第三方仿冒身份等。

## 名词与缩写

| 缩写 | 含义 | 作用 |
|------|------|------|
| HMAC | 基于哈希的消息认证码 | 它一把用于验证消息的性和防实性机的。它把两条消息拼接后用 SHA-256 混合压缩成一个很短小的指纹，这个指纹就是 MAC，存在后台服务器里的那个"指纹比对"，对来用来进是"这是正规注册的公钥"。 |
| pub_hash_reg | 厂方公钥做短摘要 SHA-256，然后截取前 16 字节（128bit） | 用于本次握手鉴权 |
| Nonce_GW / Nonce_DEV | 分别是网关和设备各自生成的随机数（16B） | 用于防重放和保证每次握手都是新鲜的 |
| ECDSA | 椭圆曲线数字签名算法 | 主用利用椭圆曲线密码学（ECC）来实现数字签名。数字签名类似手写签名+盖章的"手写签名+盖章"，用来向对方证明"我就是我，公钥对应的私钥持有者"。 |
| ECDH | 椭圆曲线 Diffie-Hellman（P-256） | 让通信双方各自用自己的临时椭圆曲线私钥时，计算出同一个"共享秘密"（shared secret），而且中间人无法得知。 |
| PUB_DEV_EPH | 设备临时公钥 | 用于本次会话加密 |
| PUB_GW_EPH | 网关临时公钥 | 用于本次会话验证 |
| HKDF | 基于 HMAC 的密钥派生函数（SHA-256） | 从 HMAC 里"拉出"多达 16 个AES-GCM 密钥 |
| k_enc (Encryption Key) | HKDF 派生的 16 字节 AES-GCM 密钥 | 用于对 WI-FI JSON 配置和后续应用数据加密 |
| AAD | AEAD 的附加认证数据 | 把协议中的"SN、PID、序列号"等"明文头"当作 AAD，GCM 会把它们也纳入防篡改计算，防止头被改掉 |
| IV | 初始向量（12B，salt + counter） | AES-GCM 的 12 字节随机量，用于保证每次加密都不重复，用于消息密文不重复 |
| AES-GCM | 高级加密标准-伽罗瓦计数器模式 | 提供加密（防窃听）同时能检测完整性（防篡改），它本质上是 AES 算法在 GCM 模式行 |
| SN/PID | 序列号/产品型号 |  |

## 目标与范围

前期主要搭配满足一些基础加密通信等的第三方厂商。

## 设备 服务与特性定义表

说明：带Notify特性的属性需要自带 标准的CCCD客户端配置属性（00002902-0000-1000-8000-00805F9B34FB）

### 公共部分

| Service | UUID | Permissions | Charistic | Charistic Value |
|---------|------|-------------|-----------|------------------|
| Device Information Service 0x180A | 0x2A28 | Read | Software Version | "string" |
|  | 0x2A29 | Read | Manufacturer String | "string" |
|  | 0x2A25 | Read | Serial Number | "string" |
|  | 0x2A24 | Read | Model Number | "string" |
|  | 0x2A27 | Read | Hardware Version | "string" |
|  | 0x2A26 | Read | Firmware Version | "string" |
| Battery Service 0x180F | 0x2A19 | Read,Notify | Battery Level | int |
| Event Service 0003000E-427D-EEDF-6974-7DC1FA381C06 | 00000021-427D-EEDF-6974-7DC1FA381C06 | write,write no response | Request1 |  |
|  | 00000021-427D-EEDF-6974-7DC1FA381C06 | read | Request1 Description | {"name": "Request", "format": "string", "values": {}} |
|  | 00000022-427D-EEDF-6974-7DC1FA381C06 | read, notify | Response1 | 0~4 |
|  | 00000022-427D-EEDF-6974-7DC1FA381C06 | read | Response1 Description | {"name": "Response", "format": "string", "values": {}} |
| Mode Group1 Service 0003000E-427D-EEDF-6974-7DC1FA381C06 | 00000001-427D-EEDF-6974-7DC1FA381C06 | write,read,notify | Model | String |
|  | 00001000-427D-EEDF-6974-7DC1FA381C06 | read | Model1 Description | {"name": "New Name Mode", "format": "string", "values": "xxxxxxxxxx"} |
|  | 00000002-427D-EEDF-6974-7DC1FA381C06 | read | Model2 | String |
|  | 00030002-427D-EEDF-6974-7DC1FA381C06 | read | Model2 Description | {"name": "Default Name Mode", "format": "string", "values": "xxxxxxxxxx"} |

网关通过特性1 向设备写数据，设备通过特性2 进行notify 响应

## 通信流程

主设备（空调）→发起连接→主动请求mtu（512）→发现服务→订阅Notify→ 握手生成AES密钥→进行后续Ble通信

## 帧格式内容

| Offset | 字段 | 宽度 | 备注 |
|--------|------|------|------|
| 0-2 | HEADER A9 CE 31 | 3 B | 协议帧头固定 A9 CE 31 |
| 3 | Ver | 1 B | 高4位=主版本；低4位=次版本 0x10=v1.0 |
| 4 | BizID | 1 B (0~255) | 业务来源，固定用0x02（认证）；（加密）！ |
| 5 | Flags | 1 B | bit0 ACK_Req（是否要响应） bit1 ENC（是否加密） bit4-7 保留 |
| 6 | SeqID | 1 B | 主机端0~255循环（id num + 1） |
| 7-8 | Opcode | 2 B | 大端序，业务命令码 |
| 9-10 | Payload Length | 2 B | Payload 字节数（0~MTU-HEAD） |
| 11— | Payload | n 字节定义 | 各业务自定义（TLV/TV） |
| last | TAIL 4E | 1 B | 协议尾部固定 4E |

### 代码块

```
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID 0x02（认证）
4  09              # Flags: 1000 1000（ACK_Req=1,Encrypt=0）
5  01              # SeqID = 0x01（num + 1） % 255
6  20 01           # Opcode 0x2001
7  00 46           # Len 0x0046 (70 B TLV，包含CRC长度)
```

## 操作码

| Opcode | 名称 | 方向 | 作用 |
|--------|------|------|------|
| 0x2001 | GW_INIT_CHL | GW→Dev | 随机数+网关临时公钥 |
| 0x2002 | DEV_AUTH_RESP | Dev→GW | 设备身份+签名 |
| 0x2006 | AUTH_RESULT | GW→Dev | 握手结果 |
| 0x2010 | SEND_DATA | GW→Dev | 业务发送加密数据帧 |
| 0x3001 | FRAG_ACK | Dev→GW | 收到整帧的确认 |
| 0x20FF | ERROR | 任意 | 错误/应答 |

## 加密规范

- **曲线：** NIST P-256，又名 secp256r1
- **域参数：** 标准 NIST/SECG 定义（各平台一般内置）
- **算法：** ASN.1 DER 编码

- **密钥交换：** ECDH(P-256)
- **数字签名：** ECDSA(P-256, SHA-256)
- **密钥派生：** HKDF(HMAC-SHA256) (RFC 5869)
- **对称加密：** AES-256-GCM (no padding)

**网站验证：可以使用这个网站验证**
https://2cm.us/1oC8x

SignVerify2.py

## 整体流程

### 流程图描述

1. **GW 发送随机数+临时公钥**
   - 网关生成Nonce_GW(16B)
   - 生成临时公钥（PUB_GW_EPH）

2. **设备身份+签名**
   - 设备返回：Nonce_DEV, PUB_DEV_EPH, SN, PID, ECDH共享密钥
   - 设备计算：ECDH计算共享密钥 → HKDF派生密钥

3. **握手结果确认**
   - GW验证签名，发送AUTH_RESULT

4. **后续数据帧加密通信**
   - 使用AES-GCM加密数据
   - k_enc用于加密业务数据

## 错误码 TLV 定义

### Type 定义

| Type | 名称 | 长度 | 用途 |
|------|------|------|------|
| 0x01 | VOICE_ERROR | 1B | 语音业务错误码,供语音TTS使用 |
| 0x02 | CRYPTO_ERROR | 1B | 加密协议错误码,供加密通信使用 |

### T=0x01 语音业务错误码值定义

| Value | 名称 | 含义 | TTS提醒 |
|-------|------|------|---------|
| 0x00 | NULL | 空 | 无播报给TTS |
| 0x01 | EXECUTE_SUCCESS | 执行成功 | 无播报给TTS |
| 0x02 | EXECUTE_FAIL | 执行失败 | 抱歉，操作失败了，请稍后再试 |
| 0x03 | INSTRUCTION_REPEAT | 重复指令 | 已经是这个状态了哟 |
| 0x04 | LOW_BATTERY | 低电量无法执行 | 当前设备电量低，无法执行操作 |
| 0x05 | UNSUPPORTED | 指令不支持 | 抱歉，还不支持该指令 |
| 0x06 | CONDITION_NOT_MET | 条件不满足 | 抱歉，当前条件不满足 |
| 0x07 | INVALID_PARAM | 非法参数 | 抱歉，你是不是说错了？ |
| 0x08 | — | 设备未开机 | 当前设备未开机 |

### T=0x02 加密协议错误码值定义

| Value | 名称 | 含义 |
|-------|------|------|
| 0x01 | SIGNATURE_VERIFY_FAIL | 签名验证失败 |
| 0x02 | SUITE_NOT_SUPPORTED | 加密套件不支持 |
| 0x03 | PUBKEY_FORMAT_ERROR | 公钥格式错误 |
| 0x04 | DEVICE_NOT_REGISTERED | 设备未注册 |
| 0x05 | HANDSHARE_INCOMPLETE | 握手未完成 |
| 0xFF | UNKNOWN_ERROR | 未知错误 |

### T=0x03 分片错误

| Value | 名称 | 含义 |
|-------|------|
| 0xFF | UNKNOWN_ERROR | 未知错误 |

## 握手帧详解

### ① GW_INIT_CHL（主→从）不加密

用途：网关抛出随机数和本次会话的公钥，让设备绑定此会话，防重放。

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02（认证）
4  09              # Flags: 1000 1000（ACK_Req=1,Encrypt=0）
5  01              # SeqID = 0x01（num + 1） % 255
6  20 01           # Opcode 0x2001
7  00 46           # Len 0x0046（70 B TLV，包含CRC长度）
8  01 08 16 9F 4C 6A 77 21 3B 5E 99 01 22 7A C4 55 DH 8A # T=0x01（16）(L)
9                 Nonce_GW (16B)
10 09 00 21 82 6B 72 12 ...（33 B） # 0x04(T)(00 21)(L) PUB_GW_EPH(V)：ECDSA,网
关本次临时公钥 压缩格式33字节（含04头）
11 0b 00 21 82 6B 72 12 ...（长尾不写完） # 0x0b(T)(00 21)(L) PUB_GW_EPH(V)：中控台
（包括型号和序列号等字符串，长度不是固定）
定） 不要 dynasty-H6EYqhZJk4Co6WfV2rZ1JaA
或者 dunizy-H6EYqhZJk4Co6WfV2rZ1JaA
12
13
14 53 1A          # CRC16
15  4E             # EOF
```

### ② DEV_AUTH_RESP（从→主）不加密

用途：设备抛出：序列号、型号、自己的随机数、公钥，签名（签名覆盖双方 nonce + 身份）。

**签名内容（设备侧）：**

```
to_sign = Nonce_GW ‖ Nonce_DEV ‖ PUB_GW_EPH ‖ PUB_DEV_EPH ‖ SN ‖ PID
hashData = SHA256(to_sign)
SIG_DEV = ECDSA_sign(hashData, Priv_Dev_EPH)
```

注：

- **Nonce_GW：** 网关在 GW_INIT_CHL 中发的，16B。
- **PUB_GW_EPH：** 网关临时公钥。
- **PUB_DEV_EPH：** 设备临时公钥。

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02（认证）
4  20              # Flags = 0 无需ACK，无加密
5  00              # SeqID = 0x00
6  20 02           # Opcode = DEV_AUTH_RESP（0x2002）
7  00 B5           # Len = 0x00B5，包含CRC长度
8  02 00 10 (Nonce_DEV)  # T=0x02, 16B 随机数
9  03 00 06 [SN (ASCII)]  # T=0x03, SN（ASCII）
10 04 00 03 [PID (3B)]    # T=0x04, PID（3B）
11 05-00 21+PUB_GW_EPH——— # 05-00-21 压缩网关临时公钥，长度=33B
12 06-00 21+PUB_DEV_EPH—— # 06-00-21 压缩设备临时公钥，长度=33B
13 07 00 40 [SIG_DEV]    # 07-00 40：64B ECDSA签名
14 08-00 16+PUB_GW_REG—— # 08-00 16B 压缩的注册公钥摘要，仅前期调试用，后期可
以不使用
15
16 53 1A          # CRC16
17  4E             # EOF
```

### ③ 握手结果 AUTH_RESULT（主→从）不加密

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02（认证）
4  00              # Flags = 0（无需ACK，无加密）
5  03              # SeqID = 0x03
6  20 06           # Opcode = 0x2006（AUTH_RESULT）
7  00 05           # Len = 0x0005（含CRC）
8  10 00 01 00     # T=0x10, V=0x00（01=成功 00失败）
9  XX XX           # CRC16
10 4E              # EOF
```

### ④ 后续数据帧

后续双方用普通业务帧就把 Flags 的 Encrypt=1 并对载荷 TLV 做 AES-GCM 封装，待定。

**举例 Switch1 设置为 1（开）**

以"网关向设备的 Switch1 特性写入一条内容为01的加密指令"为例（只展示结构，不严格按字节数对齐）：

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02
4  28              # Flags: 1010 1000（ACK_Req=1, ENC=1）
5  03              # SeqID = 0x03
6  20 10           # Opcode = 0x2010（ENC_SWITCH_PAYLOAD）
7  00 23           # Len = 0x0023（示例：8x2 TLV 共 35B）
8
9  23 00 0C 01 02 03 04 05 06 07 08 09 0A 0B
10  # T=0x23, L=0x000C, IV = 12B 随机数（BASLSS密钥）
11
12  24 11 22 33 44 55 66 77 88 99 AA BB CC DD EE FF 00
13  # T=0x24, L=0x0010, Tag = 16B GCM Tag（标签）
14
15  25 00 18 [Cipher Data 24B]
16  # T=0x25, L=0x0018, cipher = 0x5A
17  # 16B (示例：对明文 T=0x01 加密后的密文)
18
19  XX XX           # CRC16（对照值）
20  4E              # EOF
```

### ⑤ 错误帧示例：签名验证失败（0x01）明文

**仅语音错误**

```
01 00 01 XX    # T=0x01, L=0x0001, V=语音错误码
```

**仅加密错误**

```
02 00 01 XX    # T=0x02, L=0x0001, V=加密错误码
```

**同时返回两种错误**

```
01 00 01 XX    # T=0x01, L=0x0001, V=语音错误码
02 00 01 XX    # T=0x02, L=0x0001, V=加密错误码
```

### 完整错误帧示例

**示例1：语音错误-重复指令**

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02
4  20              # Flags = 0
5  01              # SeqID = 0x01
6  20 FF           # Opcode = ERROR（0x20FF）
7  00 06           # Len = 6（含CRC）
8
9  01 00 01 03     # T=0x01(语音), L=1, V=0x03(重复指令)
10
11  XX XX          # CRC16
12  4E             # EOF
```

**示例2：加密错误-签名验证失败**

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02（认证）
4  20              # Flags = 0
5  02              # SeqID = 0x02
6  20 FF           # Opcode = ERROR
7  00 06           # Len = 6
8
9  02 00 01 01     # T=0x02(加密), L=1, V=0x01(签名验证失败)
10
11  XX XX          # CRC16
12  4E             # EOF
```

**示例3：复合错误-同时返回语音和加密错误**

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02
4  20              # Flags: ERR=1
5  03              # SeqID = 0x03
6  20 FF           # Opcode = ERROR
7  00 0A           # Len = 0x000A
8
9  01 00 01 02     # T=0x01, L=0x0001, V=0x02（执行失败）
10 02 00 01 01     # T=0x02, L=0x0001, V=0x01（签名验证失败）
11
12  XX XX          # CRC16（对照值）
13  4E             # EOF（帧结束固定）
```

### 解析规则

1. 解析 Payload 中的 TLV 列表
2. 遇到 T=0x01 → 提取语音错误码，用于 TTS 播报
3. 遇到 T=0x02 → 提取加密错误码，用于加密流程处理
4. 两种 Tag 可同时存在，也可单独存在
5. 未识别的 Type 跳过（根据 L 跳过对应字节）

**代码块示例（解析）：**

```
1  A9 CE 31        # SOF（帧起始固定）
2  10              # Ver 1.0（协议版本）
3  02              # BizID = 0x02（认证业务）
4  20              # Flags = 0 0010 0000（错误帧）
5  03              # SeqID = 0x03（序列号，与前台 SeqID+1）
6  20 FF           # Opcode = ERROR（错误）
7  00 06           # Len = 0x0006（总长度 6 字节，含错误码TLV）
8
9  01 00 01 01     # T=0x01, L=0x0001, V=0x01（错误码T=类型:错误，长度=1）
                     （注：0x01=成功...）
10
11  51 3A          # CRC16（校验码）
12  4E             # EOF（帧结束固定）
```

## 示例（完整代码）

### Kotlin 代码示例

```kotlin
import java.security.*
import java.security.spec.X509EncodedKeySpec
import javax.crypto.KeyAgreement
import javax.crypto.Mac
import javax.crypto.spec.SecretKeySpec
```

## 完整握手流程

### ① GW_INIT_CHL（主→从）不加密

用途：网关抛出随机数和本次会话的公钥，让设备绑定此会话，防重放。

### ② DEV_AUTH_RESP（从→主）不加密

用途：设备抛出：序列号、型号、自己的随机数、公钥，签名（签名覆盖双方 nonce + 身份）。

**签名内容（设备侧）：**

```
to_sign = Nonce_GW ‖ Nonce_DEV ‖ PUB_GW_EPH ‖ PUB_DEV_EPH ‖ SN ‖ PID
hashData = SHA256(to_sign)
SIG_DEV = ECDSA_sign(hashData, Priv_Dev_EPH)
```

注：

- **Nonce_GW：** 网关在 GW_INIT_CHL 中发的，16B。
- **PUB_GW_EPH：** 网关临时公钥。
- **PUB_DEV_EPH：** 设备临时公钥。

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02（认证）
4  20              # Flags = 0 无需ACK，无加密
5  00              # SeqID = 0x00
6  20 02           # Opcode = DEV_AUTH_RESP（0x2002）
7  00 B5           # Len = 0x00B5，包含CRC长度
8  02 00 10 (Nonce_DEV)  # T=0x02, 16B 随机数
9  03 00 06 [SN (ASCII)]  # T=0x03, SN（ASCII）
10 04 00 03 [PID (3B)]    # T=0x04, PID（3B）
11 05-00 21+PUB_GW_EPH——— # 05-00-21 压缩网关临时公钥，长度=33B
12 06-00 21+PUB_DEV_EPH—— # 06-00-21 压缩设备临时公钥，长度=33B
13 07 00 40 [SIG_DEV]    # 07-00 40：64B ECDSA签名
14 08-00 16+PUB_GW_REG—— # 08-00 16B 压缩的注册公钥摘要，仅前期调试用，后期可以不使用
15
16 53 1A          # CRC16
17  4E             # EOF
```

### ③ 握手结果 AUTH_RESULT（主→从）不加密

```
代码块
1  A9 CE 31        # SOF
2  10              # Ver 1.0
3  02              # BizID = 0x02（认证）
4  00              # Flags = 0（无需ACK，无加密）
5  03              # SeqID = 0x03
6  20 06           # Opcode = 0x2006（AUTH_RESULT）
7  00 05           # Len = 0x0005（含CRC）
8  10 00 01 00     # T=0x10, V=0x00（01=成功 00失败）
9  XX XX           # CRC16
10 4E              # EOF
```

## Kotlin 完整参考代码

### ECDH 密钥交换 + HKDF 派生

```kotlin
// 生成 P-256 临时密钥对，用于本次会话 ECDH
private const val CURVE_NAME = "secp256r1"
@JvmStatic
fun generateEphemeralKeyPair(): KeyPair {
    val kpg = KeyPairGenerator.getInstance("EC")
    kpg.initialize(ECGenParameterSpec(CURVE_NAME), SecureRandom())
    return kpg.generateKeyPair()
}

// 解压缩 P-256 公钥：0x04 + X(32B) + Y(32B)
@JvmStatic
fun uncompressPublicKey(pub: ECPublicKey): ByteArray {
    val x = pub.w.affineX.toByteArray().stripTo32()
    val y = pub.w.affineY.toByteArray().stripTo32()
    return byteArrayOf(0x04) + x + y
}

// 压缩 P-256 公钥：0x02/0x03 + X(32B)
@JvmStatic
fun compressPublicKey(pub: ECPublicKey): ByteArray {
    val x = pub.w.affineX.toByteArray().stripTo32()
    val y = pub.w.affineY.toByteArray().stripTo32()
    val prefix = if (y.testBit(0)) 0x03.toByte() else 0x02.toByte()
    return byteArrayOf(prefix) + x
}

private fun prepareEphemeral() {
    gwKeyPair = SecureCrypto.generateEphemeralKeyPair()
    nonceGw = randomBytes(16)
    val pub = gwKeyPair.public as java.security.interfaces.ECPublicKey
    pubGwEphUncompressed = SecureCrypto.uncompressPublicKey(pub)
    pubGwEphCompressed = SecureCrypto.compressPublicKey(pub)
}
```

### ECDH 共享密钥计算

```kotlin
// 计算 ECDH 共享密钥
fun calculateSharedSecret(
    localPriv: PrivateKey,
    peerPubEncoded: ByteArray
): ByteArray {
    // 将对方公钥包装成 PublicKey
    val keyFactory = KeyFactory.getInstance("EC")
    val pubSpec = X509EncodedKeySpec(peerPubEncoded)
    val peerPub = keyFactory.generatePublic(pubSpec)
    // ECDH 协议
    val ka = KeyAgreement.getInstance("ECDH")
    ka.init(localPriv)
    ka.doPhase(peerPub, true)
    return ka.generateSecret() // 原始 shared_secret
}
```

### HKDF 密钥派生

```kotlin
// HKDF-Extract(salt, ikm)
fun hkdfExtract(salt: ByteArray, ikm: ByteArray): ByteArray {
    val mac = Mac.getInstance("HmacSHA256")
    mac.init(SecretKeySpec(salt, "HmacSHA256"))
    return mac.doFinal(ikm)
}

// HKDF-Expand(PRK, info, L)
// 当 L=32 时，只需要一次 HmacSHA256
fun hkdfExpand(prk: ByteArray, info: ByteArray, outputLength: Int): ByteArray {
    require(outputLength <= 255) { "输出长度不能超过 255" }
    val mac = Mac.getInstance("HmacSHA256")
    mac.init(SecretKeySpec(prk, "HmacSHA256"))
    // T(1) = HMAC-Hash(PRK, info || 0x01)
    mac.update(info)
    mac.update(1.toByte())
    val okm = mac.doFinal()
    return okm.copyOf(outputLength)
}

// 从握手密料里派生 AES-GCM 256 密钥
fun deriveAesKey(
    localPriv: PrivateKey,
    peerPubEncoded: ByteArray,
    nonceGw: ByteArray,
    nonceDev: ByteArray
): ByteArray {
    // 第 1 步：ECDH 计算共享密钥
    val shared = calculateSharedSecret(localPriv, peerPubEncoded)
    // 第 2 步：生成 salt = SHA256(nonceGw || nonceDev)
    val digest = MessageDigest.getInstance("SHA-256")
    digest.update(nonceGw)
    digest.update(nonceDev)
    val salt = digest.digest()
    // 第 3 步：HKDF-extract
    val prk = hkdfExtract(salt, shared)
    // 第 4 步：HKDF-expand，info = "veh-iot-handshake-v1"
    val info = "veh-iot-handshake-v1".toByteArray(Charsets.UTF_8)
    val okm = hkdfExpand(prk, info, 32) // 32 字节（256 位）
    // okm（32 B）就是我们要的 AES-GCM 256 密钥
    return okm
}
```

### AES-GCM 加密/解密

```kotlin
import javax.crypto.Cipher
import javax.crypto.SecretKey
import javax.crypto.spec.GCMParameterSpec

// 函数封装：
// @param key: SecretKey（32B AES 密钥，握手后去得到）
// @param iv: ByteArray（12B，经包装好并同时对等端）
// @param aad: ByteArray（协议头、SN/PID 等，可选但建议有）
// @param plaintext: ByteArray（需要加密的 Wi-Fi JSON 配置等）
fun aeadEncrypt(key: SecretKey, iv: ByteArray, aad: ByteArray, plaintext: ByteArray):
    Pair<ByteArray, ByteArray> {
    // GCM Tag 长度 = 128 bit = 16 字节
    val gcmSpec = GCMParameterSpec(128, iv)
    val cipher = Cipher.getInstance("AES/GCM/NoPadding")
    cipher.init(Cipher.ENCRYPT_MODE, key, gcmSpec)
    cipher.updateAAD(aad)
    // 执行加密，得到密文 + Tag 合并输出
    val cipherAndTag = cipher.doFinal(plaintext)
    // 分离密文和 Tag
    val cipherText = cipherAndTag.copyOfRange(0, cipherAndTag.size - 16)
    val tag = cipherAndTag.copyOfRange(cipherAndTag.size - 16, cipherAndTag.size)
    return cipherText to tag
}

// 2. 解密
fun aeadDecrypt(key: SecretKey, iv: ByteArray, aad: ByteArray, cipherText: ByteArray,
    tag: ByteArray): ByteArray {
    // GCM Tag 长度 = 128 bit = 16 字节
    val gcmSpec = GCMParameterSpec(128, iv)
    val cipher = Cipher.getInstance("AES/GCM/NoPadding")
    cipher.init(Cipher.DECRYPT_MODE, key, gcmSpec)
    cipher.updateAAD(aad)
    // 合并密文 + Tag，完整 AEAD 输入
    val input = cipherText + tag
    // 如果 Tag 被修改，这里会抛出 AEADBadTagException
    return cipher.doFinal(input)
}

// 测试验证
val (cipherText, tag) = aeadEncrypt(key, iv, aad, wifiJson.toByteArray())
val plain = aeadDecrypt(key, iv, aad, cipherText, tag)
val wifiJsonStr = String(plain, Charsets.UTF_8)
println("解密后 Wi-Fi 配置 = $wifiJsonStr")
```

### ECDSA_sign / ECDSA_verify

```kotlin
import java.security.KeyPairGenerator
import java.security.KeyPair
import java.security.Signature
import java.security.spec.ECGenParameterSpec

private const val CURVE_NAME = "secp256r1"
// 生成 P-256 临时密钥对，用于本次会话 ECDH
@JvmStatic
fun generateEphemeralKeyPair(): KeyPair {
    val kpg = KeyPairGenerator.getInstance("EC")
    kpg.initialize(ECGenParameterSpec(CURVE_NAME), SecureRandom())
    return kpg.generateKeyPair()
}

// 解压缩 P-256 公钥：0x04 + X(32B) + Y(32B)
@JvmStatic
fun uncompressPublicKey(pub: ECPublicKey): ByteArray {
    val x = pub.w.affineX.toByteArray().stripTo32()
    val y = pub.w.affineY.toByteArray().stripTo32()
    return byteArrayOf(0x04) + x + y
}

// 压缩 P-256 公钥：0x02/0x03 + X(32B)
@JvmStatic
fun compressPublicKey(pub: ECPublicKey): ByteArray {
    val x = pub.w.affineX.toByteArray().stripTo32()
    val y = pub.w.affineY.toByteArray().stripTo32()
    val prefix = if (y.testBit(0)) 0x03.toByte() else 0x02.toByte()
    return byteArrayOf(prefix) + x
}

// ECDSA 签名函数
// @param data 待签签数据（ByteArray）
// @param privateKey 私钥
// @return 数字签名（ByteArray）
fun ecdsaSign(data: ByteArray, privateKey: java.security.PrivateKey): ByteArray {
    // 使用 P-256 曲线 + ECDSA 算法
    val signature = Signature.getInstance("SHA256withECDSA")
    signature.initSign(privateKey)
    signature.update(data)
    return signature.sign()
}

// ECDSA 验证函数
// @param data 原始数据（ByteArray）
// @param signature 待验证的签名（ByteArray）
// @param publicKey 公钥
// @return 验证结果（true=有效，false=无效）
fun ecdsaVerify(data: ByteArray, signature: ByteArray, publicKey: java.security.PublicKey):
    Boolean {
    val verify = Signature.getInstance("SHA256withECDSA")
    verify.initVerify(publicKey)
    verify.update(data)
    return verify.verify(signature)
}

// main()
fun main() {
    // 1. 生成临时密钥对
    val keyPair = generateEphemeralKeyPair()
    // 2. 要签名的数据
    val message = "Hello ECDSA!".toByteArray()
    // 3. 签名
    val signature = ecdsaSign(message, keyPair.private)
    println("签名结果: ${signature.joinToString(" ") { "%02x".format(it) }}")
    // 4. 验证（应该返回 true）
    val isValid = ecdsaVerify(message, signature, keyPair.public)
    println("验证结果: $isValid")
    // 5. 篡改数据测试（应该返回 false）
    val tamperedMessage = "Hacked Data!".toByteArray()
    val tamperedValid = ecdsaVerify(tamperedMessage, signature, keyPair.public)
    println("篡改后验证: $tamperedValid")
}
```

## CRC

### CRC-16/MODBUS 标准（也称为 CRC-16/IBM）

#### CRC-16 标准参数

| 参数 | 值 | 说明 |
|------|-----|------|
| 多项式（Polynomial） | 0xA001 | 反转多项式，正常表示为 0x8005 |
| 初始值（Init） | 0xFFFF | 全1 初始化 |
| 输入反转（RefIn） | TRUE | 输入数据按位反转 |
| 输出反转（RefOut） | TRUE | 输出结果按位反转 |
| 异或输出（XorOut） | 0x0000 | 无异或输出 |
| 结果顺序 | 低字节在前（MSB, LSB） |  |

#### Kotlin 版本

```kotlin
object Crc16 {
    @JvmStatic
    fun calc(data: ByteArray): ByteArray {
        var crc = 0xFFFF
        for (b in data) {
            crc = crc xor (b.toInt() and 0xFF)
            repeat(8) {
                crc = if ((crc and 0x01) != 0) { (crc ushr 1) xor 0xA001 } else { crc ushr 1 }
            }
        }
        return byteArrayOf((crc and 0xFF).toByte(), (crc shr 8 and 0xFF).toByte())
    }
}
```

#### C 版本

```c
/**
 * CRC-16/MODBUS 标准实现
 * 多项式: 0xA001 (反转)
 * 初始值: 0xFFFF
 * 输入/输出反转: True
 */

#include <stdint.h>
#include <stddef.h>

uint16_t crc16_modbus(const uint8_t *data, size_t length) {
    uint16_t crc = 0xFFFF;

    for (size_t i = 0; i < length; i++) {
        crc ^= data[i];
        for (int j = 0; j < 8; j++) {
            if (crc & 1) {
                crc = (crc >> 1) ^ 0xA001;
            } else {
                crc = crc >> 1;
            }
        }
    }

    return crc;
}

// 获取 CRC16 字节数组（高字节在前）
// @param data 输入数据
// @param length 数据长度
// @param result 输出缓冲区（至少2字节）
void crc16_modbus_bytes(const uint8_t *data, size_t length, uint8_t *result) {
    uint16_t crc = crc16_modbus(data, length);
    result[0] = (crc >> 8) & 0xFF;  // 高字节
    result[1] = crc & 0xFF;         // 低字节
}
```

## 名词解释

### ECDH（椭圆曲线 Diffie-Hellman）

协议中用法：网关和设备各生成一对临时密钥，交换公钥后用 ECDH 得到一个只有它们两人才能算出的共同原始秘密，为后续对物加密打基础。

### HKDF（基于 HMAC 的密钥派生函数）

- **作用：** 从一个高端的"共享秘密"里，安全地"拉出"多个用途不同的对称密钥，互不影响。
- **协议中用法：** 把 ECDH 得到的共享秘密和双方随机数（salt）喂给 HKDF，再指定一个"上个大文标签"（info），就能生出 AES-GCM 加密用的密钥，以及可选的恢复/签名密钥，确保每次握手派生出来的密钥既安全又互不混用。

### SN**（Serial Number）** 设备的出厂序列号，用来唯一标识一台设备。

### PID**（Product ID）** 产品型号编号，帮助后端区分不同款式或功能的设备。

### pub_hash_reg (Registered Public-Key Hash) 出厂时对设备公钥做 SHA-256，然后截取前 16 字节（128bit），存到后端数据库里的那个短哈希，用来快速校验"这真的是已注册的公钥"。

### Nonce_GW / Nonce_DEV 分别是网关和设备各自生成的随机数（16B），用于防重放和保证每次握手都是新鲜的。

### shared_secret ECDH 得到的原始 32B 共享秘密，是后续派生对称密钥的基础。

### HKDF（HMAC-based Key Derivation Function）把 shared_secret 和随机数（salt）喂进去"拉出"一个叫做 k_enc 的密钥），不同用途的密钥会混在一起。

### k_enc (Encryption Key) HKDF 派生的 16 字节 AES-GCM 密钥，用于对 Wi-Fi JSON 配置和后续应用数据加密。

### IV**（Initialization Vector）** AES-GCM 的 12B 随机向量，每次加密必须不重复，用于保证密文不重复。

### TAG (GCM Tag / WIFI_Tag) AES-GCM 的 16B 标认证标签，解密时用它来验证"数据有没有被人篡改过"。

### AAD (Additional Authenticated Data) 可以把协议中的"SN、PID、序列号"等"明文头"当作 AAD，GCM 会把它们也纳入防篡改计算，防止头被改掉。

//todo 第一次连接后，后续是否还需要server端验证
