# 进度日志

## 已完成事项（按功能域）

### 加密握手
- **BLE加密握手全流程**：ECDH + ECDSA + HKDF + AES-256-GCM，车机和PC脚本均可验证
- **AUTH_RESP 超时重发**：发送后缓存帧，300ms 超时 + 最多 2 次重试。收到 AUTH_RESULT 或断连时取消定时器
- **AES-256-GCM加密**：`BYD_TOUCH_AES_GCM_ENABLE` 宏切换，自实现 GCM（基于 `aes256_encrypt_block`），加密事件 IV+TAG+CIPHER 三段 TLV
- **ECDSA签名预计算缓存 + 三重触发自动恢复**：启动时预计算 k*G + CRC16 完整性校验，缓存命中签名 ~130ms。签名用完缓存后自动重算，三重触发机制：
  - HANDSHAKE：收到 AUTH_RESULT 后 500ms 启动重算
  - DISCONNECT：断连后 500ms 启动重算
  - CRC_CHECK：每秒巡检，缓存无效时兜底重算
  - `g_cached_crc`/`g_cache_valid`/`g_precomputeTrigger` 通过 extern 跨文件访问
  - 仅成功时清除 trigger，失败保留由 CRC_CHECK 重试
- **ECC .highcode 优化**：全部 ECC 热路径函数搬入 RAM（ecc.c 29个、ecc_dsa.c 4个、ecc_dh.c 3个、sha256.c 4个、hmac.c 3个）

### BLE 通信
- **BLE参数优化**：BLE_MEMHEAP_SIZE 6KB→15KB, BLE_BUFF_NUM 5→16, BLE_TX_NUM_EVENT 3→10
- **State2冷却合并**：State2 最小发送间隔 500ms→1000ms，快速写入合并为一次发送
- **State2 notify 延迟批量优化**：CHAR 写入后延迟发送 State2 快照，连续写入合并
- **notify 热路径 .highcode 优化**：`MODESTATE1_Char3Notify`/`modegroup1_notify_by_which` 放入 RAM
- **CHAR统一deferred echo**：所有ChangeCB的notify改为统一`schedule_char_echo`机制
- **CHAR3 同步回复无条件化**：CHAR3 写入始终触发回复，冷却机制防止回环
- **CHAR9 State2 同步发送**：灯效切换时消除车机 UI 选中框闪跳
- **CHAR11 冷却重置 + 渐变色调色同步修复**：CHAR11 写颜色时重置 State2 冷却
- **CHAR3 同步后补发 CHAR1 notify**：解决车机 UI 灯效开关按钮不更新
- **虚拟按键 (CHAR1) CCCD 轮询修复**：借鉴 CHAR3 的轮询机制，为 CHAR1 增加 CCCD 检查 + 主动推送
- **State2/Save 冷却 1000ms**：快速操作时合并发送，减少 BLE 流量
- **LL_UNACK 调试打印**：`LL_GetNumberOfUnAckPacket` 监控 BLE 队列深度
- **State2 立即发送**：`STATE2_DEFERRED_SYNC_DELAY_MS`=0, `STATE2_MIN_INTERVAL_MS`=0，取消冷却和合并

### 灯效
- **5050/4020 LED双封装支持**：`BYD_RGB_LED_TYPE` 宏切换（0=WS2812B, 1=SK6812），CONFIG.h 含时序参数
- **主题模式多色静态渐变**：5个主题多色渐变，`Effect_Wave()` 重写为纯整数多段线性插值
- **竞速模式灯效重设计**：中心扩散脉冲 + 亚像素插值 + 过渡区
- **呼吸灯步进参数化**：`BYD_BREATH_STEP` 宏控制呼吸速度
- **拾音自适应阈值**：EMA 平滑 + 攻击/释放步进 + 底噪保护带
- **LED驱动编译错误修复**：`__nop__` → `__nop()`，删除重复文件 LED_new.c / LED_temp.c，subdir.mk 已清理
- **第一个灯珠始终不亮**：`Setting_25Group_RGB()` 中将 `g_ws2812_tx_rgb[0]` 清零

### 触摸
- **滑动触摸条优化（方案B v4）**：半步精度 + 5%步进 + 稳定性防抖 + 位移阈值
  - 6状态机：ST_IDLE → ST_DEBOUNCE → ST_PRESS → ST_RELEASE → ST_DEBOUNCE2 → ST_LOCK
  - 11级fine_pos (2-12)，偶数=单键，奇数=双键中点
  - **last_pos立即更新**：每tick更新，slide检测无需debounce前置条件
  - **press_moved立即设置**：`diff > 1u` 即标记，快速滑动也能阻止双击
  - **位移阈值**：`MIN_SLIDE_DISPLACEMENT=3`，过滤原地抖动
  - **冷却防抖**：`SLIDE_DEBOUNCE_TICKS=5`（50ms）
  - **增量缩放**：SLIDE的V值从半步增量缩放到1-5范围
  - **cross-slide跨按压滑动**：ST_RELEASE中松手后300ms内按到远处触发SLIDE
  - **双击阈值收紧**：`adiff <= 1u`，防止不同位置误判双击
  - **SLIDE方向修正**：diff>0→DOWN, diff<0→UP
  - Python 模拟器 32 个测试用例全部通过
