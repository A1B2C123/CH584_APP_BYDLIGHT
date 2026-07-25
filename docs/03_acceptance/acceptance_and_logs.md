# 验收与日志证据

本文合并 OTA 验收标准和日志归档规则。验收结论必须以可复核证据为准，不能只写“已实现”。

## OTA 通过标准

只有同时满足以下条件，才能把 OTA 判定为正式验收通过：

1. A/B 构建产物正确，A/B MD5 不同。
2. OTA zip 包内容正确，`Config.xml` 与 A/B 文件一致。
3. A 运行时可升级到 B，并在重启后稳定运行 B。
4. B 运行时可升级到 A，并在重启后稳定运行 A。
5. 错侧包、坏包、旧格式包、篡改包都会被拒绝。
6. IAP 启动前能拦截不可运行镜像。
7. 新分区启动后写入 `Successful=1`。
8. `Successful=1` 后再次重启仍跳转确认分区。
9. 打开回滚测试宏时，崩溃测试达到阈值后自动回滚；量产宏必须关闭。
10. 接手人员可按文档复现构建、打包和测试。

## 构建产物

`obj/` 下必须存在：

- `APP_A.bin.tmp`
- `APP_A.hex`
- `APP_A.bin`
- `APP_B.bin.tmp`
- `APP_B.hex`
- `APP_B.bin`

判定：

- A link_base = `0x00004000`
- B link_base = `0x00022000`
- magic = `0x42594441`
- A/B map 不超过单区 `120 KB`
- `APP_A.bin`/`APP_B.bin` 是带 `0x4000` 零前缀的 OTA 镜像，不能直接当裸镜像烧到分区地址。

## OTA 实机日志

必须保留串口日志或测试记录：

- A -> B OTA 完整日志。
- B -> A OTA 完整日志。
- REPORT(0x13) 后重启日志。
- IAP 校验并跳转目标分区日志。
- APP 启动版本、当前分区和 `Successful=1` 写入日志。
- `Successful=1` 后二次重启确认日志。
- 崩溃回滚三次试运行日志。

关键日志建议包含：

```text
BYD OTA: CRC32 OK
BYD OTA: CRC32 + link_base OK
BYD OTA: all done, wait for REPORT(0x13) to reboot
BYD OTA: REPORT(0x13) received while boot_ready -> reboot now
IAP: target 0x.. trial boot count=..
IAP: target 0x.. confirmed, jump
OTA VERIFY: 5s passed, mark successful
```

## 错误包测试

建议覆盖：

- wrong side
- truncated
- bit flip
- all zero
- all FF
- old format
- wrong magic
- wrong link_base
- wrong magic with CRC OK
- wrong link_base with CRC OK

通过标准：

- OTA 失败或拒绝。
- DataFlash 不错误切换到坏分区。
- IAP 不跳坏镜像。
- 设备可继续从旧稳定分区启动。

## NTC 与低功耗日志

NTC 温度保护不能只靠静态代码验收，必须保留：

- 过热触发日志。
- 过冷触发日志。
- 连续 Halt Wake 日志。
- 恢复判定日志。
- BLE 断开后重新广播/重连日志。
- Halt 功耗或电流记录。
- 恒温箱阈值标定记录。

记录格式：

```text
日期：
固件版本：
运行分区：
测试目的：
关键配置：
关键日志：
结论：通过 / 失败 / 待验证
剩余风险：
原始日志路径：
```

## 加密与 SN 验收

必须至少覆盖：

- Flash SN 写入、查询、锁定。
- 锁定后再次写入的拒绝行为。
- 无有效 Flash SN 时回退 `BYD_TOUCH_DEV_SN` 的行为。
- DEV_AUTH_RESP 中 SN TLV 和签名验证。
- 连续多轮握手和重连后的握手。

## 谨慎标注

- 工具和固件一致，不等于量产车机一定兼容。
- 静态构建通过，不等于实机长期稳定。
- CRC32 通过，不等于 link_base 正确。
- `Successful=1` 出现一次，不等于二次重启确认完成。
- 历史日志中的测试阈值不等于当前源码配置。
