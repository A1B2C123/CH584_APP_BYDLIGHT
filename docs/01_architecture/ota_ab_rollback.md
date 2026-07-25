# OTA A/B 与回滚机制

## 设计目标

OTA 必须支持 A/B 双向升级、坏包拒绝、错误分区保护、启动前校验和崩溃回滚。B 分区不是临时缓存，而是可独立链接、独立运行的 APP。

## 分区与产物

| 分区 | 地址 | 裸镜像 | OTA 镜像 |
| --- | --- | --- | --- |
| A | `0x00004000` | `obj/APP_A.bin.tmp` | `obj/APP_A.bin` |
| B | `0x00022000` | `obj/APP_B.bin.tmp` | `obj/APP_B.bin` |

规则：

- `APP_A.bin.tmp`、`APP_B.bin.tmp` 是裸镜像，适合烧录到对应分区地址。
- `APP_A.bin`、`APP_B.bin` 前置 `0x4000` 字节零前缀，用于 OTA 传输。
- `BackupUpgrade_OTA.hex` 是 MRS 默认产物，不作为真 A/B 交付依据。

## OTA 流程

1. APP 通过 OTA CHAR5 上报当前运行分区。
2. 车机/工具选择对侧包下发。
3. START 校验版本、总长度、总帧数和整包 CRC。
4. DATA 按 frame_no 去重并写入目标分区地址。
5. 每帧完成传输层 CRC16 校验。
6. 所有唯一帧完成后校验整包 CRC16。
7. 从 Flash 回读并校验镜像 CRC32。
8. 校验 magic 和 link_base，防止 A 包刷入 B 或 B 包刷入 A。
9. 写 DataFlash A/B 状态：目标 Active、Bootable、Successful=0、BootCount=0。
10. 等待 REPORT 后重启，由 IAP 决定跳转。

## 校验层级

| 层级 | 校验 | 目的 |
| --- | --- | --- |
| 帧 | CRC16 | 单帧传输完整性 |
| 整包 | CRC16 | OTA 数据集合完整性 |
| 写入 | Flash verify | 写入区域正确 |
| 镜像 | CRC32 | 最终镜像内容正确 |
| 镜像头 | magic/link_base | 格式和链接基址正确 |
| IAP | JAL/CRC32/link_base | 启动前物理可运行性 |
| DataFlash | CRC16 | A/B 状态结构完整 |

注意：当前整包 CRC16 按唯一帧到达顺序累计，因此协议层最好维持顺序发送，或后续明确拒绝乱序唯一帧。

## 回滚策略

IAP 启动时读取 DataFlash 状态：

- 如果 Active 分区 `Bootable=1` 且 `Successful=1`，直接跳转。
- 如果 Active 分区 `Bootable=1` 且 `Successful=0`，进入试运行并增加 BootCount。
- 如果试运行次数达到阈值仍未 Successful，IAP 清除失败分区的 Bootable/Successful 并回滚旧分区。
- 如果目标分区 JAL、CRC32、magic 或 link_base 失败，IAP 不跳转坏镜像。

APP 侧健康确认：

- 新分区启动后，如果发现当前 Active bootable 但 not successful，启动 5 秒健康确认。
- 5 秒后写入 `Successful=1`，表示本次启动稳定。
- `OTA_ROLLBACK_TEST_ENABLE=1` 时会在 Successful 前强制复位，用于验证三次失败回滚；量产必须为 0。

## 验收重点

- A -> B 正常升级。
- B -> A 正常升级。
- 错侧包被 link_base 拦截。
- CRC32/magic/link_base 篡改包被拒绝。
- 新分区启动后 5 秒写 Successful。
- Successful 后再次重启仍固定跳转该分区。
- 崩溃测试三次失败后自动回滚。

