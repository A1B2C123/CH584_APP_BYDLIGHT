# 项目总览

本文是项目正式总览。历史长文档可追溯 `docs/archive/legacy_obj_docs/project_master_guide.md`，但日常接手优先读本文。

## 项目定位

本项目是 BYD 拾音氛围灯 BLE 固件，覆盖 RGB 灯效、拾音灯效、触摸交互、安全握手、状态持久化、NTC 温度保护、BYD FE FE OTA 和真 A/B 回滚。

工程主体：

- APP 工程：`CH584_APP_BYDLIGHT_V00_SRC`
- IAP 工程：`CH584_IAP_BYDLIGHT_V00_SRC`
- 当前 APP 构建目标：CH585/CH585M 系列配置

## 关键模块

| 领域 | 主要文件/目录 | 真实情况 |
| --- | --- | --- |
| APP 主流程 | `APP/main.c`、`APP/peripheral.c` | 初始化、BLE、事件处理、当前分区读取、OTA 健康确认 |
| BYD OTA | `APP/byd_ota.c` | START/DATA/REPORT、对侧写入、帧位图去重、CRC、REPORT 后重启 |
| 镜像校验 | `APP/ota_crc.c`、`APP/include/ota_crc.h` | CRC32、magic=`0x42594441`、link_base |
| A/B 启动 | IAP 工程 `APP/peripheral_main.c` | 分区选择、试运行计数、回滚；需和 APP 同步核对 |
| RGB/麦克风/NTC | `HAL/Touch_Key/LED.c` | 灯效、ADC、温度保护、Halt/RTC 恢复 |
| 触摸安全 | `APP/touch_crypto.c`、`APP/touch_security_proto.c` | ECDH、HKDF、ECDSA、AES-GCM 相关实现 |
| SN 存储 | `APP/sn_store.c`、`APP/include/sn_store.h` | 25 位数字 SN、DataFlash 写入、查询、锁定、CRC16 |
| 协议服务 | `Profile/` | BLE GATT 服务和通知 |
| 量产配置 | `HAL/include/CONFIG.h` | 版本、SN、宏开关、阈值 |
| 工具 | `tools/`、`tools/test_tools/` | OTA 打包、车机模拟、BLE/加密测试 |

## Flash 与 DataFlash

Code Flash：

```text
0x00000  IAP / Bootloader
0x04000  APP A, 120 KB
0x22000  APP B, 120 KB
0x3E000  Flash end
```

DataFlash 重点区域：

| 用途 | 地址 | 说明 |
| --- | --- | --- |
| 业务状态 | `0x5000` | 灯效、模式、自定义名等 |
| OTA A/B 状态 | `0x6000` | `OTADataFlashInfo_t`：Active、Bootable、Successful、BootCount、CRC16 |
| BLE SNV | `0x7000` | BLE 栈持久化 |

说明：`OTA_DATAFLASH_ADD` 在 APP 代码里定义为 `0x00076000 - FLASH_ROM_MAX_SIZE`，结合当前 Flash 映射等效为 DataFlash `0x6000`。新增持久化数据前必须检查完整地址范围，不能只检查起始地址。

## 关键配置快照

以下来自 `HAL/include/CONFIG.h` 和当前源码：

| 项 | 当前值 |
| --- | --- |
| 固件版本 | `BYD_FIRMWARE_VERSION="1.7.9.20260724"` |
| 回滚测试 | `OTA_ROLLBACK_TEST_ENABLE=0`，`OTA_ROLLBACK_TEST_DELAY_MS=1200` |
| OTA 完成重启 | `BYD_OTA_REPORT_TRIGGER_REBOOT=1`，校验完成后等待 REPORT |
| 编译期默认 SN | `BYD_TOUCH_DEV_SN="CH584-DEV-0001"` |
| SN Flash 存储 | `BYD_SN_STORE_ENABLE=1`，无有效 Flash SN 时回退默认 SN |
| 过热阈值 | `NTC_HOT_ADC_THRESHOLD=55`，`NTC_HOT_ADC_RECOVER=60` |
| 过冷阈值 | `NTC_COLD_ADC_THRESHOLD=1450`，`NTC_COLD_ADC_RECOVER=1229` |
| 温度采样 | `BYD_TEMP_PROTECT_SAMPLE_DIV=10`，`BYD_TEMP_PROTECT_SAMPLE_COUNT=5` |
| 温度触发消抖 | `BYD_TEMP_PROTECT_DEBOUNCE_CNT=3` |
| 温度日志 | `BYD_TEMP_PROTECT_LOG_ENABLE=1` |

