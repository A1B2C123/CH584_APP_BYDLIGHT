# 进度日志

## 2026-05-28

### 会话1：BLE 交互审查
- 三个并行 agent 完成代码审查
- 发现 CRITICAL：STATE_SAVE_DEFERRED_EVT 与 SBP_PARAM_UPDATE_EVT 事件位碰撞（0x0008）
- 发现 HIGH：CHAR9 缺少值变化检查
- 发现 MEDIUM：deferred save 模式重复9次
- 发现 HIGH：CHAR3 同步回复未走 deferred echo

### 会话2：滑动触摸条修复（主任务）

#### 第一轮：press_moved 去抖漏洞
- 根因：press_moved 只在 debounce_cnt≥3 时设置，快速滑动时 debounce 被重置
- 修复：debounce 重置时也检查 pos!=start_pos 设置 press_moved
- 模拟器：32→34 测试通过

#### 第二轮：SLIDE 不触发
- 根因：SLIDE 检测要求 debounce_cnt≥3，快速滑动永远到不了
- 修复：阈值 3→2（20ms 确认）
- 新增 I2C 失败重试
- 模拟器：34→36 测试通过

#### 第三轮：SG3259M 过渡行为
- 硬件日志发现：kv=0x3B（5键组合）、kv=0x07（3键组合）→ pos=0
- 根因：多键组合被 KeyToPosFine 返回 0，位置追踪断裂
- 修复：扩展 KeyToPosFine 支持相邻三键/四键映射
- 新增跨按压 SLIDE 检测（ST_IDLE 和 ST_RELEASE 入口）
- 新增 press_moved 跨按压保留
- RELEASE_CONFIRM 3→10（100ms 容错过渡间隙）
- DCLICK_WAIT_MS 220→120ms
- 模拟器：36→39 测试通过

#### 第四轮：三个问题修复
- 上滑触发下滑：MIN_SLIDE_DISPLACEMENT 1→2（噪声过滤）
- 长按触发滑动：新增 timer<550ms 守卫
- 双击难触发：DCLICK_WAIT_MS 80→120ms
- 连续滑动被阻断：SLIDE 触发时 timer=0
- 模拟器：39 测试全部通过

### 最终状态
- 39 个测试用例全部通过
- 涉及文件：protocol.c, protocol.h, touch_fsm_simulator.py
- 待硬件验证

### 会话3：主题模式多色渐变 + UI 回弹修复

#### 主题模式多色静态渐变
- 需求：5个主题模式替换为设计图多色渐变
- reader agent 分析 7 张效果图，提取 RGB 值
- 配色方案：运动(5色)/浪漫(5色)/冥想(4色)/森林(3色)/奇幻(4色)
- `Effect_Wave()` 重写：纯整数多段线性插值，无浮点
- `mode_control.c` 主题分支从 20 行静态渐变改为 1 行 `Effect_Wave()` 调用
- 涉及文件：LED.c, LED.h, mode_control.c

#### 车机模拟器 UI 回弹修复
- 问题：快速切换主题后点"自定义"，UI 闪回主题再切回自定义
- 根因：BLE 写入队列竞态 + `onStateSync` 无条件用 State2 覆盖 UI
- 固件侧无问题：State2 合并/冷却/去重均正常
- 修复：`_guardColorMode` 守卫机制
  - 用户切换 tab/theme 时设置期望 mode
  - `onStateSync` 中 color_mode 不匹配 → 跳过 color_mode 更新
  - 3秒超时自动清除
- 关键：守卫 `return` 不能跳出整个 `onStateSync`
- 涉及文件：car_simulator_ui.html

### 会话4：竞速模式 (MODE_SPEED) 实现

#### 协议分析
- 客户提供2张协议截图：State Group1 Service 新增 Race Mode (UUID 0x0199) + Flicker Frequency (UUID 0x01AA)
- 4组速度模式效果图分析：流星灯/双色渐变扫描/三色渐变流水/双区追逐
- 确认：State2 payload 扩展到 18 字节

#### 实现
- **mode_control.h**: MODE_SPEED 枚举、SpeedEffectType 枚举、LightPayload_t 扩展 18B
- **modestate1_service.h/c**: CHAR5/CHAR6 GATT 服务扩展（UUID/变量/属性表/回调/Notify）
- **LED.h/c**: 4个速度效果函数（.highcode，纯整数运算，tick_divider 帧率控制）
- **mode_control.c**: DataFlash v0x03 迁移、LoadState/SaveState 扩展、RGB_Effects_Update + MODE_SPEED、OnUserAction 循环更新
- **peripheral.c**: State2 18B payload、32B 帧、向后兼容解析、CHAR5/CHAR6 ChangeCB + Notify + echo

#### 向后兼容
- State2 解析同时支持旧帧(16B payload, 30B)和新帧(18B payload, 32B)
- DataFlash v0x02→v0x03 自动迁移，新字段默认 0

#### 待验证
- MRS IDE 编译（CLI 工具链版本不匹配）
- 硬件验证4种速度效果
- 左右灯竞速参数同步
