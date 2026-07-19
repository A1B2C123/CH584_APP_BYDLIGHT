# NTC 温度保护 Halt 恢复设计

**版本**：v1.1

**日期**：2026-07-17

**状态**：已实现，静态验收通过，真机验收待完成

**适用工程**：CH584_APP_BYDLIGHT_V00_SRC

## 1. 背景与问题

设备在温度保护触发后关闭 RGB 电源，通过 RTC 每 5 秒唤醒并复测 NTC。现有日志在两次实际 RTC 唤醒后停止，直到人工断电才重新启动。

当前实现从普通 Flash 代码中手工关闭 Flash、切换系统时钟并执行 `__WFI()`，唤醒后还需要继续从 Flash 取指。该流程与沁恒 PM 例程的约束不一致：Flash 未准备好的关键窗口必须在 RAM 中执行。项目已有官方 `LowPower_Halt()`，该函数位于 `.highcode`，会保存并恢复 Flash 与系统时钟相关寄存器，适合作为本保护路径的唯一 Halt 入口。

同时存在以下一致性问题：

- 正常检测路径叠加 `s_adc_calib_value`，Halt 复测路径没有叠加，触发和恢复使用的 ADC 标尺不一致。
- 日志写的是热恢复 `>=`、冷恢复 `<=`，代码实际使用 `>` 和 `<`。
- 进入循环后的首次主动检查被打印为 `HALT WAKE`，容易把它误认为一次 RTC 唤醒。
- RTC 周期使用硬编码 `160000` 并直接读取 `R32_RTC_CNT_32K`，没有复用 SDK 的稳定读数和周期换算接口。

## 2. 目标与非目标

### 2.1 目标

- 连续达到温度保护去抖次数后，立即关闭 RGB 电源并进入 Halt 保护。
- 保护期间暂停 BLE、TMOS 和普通业务中断，仅允许 RTC 每 5 秒唤醒。
- 每次 RTC 唤醒后使用与正常检测相同的 ADC 配置、平均和校准规则复测温度。
- 温度未恢复时可无限重复 Halt/唤醒，不再卡死在第二次或后续休眠。
- 温度恢复后不复位，恢复进入保护前的中断和 RTC 配置，打开 RGB 电源，并从原调用点返回正常 TMOS 流程。
- 不改变现有过热/过冷触发阈值、采样次数、采样分频和去抖次数。

### 2.2 非目标

- 不修改 NTC 硬件参数和量产温度标定结论。
- 不新增软件复位、看门狗复位或 IAP 跳转作为正常恢复手段。
- 不保证保护期间维持 BLE 连接；连接允许超时，恢复后由原有 BLE/TMOS 流程处理。
- 不修改 OTA A/B、回滚、CRC 或 DataFlash 状态机。
- 不在本次修改中调整测试阈值 `500/520`；量产阈值切换单独验收。

## 3. 方案选择

采用沁恒官方 `LowPower_Halt()`，不采用自写 `.highcode` 休眠函数，也不改为 TMOS 定时轮询。

理由：

- 官方函数已在项目驱动中实现并标记为 `.highcode`。
- 官方函数集中处理 Flash 关闭、Halt、Flash 配置恢复和系统时钟寄存器恢复，避免普通 Flash 代码跨越 Flash 不可用窗口。
- 与自写寄存器流程相比，修改范围更小，也更容易通过 map 和反汇编进行静态验收。
- 用户已确认保护期间允许 BLE 暂停，因此可以关闭非 RTC 中断，消除 Flash 关闭时进入普通 ISR 的风险。

## 4. 组件设计

### 4.1 统一 ADC 采样

在 `HAL/Touch_Key/LED.c` 中增加一个仅供温度保护使用的静态采样函数。该函数负责：

1. 恢复 DET ADC 单通道配置。
2. 丢弃第一次转换。
3. 按 `BYD_TEMP_PROTECT_SAMPLE_COUNT` 多次采样取平均。
4. 叠加 `s_adc_calib_value`。
5. 将结果限制在 `uint16_t` 有效范围内后返回。

正常轮询和 Halt 唤醒复测必须调用同一个函数，避免两条路径再次出现校准差异。

### 4.2 进入保护

保持现有触发条件和去抖逻辑。达到去抖次数后：

1. 置位 `s_temp_shutdown_latched`。
2. 拉低 RGB VCC，清空 RGB 缓冲并发送关灯数据。
3. 保存 `R8_SLP_WAKE_CTRL`、`R8_RTC_MODE_CTRL`、`R32_RTC_TRIG`、`RTCTigFlag` 和当前 PFIC 中断使能状态。
4. 调用 `SYS_DisableAllIrq(&irq_status)` 关闭现有中断。
5. 清 RTC 触发标志，仅重新使能 `RTC_IRQn`。
6. 临时关闭 RTC timer 模式，仅启用 RTC trigger，并将休眠唤醒源设置为 RTC，避免周期 timer、BLE、GPIO 或普通外设中断在 Flash 关闭窗口抢占。

进入保护后不立即打印 `HALT WAKE`。只有 `LowPower_Halt()` 返回并确认完成一次 RTC 唤醒后，才打印该日志。

### 4.3 RTC 与 Halt 循环

每一轮执行以下顺序：

1. 使用 `RTC_TRIGFunCfg(US_TO_RTC(5000000))` 设置约 5 秒后的触发点；该接口内部通过 `RTC_GetCycle32k()` 稳定读取当前 RTC 计数，并处理回绕。
2. 在进入 Halt 前以有限超时等待 UART 日志发送完成。
3. 调用 `.highcode` 中的官方 `LowPower_Halt()`。
4. RTC 中断由现有 `.highcode` 的 `RTC_IRQHandler()` 清除标志并唤醒 CPU。
5. `LowPower_Halt()` 返回后调用 `HSECFG_Current(HSE_RCur_100)`，恢复外部高速时钟额定偏置电流。
6. 统一采样函数复测 ADC，并打印一次真实的 `HALT WAKE`。
7. 未满足恢复条件则回到步骤 1；满足恢复条件则退出循环。

