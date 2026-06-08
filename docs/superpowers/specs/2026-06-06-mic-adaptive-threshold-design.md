# 拾音自适应阈值设计

## 概述

优化 BYD 拾音氛围灯的音频响应效果，解决两个核心问题：
1. **音量适应性差**：不同音量环境（安静 vs 嘈杂）效果差异大
2. **响应不够灵敏**：音乐变化时灯效反应迟钝

**约束**：保持灯珠数量变化的视觉逻辑不变，仅优化信号处理链路。

## 问题分析

### 当前实现（LED.c:893-995）

```
ADC采样(8kHz) → 软件增益(100x) → EMA平滑(α=60%) → 硬阈值映射(37级) → Attack/Release包络 → 灯珠数量映射
```

### 核心问题：硬阈值映射

当前使用 37 级固定阈值（500-3200）：

```c
if(smooth < 500u) target_index = 0u;
else if(smooth < 550u) target_index = 1u;
// ... 37 级硬编码 ...
else target_index = 36u;
```

**车载环境问题**：
- 发动机/路噪底噪可能在 500-800 范围
- 安静时 target_index 已经是 1-7，灯珠一直在亮
- 小音量音乐变化被底噪淹没，无法区分
- 高音量时（>3200）饱和，无法区分

## 设计方案：动态底噪跟踪 + 自适应阈值

### 核心思路

用滑动窗口最小值估计底噪，阈值基于底噪动态调整，归一化处理后映射到 0-36 级。

### 组件设计

#### 1. 动态底噪估计器

**算法**：快速下降/慢速上升的底噪跟踪

```c
// 状态变量
static uint16_t g_noise_floor = AUDIO_ADC_BASELINE;  // 当前底噪估计

// 每次采样更新
void update_noise_floor(uint16_t raw) {
    if (raw < g_noise_floor) {
        g_noise_floor = raw;  // 快速下降跟踪
    } else if (raw < g_noise_floor + NOISE_GUARD_BAND) {
        g_noise_floor += 1;   // 缓慢上升（保护带内）
    }
    // 超出保护带，不跟踪（那是音乐信号）
}
```

**参数**：
- `NOISE_GUARD_BAND = 50`：保护带宽度，防止音乐信号污染底噪估计
- 跟踪速度：下降快（=1），上升慢（+=1）

#### 2. 自适应阈值映射

**算法**：归一化到 0-255，再映射到 0-36 级

```c
uint8_t adaptive_map(uint16_t raw) {
    // 1. 减去底噪
    uint16_t above_noise = (raw > g_noise_floor) ? (raw - g_noise_floor) : 0;
    
    // 2. 动态范围（底噪到最大值）
    uint16_t dynamic_max = AUDIO_ADC_MAX - g_noise_floor;
    if (dynamic_max < MIN_DYNAMIC_RANGE) dynamic_max = MIN_DYNAMIC_RANGE;
    
    // 3. 归一化到 0-255
    uint16_t normalized = (uint16_t)((uint32_t)above_noise * 255u / dynamic_max);
    if (normalized > 255) normalized = 255;
    
    // 4. 映射到 0-36 级
    return (uint8_t)(normalized * 36u / 255u);
}
```

**参数**：
- `AUDIO_ADC_MAX = 4095`：ADC 最大值
- `MIN_DYNAMIC_RANGE = 500`：最小动态范围，防止底噪估计过高时除零

#### 3. 整合到现有链路

修改 `adc_val_to_rgb_mode()`：

```c
void adc_val_to_rgb_mode(void) {
    // ... ADC 采样 ...
    
    // 新增：更新底噪估计
    update_noise_floor(average);
    
    // 替换：硬阈值 → 自适应映射
    target_index = adaptive_map(average);
    
    // 保留：EMA 平滑 + Attack/Release 包络
    // ... 原有逻辑 ...
}
```

### 参数配置（CONFIG.h）

```c
// 新增配置宏
#ifndef BYD_MIC_NOISE_GUARD_BAND
#define BYD_MIC_NOISE_GUARD_BAND        50u   // 底噪保护带
#endif

#ifndef BYD_MIC_MIN_DYNAMIC_RANGE
#define BYD_MIC_MIN_DYNAMIC_RANGE       500u  // 最小动态范围
#endif
```

### 预期效果

| 场景 | 当前 | 优化后 |
|------|------|--------|
| 安静车内（底噪 600） | 灯珠亮 1-2 颗 | 灯珠灭（归零） |
| 小音量音乐（800） | 灯珠亮 3-4 颗（被底噪淹没） | 灯珠亮 5-8 颗（归一化后） |
| 大音量音乐（2000） | 灯珠亮 20 颗 | 灯珠亮 20 颗（相对底噪） |
| 车速变化（底噪 500→800） | 效果突变 | 自适应调整 |

### RAM 占用

- `g_noise_floor`：2 字节
- 总计：2 字节

## 实现步骤

1. 在 `CONFIG.h` 添加 `BYD_MIC_NOISE_GUARD_BAND` 和 `BYD_MIC_MIN_DYNAMIC_RANGE` 宏
2. 在 `LED.c` 实现 `update_noise_floor()` 函数
3. 在 `LED.c` 实现 `adaptive_map()` 函数
4. 修改 `adc_val_to_rgb_mode()` 调用新函数
5. 编译验证，RAM 占用检查

## 测试计划

1. **单元测试**：验证底噪估计器在不同输入下的行为
2. **集成测试**：在车载环境中测试不同音量下的灯效响应
3. **回归测试**：确保现有功能不受影响
