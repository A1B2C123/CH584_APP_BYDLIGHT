# BYD 拾音氛围灯 工具集

## 目录结构

```
tools/
├── README.md                         ← 本文件
├── test_tools/                       ← 加密测试 + 联调工具
│   ├── ble_crypto_test.py            ★ 车机模拟脚本（PC 直连 BLE）
│   ├── touch_crypto_test_tool.html   ★ 网页版加密测试工具（手动粘贴 hex）
│   ├── touch_crypto_test_tool.py       桌面版加密工具（Python GUI，已废弃）
│   └── protocol_handover.html        ★ 联调手册（发给车机团队）
├── frame_generator/                  ← 旧测试用，保留参考
│   ├── generate_correct_frames.py
│   └── generate_test_frames.py
└── utils/                            ← 辅助脚本
    ├── build_check.ps1
    └── crypto_vector_test.ps1
```

---

## test_tools/ — 加密测试

### ★ ble_crypto_test.py（推荐）

**用途**：PC 模拟车机，通过 BLE 直连 CH584 设备，完成 ECDH 握手 + ECDSA 签名验证 + 加密通信。

**依赖**：`pip install cryptography bleak`

**用法**：直接运行
```
python ble_crypto_test.py
```

**流程**：
1. BLE 扫描 "Car ambient light"
2. 连接 (MTU 508)
3. GW_INIT_CHL → 设备
4. DEV_AUTH_RESP ← 设备
5. ECDSA 签名验证
6. ECDH + HKDF 派生 k_enc
7. AUTH_RESULT → 设备
8. 持续监听加密触摸事件

**验证状态**：✅ 已通过（连续 3 轮，无断电）

---

### ★ touch_crypto_test_tool.html（网页版）

**用途**：浏览器端加解密工具。配合 nRF Connect 使用，粘贴 hex 数据解析帧结构、验证 CRC、解密明文。

**用法**：双击在浏览器中打开。

**功能标签**：
- 🤝 握手：生成 GW_INIT_CHL、解析 DEV_AUTH_RESP、ECDH+HKDF 派生密钥
- 📥 解密：解析设备发来的加密帧，解密触摸事件
- 📤 加密：构造加密帧发送给设备
- 📖 协议：完整协议规范文档

**验证状态**：✅ 帧结构、CRC、TLV 类型均与固件一致

---

### ★ protocol_handover.html（联调手册）

**用途**：发给车机团队的协议参考文档。

**内容**：
- BLE 通信参数 (UUID、MTU)
- A9CE31 帧结构 (完整字段表)
- TLV 类型定义 (握手 + 数据)
- 握手流程 (表格化时序图)
- 加密算法参数 (ECDH/ECDSA/HKDF/AES-GCM)
- HKDF 派生步骤
- ECDSA 签名消息拼接顺序
- 触摸事件 TV Payload 格式
- GW_INIT_CHL / DEV_AUTH_RESP 帧示例
- Python/Kotlin/Swift 参考代码

---

### touch_crypto_test_tool.py（桌面版，已废弃）

**用途**：Python tkinter GUI 版本。与网页版功能相同，但因缺少蓝牙直连能力，已不再维护。

**状态**：⛔ 使用网页版 `touch_crypto_test_tool.html` 替代。

---

## frame_generator/ — 帧生成器（旧测试用）

旧版测试脚本，用于生成验证帧 hex。保留供参考，不再使用。

---

## utils/ — 辅助脚本

| 文件 | 用途 |
|------|------|
| `build_check.ps1` | 编译验证脚本 |
| `crypto_vector_test.ps1` | 加密向量测试 |