不再在 `LED.c` 中直接写 `R8_FLASH_CTRL`、`R8_FLASH_CFG`、`R8_FLASH_SCK`、`R16_CLK_SYS_CFG` 或直接执行 `__WFI()`。

### 4.4 恢复与状态还原

恢复条件定义与日志保持一致：

- 热端恢复：`adc >= NTC_HOT_ADC_RECOVER`
- 冷端恢复：`adc <= NTC_COLD_ADC_RECOVER`
- 综合正常区间：`adc >= NTC_HOT_ADC_RECOVER && adc <= NTC_COLD_ADC_RECOVER`

恢复顺序：

1. 禁用本次临时启用的 RTC 中断并清 RTC 标志。
2. 恢复进入保护前的 RTC trigger 比较值、模式、软件标志和唤醒源寄存器。
3. 调用 `SYS_RecoverIrq(irq_status)` 恢复进入保护前的中断使能状态。
4. 清除 `s_temp_shutdown_latched` 和 `s_temp_trip_cnt`。
5. 打开 RGB VCC。
6. 打印 `TEMP RECOVERED` 并从 `byd_temp_protect_poll()` 返回。

恢复过程不调用 `SYS_ResetExecute()`，因此日志中不应再次出现 IAP 分区校验、固件版本或 `APP EARLY` 启动信息。

## 5. 异常与边界处理

- RTC 计数回绕由 `RTC_TRIGFunCfg()` 处理，不保留手工加法。
- 温保保护期间独占 RTC trigger，原 RTC timer/trigger 状态在最终恢复时还原。
- ADC 校准后使用有符号中间值，并在转换为 `uint16_t` 前进行上下界限制，避免负校准导致无符号回绕。
- `BYD_TEMP_PROTECT_SAMPLE_COUNT` 必须处于 `1..255`，非法配置在编译期失败。
- UART 等待必须有超时，禁止因串口异常阻止进入 Halt。
- 保护期间非 RTC 中断保持关闭；每次 RTC 唤醒只执行复测，不临时恢复 BLE/TMOS 中断。
- 所有进入保护前保存的寄存器和中断状态只在最终恢复时还原，避免每轮休眠污染原系统配置。
- 若温度长期不恢复，设备应持续每约 5 秒唤醒复测，RGB 始终断电，不触发自动重启。

## 6. 修改范围

计划修改：

- `HAL/Touch_Key/LED.c`：统一 ADC 采样、替换温保 Halt 循环、修正恢复边界和日志语义。

原则上不修改：

- `HAL/include/CONFIG.h`：保留用户当前测试阈值和日志开关。
- `StdPeriphDriver/CH58x_pwr.c`：直接复用官方实现。
- `HAL/RTC.c`：直接复用现有 `.highcode` 中断处理。
- OTA、IAP、BLE Profile 和 DataFlash 相关源码。

## 7. 验证与验收

### 7.1 静态与构建验证

- A 区完整编译和链接通过，无新增 warning/error。
- B 区重新链接通过，A/B 分区地址和镜像大小不越界。
- map 中 `LowPower_Halt`、`RTC_IRQHandler` 和 `RTC_GetCycle32k` 位于 `.highcode`/RAM 执行区。
- 反汇编确认温保路径调用 `LowPower_Halt`，且 `LED.c` 不再内联手工关 Flash 和 `__WFI()` 序列。
- `git diff --check` 通过。
- 修改影响仅限温度保护调用链；OTA A/B 关键文件不应产生源码差异。

### 7.2 上板功能验收

使用当前测试阈值时，至少完成以下记录：

1. 连续 3 次满足触发条件后 RGB 断电。
2. ADC 未达到恢复阈值时，连续观察至少 10 条 `HALT WAKE`，相邻日志约 5 秒，过程中无卡死、无 IAP/APP 重启日志。
3. 热端 ADC 等于 `NTC_HOT_ADC_RECOVER` 时即可恢复；冷端 ADC 等于 `NTC_COLD_ADC_RECOVER` 时即可恢复。
4. 恢复后出现一次 `TEMP RECOVERED`，RGB 重新供电，TMOS 主循环继续运行。
5. BLE 允许在保护期间断开；恢复后验证可重新广播/连接、收发控制命令。
6. 验证触摸、灯效和麦克风模式恢复正常。
7. 过热和过冷方向分别测试，触发/恢复各不少于 20 轮。
8. 测量 Halt 期间平均功耗，并记录样机、供电、环境和仪表条件。
9. 测试完成后恢复量产阈值，再执行一次触发边界审查和发布宏检查。

### 7.3 OTA 回归

- A 区运行时查询和升级到 B 区流程不变。
- B 区运行时查询和升级到 A 区流程不变。
- 温保修改后至少执行一次正常 OTA、成功标记和再次重启确认，排除 RAM/highcode 布局变化对 A/B 镜像的影响。

## 8. 通过标准与责任边界

软件静态验收通过需要同时满足编译、链接、map、反汇编和差异检查。整机验收通过还必须具备真实设备的连续 RTC 唤醒、恢复、功耗、BLE 重连和双向温度测试日志。

在缺少硬件日志和功耗数据时，只能结论为“代码与静态验证通过，待整机验收”，不能宣称企业级最终验收完成。
