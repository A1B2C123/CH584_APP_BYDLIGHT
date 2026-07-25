# 量产检查清单

## 身份与安全

- 当前 `BYD_SN_STORE_ENABLE=1`，量产优先使用 DataFlash 中写入并校验通过的 25 位数字 SN。
- 无有效 Flash SN 时，代码会回退到 `BYD_TOUCH_DEV_SN="CH584-DEV-0001"`；量产流程必须避免设备停留在该回退状态。
- 确认 SN 来源：生产系统分配、芯片唯一 ID 映射、BLE MAC 映射或其他受控规则。
- 确认 SN 是否参与车机绑定、后台白名单或售后追溯。
- 验证 SN 写入、查询、锁定和锁定后拒写流程。
- 清理或关闭敏感加密日志：nonce、shared_secret、prk、k_enc、私钥相关信息。
- 加密自测关闭时，必须保留产线抽检或离线向量验证方案。

## OTA 宏与测试开关

- `OTA_ROLLBACK_TEST_ENABLE = 0`
- `BYD_TEST_COLOR_CYCLE_ENABLE = 0`
- `BYD_TEMP_PROTECT_LOG_ENABLE` 当前源码为 1，量产前必须按交付要求决定关闭或保留。
- OTA REPORT 触发重启策略必须和车机协议一致。

## Flash/DataFlash

- APP/IAP 的 Flash 布局一致。
- APP/IAP 的 `OTADataFlashInfo_t` ABI 一致。
- DataFlash 地址不重叠。
- 写 Flash 的状态变更必须有 CRC 或回读校验。
- 不依赖“断电前瞬间保存”作为可靠持久化策略；关键状态应在变化后及时保存。

## NTC 温度保护

- 当前测试阈值不能直接等同于量产摄氏温度。
- 当前源码过热阈值为 `55/60`，历史上板调试曾使用 `500/520`，报告中必须写清楚对应固件版本和宏值。
- 必须完成恒温箱标定。
- 必须记录样机数量、环境温度、ADC 阈值、恢复阈值和回差。
- 必须验证连续 RTC 唤醒、恢复判定、BLE 重连和 Halt 功耗。

## 构建交付

- A/B 裸镜像和 OTA 镜像齐全。
- A/B link_base 正确。
- A/B MD5 不同。
- OTA zip 只包含 A 包、B 包和 `Config.xml`。
- 保留构建日志、打包日志、版本号和左右侧配置。
