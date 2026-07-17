OTA 错误包测试集
================

用于 ota_final_acceptance_checklist.md 第 7 章验收。

测试方法：
  1. 确保设备正常运行（A 或 B）
  2. 用 OTA 工具发送对应的错误包
  3. 观察设备日志，确认拒绝行为

包清单：

| 文件 | 场景 | 预期结果 | 验收章节 |
|------|------|---------|---------|
| 01_wrong_side.bin | 同侧包（A→A） | 设备拒绝（目标必须是对侧） | 7.1 |
| 02_truncated.bin | 截断包 | CRC32 失败，拒绝 | 7.2 |
| 03_all_zeros.bin | 全零包 | JAL 校验失败，拒绝 | 7.2 |
| 04_wrong_magic.bin | 错误 magic | link_base 校验失败，拒绝 | 7.2 |
| 05_wrong_link_base.bin | 错误 link_base | link_base 不匹配，拒绝 | 7.2 |
| 06_old_format.bin | 旧格式（无 header） | magic 不匹配，拒绝 | 7.3 |
| 07_half_ff.bin | 前半段损坏 | JAL/CRC 失败，拒绝 | 7.2 |
| 08_swapped_ab.bin | A 内容伪装 B | CRC32 失败，拒绝 | 7.2 |

通过标准：
  - 所有错误包必须被拒绝
  - 设备不得因错误包进入异常状态
  - 拒绝后设备应继续正常运行