- **SG3259M INT 引脚检查**：读 I2C 前检查 INT(PB6)，防止残留旧键值
- **触摸状态机 ST_DEBOUNCE2**：双击窗口内第二次按压新增消抖
- **双击参数调优**：DCLICK_WAIT_MS=1000ms，adiff<=1u
- **长按锁缩短**：LONG_LOCK_TIMEOUT=30(300ms)
- **KeyToPosFine 三键噪声处理**：新增相邻三键组合映射
- **SLIDE方向反转修复**：cross-slide 和 regular SLIDE 方向修正

### OTA
- **OTA 打包**：左右侧灯 BIN 打包成 zip（A/B 分区 + Config.xml），已验证
- **OTA CRC32 校验机制**：ota_crc.c（查表+逐位交叉验证）、patch_crc32.exe（嵌入工具）、ota_pack.py（独立打包脚本）
- **OTA 写入截断**：s_target_end 限制写入不超出 Image 分区，防止垃圾字节污染 Flash
- **OTA bin 补零**：patch_crc32.py 按 chunk 对齐补零，消除最后一帧垃圾填充
- **车机模拟器 OTA 集成**：打包/升级分 tab，内置 CRC32 计算，偏移修正 fw_size@0x4008/CRC@0x400C
- **自定义名称 DataFlash 持久化**：版本 0x01→0x03，新增 `custom_name[72]` 字段，v0x01/v0x02 自动迁移到 v0x03

### 灯效
- **静态竞速灯效**：flicker_freq=0 时静态渐变（1蓝+4渐变+紫），颜色统一为 #7C18D9/#2473D7

### 工具与基础设施
- **车机模拟器**：`tools/test_tools/car_simulator/` 双灯并排控制工具（Python+pywebview, 加密/明文双模式）
- **车机模拟器 UI 回弹修复**：`_guardColorMode` 守卫机制
- **车机模拟器滑动条可视化**：垂直进度条 + SlideUp/SlideDn 实时显示
- **车机模拟器 UI 日志毫秒精度**：`addLog()` 时间戳从 `HH:MM:SS` 改为 `HH:MM:SS.mmm`
- **全局 Agent 体系**：reviewer/tester/reader/helper/software-engineer/debugger 六个全局 agent
- **硬件文档提取**：7个PDF/RTF文档提取到 `Hardware/pdf_cache/`（含 WCH BLE 开发参考手册）
- **GitNexus 替代 graphify**：tree-sitter 完整解析 C 预处理器

## 性能基准

### ECC 握手性能（.highcode 优化后）

| 操作 | 耗时 |
|------|------|
| ecc_precompute_kG（启动时/自动恢复） | ~360ms |
| ECDH shared secret | ~438ms |
| ECDSA sign（缓存命中） | ~130ms |
| ECDSA sign（缓存未命中，软件路径） | ~10s |
| 握手总计（GW_INIT → AUTH_RESP） | ~700ms |

## 会话日志

### 2026-06-26：亮度映射 + MTU 检查兼容

#### 亮度映射 [13%, 100%]
- 车机发 [0, 100] 映射到实际 [13%, 100%]
- 映射公式：`13 + (车机值 * 87 / 100)`
- notify 回传原始值，实际亮度做映射
- 避免灯完全熄灭，最低亮度 13%
- 修改文件：`mode_control.c` 两处（CHAR15 写入 + 触摸滑动）

#### MTU 检查兼容车机时序
- 删除 MTU≤23 时的握手拒绝逻辑
- 保留 PRINT 日志打印，只警告不中断
- 兼容车机 MTU 协商时序（车机可能先发握手再协商 MTU）
- 修改文件：`peripheral.c` 一处

#### 编译结果
- FLASH：98,132 B / 120 KB (79.9%)
- RAM：24,096 B / 76 KB (31.0%)
- 警告：0

### 2026-06-25：OTA CRC32 校验 + 静态竞速灯效 + 打包工具

