# 任务计划：BYD 拾音氛围灯固件

## 项目信息
- 芯片：CH584F RISC-V（兼容CH585烧录，RV32IMC，120KB Flash，76KB RAM）
- 固件版本：1.7.4.20260625
- 当前分支：123（基于 main）

## 当前阶段
固件功能开发完成，进入测试验证和优化阶段。

## 待办
- [ ] **滑动事件发送频率限制**：100ms 内只发一次 SLIDE 通知，防止 BLE 栈溢出断连
- [ ] **BLE 空闲断连验证**：HAL_LED_POLLING_VALUE=60ms 后是否稳定，需长时间测试
- [ ] **竞速模式灯效硬件验证**：静态灯效（1蓝+4渐变+紫）+ 动态脉冲效果确认
- [ ] **OTA CRC32 安全加固**：HIGH-2 帧数上限校验（s_total_frames <= 512）

## 已知问题
| 问题 | 根因 | 影响 | 规避方案 |
|------|------|------|---------|
| SG3259M 自动校准假按 | 芯片固有行为，松手后~800ms产生假INT，持续数秒，每~250ms不同键值 | 无法软件完全区分校准假按和真实按压 | 芯片限制 |
| BLE 快速写入 notify timeout | BLE 射频层丢包（设备日志确认未收到写入） | 模拟器快速切换主题/灯效时部分写入失败 | 模拟器已加 500ms 超时 + 3 次重试 + 200ms 限速 |
| BLE 链路快速操作断连 | BLE 射频层在高频双向通信下过载（reason=0x28 supervision timeout） | 极快速操作时 BLE 链路断开 | 设备端无法控制 |

## 关键决策记录
| 决策 | 理由 |
|------|------|
| AES-256-GCM 替代 AES-128-ECB | 车机协议要求，`BYD_TOUCH_AES_GCM_ENABLE` 宏切换 |
| ECC 热路径全部 .highcode | ECDH 从~2s降到~438ms，ECDSA缓存~130ms |
| ECDSA 预计算缓存 + 三重触发 | 签名耗时从~10s降到~130ms，HANDSHAKE/DISCONNECT/CRC_CHECK 三重恢复 |
| BLE参数扩容 | BLE_MEMHEAP_SIZE 6KB→15KB, BLE_BUFF_NUM 5→16, BLE_TX_NUM_EVENT 1→10 |
| State2 冷却合并 | 快速操作时合并发送，减少 BLE 流量，间隔 500ms→1000ms |
| State2 立即发送 | STATE2_DEFERRED_SYNC_DELAY_MS=0, STATE2_MIN_INTERVAL_MS=0，取消冷却和合并 |
| 滑动触摸方案B v4 | 半步精度 + 5%步进 + 稳定性防抖 + 位移阈值，6状态机（含ST_DEBOUNCE2双击消抖） |
| 5050/4020 双封装支持 | `BYD_RGB_LED_TYPE` 宏切换，CONFIG.h 含时序参数 |
| DataFlash v0x03 | 新增 custom_name[72] 字段，v0x01/v0x02 自动迁移到 v0x03 |
| 亮度映射 [13%,100%] | 车机发 [0,100] 映射到实际 [13%,100%]，避免灯完全熄灭，notify 回传原始值 |
| MTU 检查不拒绝握手 | 兼容车机 MTU 协商时序，只打印警告不中断握手 |

## 活跃任务
（无活跃任务时为空）
