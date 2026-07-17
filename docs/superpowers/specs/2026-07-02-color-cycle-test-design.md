# 单色循环测试模式设计

## 目的

生产/开发测试用的独立灯效模式。开启后所有灯珠同色，每秒切换一次颜色，无限循环。用于快速验证灯珠是否正常点亮、颜色通道是否正确。

## 宏定义

```c
/* CONFIG.h — 测试开关区域 */

/* 单色循环测试模式：
 * 1 = 开启，上电后锁定在 7 色循环，忽略所有 BLE/触摸控制
 * 0 = 关闭（默认）
 */
#ifndef BYD_TEST_COLOR_CYCLE_ENABLE
#define BYD_TEST_COLOR_CYCLE_ENABLE         0
#endif
```

## 颜色序列

7 色循环，覆盖所有单通道和双通道组合：

| 索引 | 颜色 | R   | G   | B   |
|------|------|-----|-----|-----|
| 0    | 红   | 255 | 0   | 0   |
| 1    | 绿   | 0   | 255 | 0   |
| 2    | 蓝   | 0   | 0   | 255 |
| 3    | 黄   | 255 | 255 | 0   |
| 4    | 青   | 0   | 255 | 255 |
| 5    | 紫   | 255 | 0   | 255 |
| 6    | 白   | 255 | 255 | 255 |

循环：0→1→2→3→4→5→6→0→...

## 实现

### 1. LED.c — 颜色表和计数器

```c
/* 单色循环测试模式 */
#if (BYD_TEST_COLOR_CYCLE_ENABLE)
static const uint8_t g_cycle_colors[7][3] = {
    {255, 0,   0  },  /* 红 */
    {0,   255, 0  },  /* 绿 */
    {0,   0,   255},  /* 蓝 */
    {255, 255, 0  },  /* 黄 */
    {0,   255, 255},  /* 青 */
    {255, 0,   255},  /* 紫 */
    {255, 255, 255},  /* 白 */
};
static uint8_t  s_cycle_idx = 0;   /* 当前颜色索引 */
static uint16_t s_cycle_cnt = 0;   /* 轮询计数器 */
#endif
```

### 2. LED.c — HalLedUpdate() 中计时

在 `HalLedUpdate()` 开头，`#if (BYD_TEST_COLOR_CYCLE_ENABLE)` 块中：

```c
void HalLedUpdate(void)
{
#if (BYD_TEST_COLOR_CYCLE_ENABLE)
    /* 单色循环测试：每 50ms 计数一次，满 20 次（1 秒）切换颜色 */
    if (++s_cycle_cnt >= 20u)
    {
        s_cycle_cnt = 0u;
        s_cycle_idx = (s_cycle_idx + 1u) % 7u;
    }

    /* 设置所有灯珠为当前颜色 */
    uint32_t c = ((uint32_t)g_cycle_colors[s_cycle_idx][0] << 16)
               | ((uint32_t)g_cycle_colors[s_cycle_idx][1] << 8)
               | ((uint32_t)g_cycle_colors[s_cycle_idx][2]);
    for (uint8_t i = 0; i < RGB_LED_COUNT; i++)
        RGBdataArray[i] = c;

    RGB_Brightness = 1.0f;  /* 固定最大亮度 */
    Setting_25Group_RGB();

    /* 温度保护仍运行 */
#if (BYD_TEMP_PROTECT_ENABLE)
    byd_temp_protect_poll();
#endif
    return;  /* 跳过所有正常灯光逻辑 */
#endif

    /* === 以下为正常模式 === */
#if (BYD_FEATURE_RGB_ENABLE)
#if (BYD_TEMP_PROTECT_ENABLE)
    byd_temp_protect_poll();
#endif
    RGB_Effects_Update();
    Setting_25Group_RGB();
#endif
}
```

### 3. 行为说明

- **上电即锁定**：宏开启后，上电直接进入测试模式，不读取 DataFlash 状态、不等待 BLE 连接
- **BLE 写入忽略**：`RGB_Effects_Update()` 被跳过，所有 GATT 写入的灯光参数无效
- **触摸事件忽略**：灯光控制被短路，触摸事件仍会上报（不影响测试）
- **温度保护保留**：`byd_temp_protect_poll()` 仍在测试路径中运行，过热仍会关灯
- **亮度固定 100%**：不使用 `manual_bright_val`，直接设 `RGB_Brightness = 1.0f`

## 文件变更

| 文件 | 变更 |
|------|------|
| `HAL/include/CONFIG.h` | 新增 `BYD_TEST_COLOR_CYCLE_ENABLE` 宏（默认 0） |
| `HAL/Touch_Key/LED.c` | 新增颜色表 + 计数器，修改 `HalLedUpdate()` |

## 验证

1. 编译：`cd obj && make clean && make -j$(nproc) all`
2. 烧录后观察：灯珠应自动开始 7 色循环，每秒切换一次
3. 温度保护验证：加热 NTC，灯应熄灭
