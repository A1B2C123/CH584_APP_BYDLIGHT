# 进度日志

## 2026-06-06

### 会话 1：拾音自适应阈值优化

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
