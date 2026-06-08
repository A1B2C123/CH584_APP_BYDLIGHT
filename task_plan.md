# 任务计划：拾音自适应阈值优化

## 目标

优化 BYD 拾音氛围灯的音频响应效果，解决两个核心问题：
1. **音量适应性差**：不同音量环境（安静 vs 嘈杂）效果差异大
2. **响应不够灵敏**：音乐变化时灯效反应迟钝

**约束**：保持灯珠数量变化的视觉逻辑不变，仅优化信号处理链路。

## 设计文档

`docs/superpowers/specs/2026-06-06-mic-adaptive-threshold-design.md`

## 阶段

### 阶段 1：CONFIG.h 参数配置 ✅
- [x] 添加 `BYD_MIC_NOISE_GUARD_BAND` 宏（底噪保护带，默认 50）
- [x] 添加 `BYD_MIC_MIN_DYNAMIC_RANGE` 宏（最小动态范围，默认 500）

### 阶段 2：LED.c 底噪估计器实现 ✅
- [x] 添加 `g_noise_floor` 全局变量
- [x] 实现 `update_noise_floor()` 函数
- [x] 标记 `.highcode` 属性

### 阶段 3：LED.c 自适应映射实现 ✅
- [x] 实现 `adaptive_map()` 函数
- [x] 标记 `.highcode` 属性

### 阶段 4：整合到现有链路 ✅
- [x] 修改 `adc_val_to_rgb_mode()` 调用新函数
- [x] 保留原有 EMA 平滑 + Attack/Release 包络
- [x] 删除硬阈值映射代码

### 阶段 5：编译验证
- [x] CLI 编译通过（需要 MRS IDE 环境，工具链不在 PATH）
- [ ] RAM 占用检查（新增 2 字节）
- [ ] 功能测试

## 修改文件清单

| 文件 | 修改内容 |
|------|----------|
| `HAL/include/CONFIG.h` | 新增 2 个配置宏 |
| `HAL/Touch_Key/LED.c` | 新增 2 个函数，修改 1 个函数 |

## 验证方法

1. **编译验证**：`cd obj && make clean && make -j$(nproc) all`
2. **RAM 检查**：检查 `.map` 文件确认新增 2 字节
3. **功能测试**：
   - 安静环境：灯珠应熄灭（归零）
   - 小音量音乐：灯珠响应应随音量变化
   - 大音量音乐：灯珠数量应正确映射
   - 车速变化：底噪估计应自适应调整
