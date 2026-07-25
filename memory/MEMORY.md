# Project Memory

新会话优先读取：

1. `README.md`
2. `docs/00_project_overview.md`
3. 当前任务相关专题文档

## 当前项目

BYD 拾音氛围灯 CH584/CH585 BLE 固件，包含 RGB、拾音、触摸安全、状态持久化、NTC 温度保护和真 A/B OTA。

## 当前重点

- OTA A/B 回滚是主线功能：A=`0x4000`，B=`0x22000`，IAP 启动前校验 JAL、CRC32、magic、link_base。
- APP 在新分区启动后通过 5 秒健康确认写 `Successful=1`。
- `OTA_ROLLBACK_TEST_ENABLE` 仅用于崩溃回滚测试，量产必须关闭。
- NTC Halt/RTC 恢复路径正在实机验证，完整验收还需要连续唤醒、BLE 重连、功耗和冷热边界证据。
- `BYD_SN_STORE_ENABLE=1`，量产 SN 应写入 DataFlash 并锁定；无有效 Flash SN 时才回退 `BYD_TOUCH_DEV_SN="CH584-DEV-0001"`。
- SN 参与 DEV_AUTH_RESP 的 SN TLV 和 ECDSA 签名原文，不直接参与 HKDF `k_enc` 派生。
- 正式车机 OTA DATA 帧兼容性仍需重点确认。

## 文档约定

- `docs/` 是正式文档目录。
- `obj/` 是构建产物目录，不再放正式说明文档。
- `Hardware/` 保留原始 PDF 和 PDF 抽取缓存。
- `docs/archive/` 只作历史追溯。
- 不修改 `CLAUDE.md`，除非用户单独明确要求。
- `memory/session_handover.md` 已归档，当前接续以本文件为准。

## 工作提醒

- 修改 Flash、DataFlash、A/B 状态、CRC、link_base 时，同时核对 APP 和 IAP。
- 修改 BLE 协议或加密握手时，对照原始 PDF、缓存 Markdown、代码和测试工具。
- 修改 NTC/ADC/低功耗时，对照 WCH EVT ADC/PM 例程，并保留实机日志。
- 提交前不要混入无关源码、构建产物或用户未授权的 `CLAUDE.md` 改动。