#### OTA CRC32 校验机制
- ota_crc.c: 查表+逐位交叉验证，按 fw_size 计算 CRC，跳过 offset 8-15
- patch_crc32.py/exe: CRC32 嵌入工具，按 chunk 对齐补零
- ota_pack.py: 独立打包脚本（编译+CRC32+zip）
- 车机模拟器 ota_pack: 内置 CRC32，不依赖外部脚本
- 偏移修正: fw_size@0x4008, CRC32@0x400C（编译器变量重排）
- OTA 写入截断: s_target_end 防止垃圾字节污染 Flash

#### 静态竞速灯效
- flicker_freq=0: 1蓝+4渐变+紫（静态）
- 颜色统一: SPEED_PULSE_R/G/B = 0x7C/0x18/0xD9, SPEED_PULSE_BG = 0x24/0x73/0xD7

#### 安全审查
- HIGH-2: s_total_frames 未校验 ≤512（待修复）
- MEDIUM-3: SwitchImageFlag 无 DataFlash 回读验证（可选）

### 2026-06-12：State2 即时发送 + BLE 延迟分析 + OTA 打包

#### State2 冷却/合并取消
- `STATE2_DEFERRED_SYNC_DELAY_MS`: 1000 → 0（不再延迟合并）
- `STATE2_MIN_INTERVAL_MS`: 500 → 0（不再冷却）
- 代码审查确认：无除零、无死循环、无边界问题

#### 模拟器 UI 日志毫秒精度
- `car_simulator_ui.html:695`：时间戳从 `HH:MM:SS` 改为 `HH:MM:SS.mmm`
- 文件日志 `car_sim_debug.log` 本来就有毫秒（Python logging 默认格式）

#### BLE notify 延迟分析
- 设备端内部处理（WriteAttrCB → ECHO send）：6-12ms
- PC 端总感知延迟（write → notify 收到）：77-128ms
- 串口助手和模拟器都在同一 PC，可直接对比时间戳
- 两者日志延迟均为 5-10ms（UART 115200 + USB-serial 驱动）
- BLE 空中传输占主要延迟，connection interval=12ms

#### 双击事件排查
- 车机反馈"循环上报双击"
- 代码审查：`Touch_Process()` 每次双击只返回一次 `OP_DCLICK`
- `dclick_pending_release` 机制阻止重复检测
- 结论：代码逻辑不会循环上报，需设备端日志确认

#### BLE 断连分析
- 断连原因：Supervision Timeout (0x08)
- AUTH_RESP 发出后车机未回 AUTH_RESULT
- 两个连接参数更新均失败（status=0x03, 0x8B）

#### OTA 打包
- 1.6.5.20260611 LEFT/RIGHT
- 1.6.7.20260612 LEFT/RIGHT

### 2026-06-09：信息架构改造 + 规划系统配置

#### CLAUDE.md 瘦身
- 删除 "Current Status" 整段（~80行），CLAUDE.md 从 ~460 行瘦身到 ~384 行
- Git workflow 段落去动态化（删除分支/commit 信息）
- 新增指引行指向 task_plan.md / progress.md

#### 规划文件升级
- **task_plan.md**：从单任务升级为项目级看板（待办/已知问题/决策记录）
- **progress.md**：从单会话升级为项目级历史（已完成按功能域分组 + 性能基准）
- **findings.md**：保留原有内容不变
- 逐条验证零丢失：CLAUDE.md 删掉的每条内容均在新文件中找到

#### planning-with-files-zh hooks 配置
- 注册 5 个 hook 到 `.claude/settings.json`：
  - UserPromptSubmit：发消息时提醒读取规划文件
  - PreToolUse：工具调用前注入 task_plan.md 前 30 行
  - PostToolUse：写文件后提醒更新 progress.md
  - Stop：会话结束检查阶段完成度
  - PreCompact：上下文压缩前提醒保存进度

### 2026-06-06：拾音自适应阈值优化

#### 设计阶段
- 分析当前拾音实现（LED.c:893-995）
- 识别核心问题：硬阈值映射（500-3200 固定）
- 提出方案 A：动态底噪跟踪 + 自适应阈值
- 用户确认方案 A

#### 设计文档
- 创建 `docs/superpowers/specs/2026-06-06-mic-adaptive-threshold-design.md`
- 提交 git: 21f7584

#### 实现阶段
- **CONFIG.h**: 添加 BYD_MIC_NOISE_GUARD_BAND=50u, BYD_MIC_MIN_DYNAMIC_RANGE=500u
- **LED.c**: 新增 g_noise_floor 全局变量
- **LED.c**: 实现 update_noise_floor() 底噪估计器（.highcode）
- **LED.c**: 实现 adaptive_map() 自适应映射（.highcode）
- **LED.c**: 修改 adc_val_to_rgb_mode() 调用新函数，删除硬阈值映射

#### 编译验证
- riscv-wch-elf-gcc 工具链不在 PATH，需要 MRS IDE 环境
- 用户需在 MRS IDE 中编译验证
