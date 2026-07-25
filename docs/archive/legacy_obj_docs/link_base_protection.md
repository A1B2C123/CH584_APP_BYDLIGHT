# 镜像分区绑定保护说明

## 1. 问题背景

仅靠 CRC32 和首条 JAL 指令校验，无法防止“镜像内容正确，但写到了错误分区”的问题。

典型错误场景：

- 设备当前运行 B 分区
- OTA 工具误把 `APP_B.bin` 写到 A 分区
- CRC32 通过
- 首条指令检查通过
- 但镜像是按 `0x22000` 链接的，最终在 A 分区运行会失效

## 2. 保护思路

在镜像头中增加 `link_base` 字段，声明“本镜像是按哪个分区地址编译的”。

然后在两个位置做校验：

1. APP 侧：OTA 写入完成后、确认重启前校验
2. IAP 侧：准备跳转到目标分区前再次校验

## 3. 头部布局

当前裸镜像 `.bin.tmp` 布局如下：

```text
0x00~0x07  向量表
0x08~0x0B  fw_size
0x0C~0x0F  crc32
0x10~0x13  magic      = 0x42594441 ("BYDA")
0x14~0x17  link_base  = 0x00004000 或 0x00022000
0x18~0x1B  reserved   = 0
0x1C~...   固件代码
```

CRC32 计算规则：

- `fw_size` 和 `crc32` 字段在计算时按 0 处理
- `magic`、`link_base`、`reserved` 参与 CRC32 计算

## 4. APP 侧实现现状

### 4.1 头结构

APP 侧文件：

- `APP/include/ota_crc.h`

当前使用：

- `OTA_CrcHeader_t`

它包含：

- `fw_size`
- `crc32`
- `magic`
- `link_base`
- `reserved`

### 4.2 头实例

APP 侧文件：

- `APP/main.c`

当前 `.ota_crc` 段已经使用结构体：

- `g_ota_header`

### 4.3 校验函数

APP 侧文件：

- `APP/ota_crc.c`

当前已实现：

- `verify_link_base(uint32_t image_start)`

### 4.4 OTA 写入保护位置

APP 侧文件：

- `APP/byd_ota.c`

当前逻辑：

- 先做 `OTA_VerifyCRC32(s_target_start)`
- CRC32 通过后，再做 `verify_link_base(s_target_start)`
- 不通过则拒绝安装结果，不进入后续重启切换

## 5. IAP 侧实现现状

### 5.1 常量位置

IAP 侧不是 `ota_crc.h`，而是：

- `CH584_IAP_BYDLIGHT_V00_SRC/APP/include/ota.h`

当前常量已加在这里：

- `OTA_MAGIC_OFFSET`
- `OTA_LINK_BASE_OFFSET`
- `OTA_MAGIC_VALUE`

### 5.2 校验函数位置

IAP 侧没有单独的 `ota_crc.c`。

当前函数落点是：

- `CH584_IAP_BYDLIGHT_V00_SRC/APP/peripheral_main.c`

已实现：

- `verify_link_base(uint32_t image_start)`

### 5.3 跳转前保护

同一文件中，当前已在跳转前增加 `verify_link_base(addr)` 校验。

如果失败：

- 会把目标分区从 `Bootable` 中清掉
- 清零 `BootCount`
- 回写状态
- 再走回退流程

## 6. 工具链实现现状

### 6.1 patch_crc32.py

当前文件：

- `tools/patch_crc32.py`

当前真实状态：

- `FIRMWARE_START = 0x0000`
- 作用对象是裸镜像 `.bin.tmp`
- `--link-base` 为必填参数
- 先写 `magic` / `link_base` / `reserved`
- 再计算 CRC32
- 最后回写 `fw_size` / `crc32`

### 6.2 OTA `.bin` 组装

当前文件：

- `tools/make_ota_image.py`

用途：

- 将 `.bin.tmp` 前补 `0x4000` 字节零区，生成 OTA 传输镜像 `.bin`

## 7. 保护效果

保护后的结果如下：

| 场景 | CRC32 | link_base | 结果 |
|------|-------|-----------|------|
| A 镜像写 A 区 | 通过 | 匹配 | 允许 |
| B 镜像写 B 区 | 通过 | 匹配 | 允许 |
| B 镜像写 A 区 | 通过 | 不匹配 | 拒绝 |
| A 镜像写 B 区 | 通过 | 不匹配 | 拒绝 |
| 无新头字段的旧镜像 | 可能通过 | magic 不匹配 | 拒绝 |

## 8. 当前涉及文件

| 文件 | 项目 | 当前作用 |
|------|------|----------|
| `APP/include/ota_crc.h` | APP | 头结构、常量、声明 |
| `APP/main.c` | APP | `g_ota_header` |
| `APP/ota_crc.c` | APP | `verify_link_base()` |
| `APP/byd_ota.c` | APP | OTA 写入后 link_base 校验 |
| `tools/patch_crc32.py` | 工具 | 写头 + CRC32 |
| `tools/make_ota_image.py` | 工具 | 生成 OTA `.bin` |
| `.cproject` | 工程 | post-build 调用 Python 后处理 |
| `BackupUpgrade_OTA.wvproj` | 工程 | post-build 调用 Python 后处理 |
| `CH584_IAP.../APP/include/ota.h` | IAP | IAP 常量定义 |
| `CH584_IAP.../APP/peripheral_main.c` | IAP | IAP 校验与跳转保护 |

## 9. 结论

当前 link_base 保护已经不是设计阶段，而是已在 APP、工具链、IAP 三侧落地。

因此后续维护时要注意：

1. 不要再按旧文档理解 IAP 文件结构
2. 不要把 `patch_crc32.py` 当成旧的 `0x4000` 偏移模型
3. 不要漏掉 `--link-base`
4. 不要绕过 `APP_A.bin.tmp` / `APP_B.bin.tmp` 与 `APP_A.bin` / `APP_B.bin` 的区分
