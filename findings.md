# 研究发现

## 2026-05-28 滑动触摸条问题深度分析

### SG3259M 触摸芯片行为特征

**滑动过渡期间的 I2C 输出序列**：
```
有效单键(如 fine=11) → 无效多键组合(0x3B=5键) → 0x00 → 有效单键(如 fine=2)
```

多键组合类型：
- 相邻三键（如 0x19=KEY_3+KEY_4+KEY_5）→ 可映射到中间键位置
- 相邻四键（如 0x1F=KEY_2~KEY_5）→ 可映射到中间两键中点
- 非相邻多键（如 0x3B=KEY_1+KEY_2+KEY_5+KEY_6）→ 噪声，应忽略

**手指滑动时的典型日志**：
```
press(fine=3) → DIAG: kv=0x00 → release     ← 100-200ms
press(fine=2) → DIAG: kv=0x00 → release     ← 100-200ms
press(fine=3) → DIAG: kv=0x00 → release     ← 100-200ms
```
每次按压位置略有不同（手指在移动），但位置变化很小（相邻键±1半步）。

### 根因总结

| 问题 | 根因 | 修复 |
|------|------|------|
| SLIDE不触发 | SG3259M过渡返回0x00/多键组合，位置追踪断裂 | 多键映射+pos=0保留debounce |
| 快速滑动不触发 | debounce_cnt被反复重置，到不了阈值3 | 阈值3→2 |
| 噪声误触SLIDE | MIN_SLIDE_DISPLACEMENT=1太敏感 | 保持为2 |
| 长按误触SLIDE | 手指微抖触发位移1半步的SLIDE | timer<550ms守卫 |
| 连续滑动被阻断 | timer超过550ms后SLIDE检测被禁用 | SLIDE触发时timer=0 |
| 滑动后误触双击 | press_moved在新按压时被清零 | 跨按压保留press_moved |
| 上滑触发下滑 | 锚点被debounce位置拉走 | 移除debounce锚点更新 |
| 双击窗口太短 | 80ms窗口+100ms release确认=无窗口 | 改为120ms |

### 关键设计决策

1. **跨按压SLIDE检测**：SG3259M将滑动拆成多次press/release。传统"单按压内位移检测"无法工作。新增机制：记录松手位置，下次按压时比较位移，≥5半步触发SLIDE。

2. **多键组合映射**：标准电容滑动条做法——多键组合=中间位置，不是无效值。扩展KeyToPosFine支持相邻三键/四键映射。

3. **timer守卫+重置**：长按(600ms)期间噪声触发SLIDE的问题，用timer<550ms守卫解决。连续滑动时timer重置为0，防止守卫阻断后续SLIDE。

4. **press_moved生命周期**：从"每次新按压清零"改为"ST_RELEASE超时/DCLICK时清零"。跨按压保留滑动状态，防止滑动后快速再按误触双击。

### 参考资源

标准电容滑动条算法参考：
- Microchip AN1294: Capacitive Touch Slider Design Guide
- TI CapTIvate: Gesture Detection Library
- STM32 TSL: Linear/Rotary Slider Implementation
- 核心做法：质心插值（centroid interpolation）+ 连续位置追踪 + 只过滤非相邻多键

## 2026-05-28 主题模式多色渐变

### 设计图配色（来自 `Hardware/预设颜色的效果图/`）

| 主题 | 色点数 | 渐变色（底→顶） |
|------|--------|----------------|
| 运动赛场 | 5 | 红(0xF20D28) → 黄(0xFFFF00) → 白(0xFFFFFF) → 浅蓝(0x4EC0FB) → 深蓝(0x1552F4) |
| 浪漫节日 | 5 | 金黄(0xFFDE76) → 粉红(0xF299EF) → 紫(0xD572ED) → 蓝紫(0x7671DB) → 深靛蓝(0x3445AD) |
| 冥想山林 | 4 | 米黄(0xF2E4AA) → 浅青(0xDFF8FD) → 青绿(0x71CCB6) → 浅绿(0x88DD92) |
| 自然森林 | 3 | 橙(0xE26630) → 金黄(0xECC241) → 绿(0x25B751) |
| 奇幻绮梦 | 4 | 淡紫(0xE0A2EF) → 青色(0x3FFADE) → 蓝紫(0x5C3EF9) → 深蓝(0x134EEE) |

### 实现方案

- `Effect_Wave()`：纯整数多段线性插值，无浮点运算
- 色点数组 `g_theme_stops[5]` + 色点数 `g_theme_count[5]`
- 25颗LED映射到 0~255 位置，按色点数分段，段内线性插值
- 标记 `.highcode` 保持一致性

## 2026-05-28 车机模拟器 UI 回弹分析

### 现象

快速点击多个主题按钮后点"自定义"tab，UI 闪回主题再切回自定义。

### 根因

BLE 写入队列竞态：
```
快速点主题 → CHAR9=0x03, 0x05, 0x04... (排队)
点"自定义" → CHAR9=0x06 (排在末尾)

固件按序处理：
  0x03 → State2(mode=3) → UI 收到，切回主题 ← 回弹
  0x05 → State2(mode=5) → UI 收到，仍主题
  0x06 → State2(mode=6) → UI 收到，切回自定义
```

### 固件侧验证

- State2 合并（coalesced）正常
- 冷却机制（250ms）正常
- `if(changed)` 去重正常
- CHAR11 渐变色解析正确

### UI 侧修复

`_guardColorMode` 守卫：用户切换 tab/theme 后阻断不匹配的 State2 color_mode 更新。关键：`return` 不能跳出整个 `onStateSync`。

## 2026-06-01 竞速模式 (MODE_SPEED) 协议分析

### 协议截图分析（`Hardware/速度模式蓝牙协议更新/`）

客户提供的协议更新定义了2个新 GATT CHAR，位于 State Group1 Service (0x300B)：

| CHAR | UUID | 值域 | 属性 | 说明 |
|------|------|------|------|------|
| Race Mode | 0x0199 | 0~1 | W/R/N | 竞速模式开关 |
| Flicker Frequency | 0x01AA | 0~3 | W/R/N | 闪烁频率（对应4种灯效） |

### 关键设计决策

1. **不是 run_mode=3**：虽然协议预留了 run_mode=3 给"速度"，但实际协议用独立 CHAR 控制。竞速模式通过 Race Mode CHAR 开关，灯效选择通过 Flicker Frequency CHAR。
2. **State2 扩展到 18 字节**：race_mode + flicker_freq 追加到 State2 payload 末尾。帧总长 30B→32B。
3. **向后兼容**：parse_state2_sync_payload 同时识别旧帧(payloadLen=18, 30B)和新帧(payloadLen=20, 32B)。旧帧解析时新字段默认 0。
4. **DataFlash v0x02→v0x03**：结构体大小不变(102字节)，旧数据自动迁移。

### 速度模式效果图分析（`Hardware/速度模式/1~4/`）

| 组 | 效果 | 颜色 | 亮区 | 运动 |
|---|------|------|------|------|
| 1 | 流星灯 | 暖橙(0xFF,0x78,0) | 12%(3颗) | 短亮区循环流动 |
| 2 | 双色渐变扫描 | 橙+紫渐变 | 100% | 渐变往返扫描 |
| 3 | 三色渐变流水 | 紫→粉→橙 | 100% | 渐变单向流动 |
| 4 | 双区追逐 | 红→橙→黄 | 分区 | 左右半区交替 |