注意：旧测试中曾把过热阈值临时改为 `500/520` 便于上板测试，当前源码显示量产样式值为 `55/60`，不能把历史日志阈值误写成当前配置。

## OTA 实现状态

已实现：

- A/B 独立链接和对侧写入。
- OTA DATA 元数据长度为 6 字节：`frame_no[2] + frame_addr[4]`。
- 最大 DATA 数据块由 `OTA_CHAR1_LEN - BYD_FRAME_OVERHEAD - BYD_DATA_META_LEN` 计算。
- `BYD_OTA_STREAM_SKIP_BYTES=0x4000`，固件写 Flash 时跳过 OTA 镜像前缀。
- 64 字节帧位图支持最多 512 帧去重。
- 全部唯一帧完成后比较包级 CRC16。
- 写后回读、镜像 CRC32、magic 和 link_base 校验。
- REPORT(0x13) 到达后写 A/B 试运行状态并复位。

仍需谨慎：

- 包级 CRC16 按唯一帧首次到达顺序累计，乱序唯一帧可能导致 Flash 内容正确但包 CRC 失败。
- 当前实现和手册缓存里 OTA DATA 帧格式存在差异，正式车机联调前必须以车机协议确认结果为准。
- APP 和 IAP 是两个独立工程，修改 A/B 状态、Flash 布局、CRC 或 link_base 后必须双边核对。

## 加密与 SN

当前代码事实：

- `SnStore_GetSn()` 在启用 `BYD_SN_STORE_ENABLE` 时优先返回 Flash 中有效 SN，否则返回 `BYD_TOUCH_DEV_SN`。
- SN 固定为 25 位 ASCII 数字，`sn_store.c` 会校验供应商、物料、年月和流水号字段。
- `touch_sec_build_dev_auth_resp_frame()` 会把 SN 作为 DEV_AUTH_RESP 的 TLV 发送。
- `touch_crypto_generate_auth_material()` 中签名原文为 `Nonce_GW || Nonce_DEV || PUB_GW_EPH || PUB_DEV_EPH || SN || PID`。
- HKDF 的 `k_enc` 来自 ECDH shared secret、`Nonce_GW`、`Nonce_DEV` 和 info 字符串，不直接把 SN 放入密钥派生输入。

量产结论：SN 会影响认证签名和设备身份，不应随意改成重复值；但按当前代码，它不是 `k_enc` 的直接输入。

## 协议依据

原始资料仍放在 `Hardware/`：

- `Hardware/byd_ota_加水印_加水印.pdf`
- `Hardware/ble+通用加密部分协议++.pdf`
- `Hardware/拾音氛围灯+BLE+协议.pdf`
- `Hardware/CH585DS1.PDF`

`Hardware/pdf_cache/*.md` 是抽取缓存，只能辅助检索。缓存可能有 OCR/编码问题，不能替代原始 PDF、代码和实测日志。

## 未关闭事项

- 正式车机 OTA DATA 帧兼容性。
- SN 产线写入、查询、锁定流程和车机/后台绑定规则。
- NTC 恒温箱标定、冷热边界、连续 RTC 唤醒、BLE 重连和功耗证据。
- 正常双向 OTA、崩溃回滚、Successful 后二次重启确认的日志归档。
- 量产宏、温度日志、加密敏感日志和测试开关清理。
