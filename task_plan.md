# 任务计划：竞速模式 (MODE_SPEED) 实现

## 目标
新增 run_mode=3（竞速模式），包含4种灯效效果。State Group1 Service 新增 Race Mode 和 Flicker Frequency 两个 GATT CHAR。State2 payload 从 16 字节扩展到 18 字节。

## 协议更新

| 新 CHAR | UUID | 值域 | 含义 |
|---------|------|------|------|
| Race Mode | 0x0199 | 0/1 | 竞速开关 |
| Flicker Frequency | 0x01AA | 0~3 | 灯效选择(流星/双色扫描/三色流水/双区追逐) |

State2 payload 扩展：原 16 字节 + race_mode[16] + flicker_freq[17] = 18 字节
帧总长：30B → 32B，payloadLen: 18 → 20

## 修改文件清单

### 1. `APP/include/mode_control.h`
- AmbientLightMode 枚举新增 `MODE_SPEED = 3`
- 新增 SpeedEffectType 枚举（SPEED_EFFECT_METEOR/DUAL_GRADIENT/TRI_FLOW/CHASE）
- 新增 RACE_MODE_OFF/ON、FLICKER_FREQ_MIN/MAX 宏
- LightPayload_t 扩展到 18 字节（新增 race_mode + flicker_freq）

### 2. `Profile/include/modestate1_service.h`
- 新增 MODESTATE1_CHAR5/CHAR6 索引
- 新增 UUID 0x0199/0x01AA
- 新增长度宏 CHAR5_LEN=1, CHAR6_LEN=1
- 新增 Notify/GetNotifyCfg 函数声明

### 3. `Profile/modestate1_service.c`
- 新增 UUID 数组 (char5UUID, char6UUID)
- 新增变量 (Char5Props, Char5Config, Char5[], Char6Props, Char6Config, Char6[])
- GATT 属性表扩展 6 行（CHAR5/CHAR6 各: Declaration + Value + CCCD）
- AddService: InitCharCfg CHAR5/CHAR6
- SetParameter/GetParameter: 新增 CHAR5/CHAR6 case
- WriteAttrCB: 新增 UUID 0x0199/0x01AA 处理（值域校验 0~1 / 0~3）
- ReadAttrCB: 新增 CHAR5/CHAR6 读取
- Notify 函数: CHAR5/CHAR6 Notify + GetNotifyCfg
- HandleConnStatusCB: CCCD 重置 CHAR5/CHAR6

### 4. `HAL/include/LED.h`
- 新增 4 个函数声明

### 5. `HAL/Touch_Key/LED.c`
- 4 个速度效果函数（.highcode）：
  - Effect_Speed_Meteor: 暖橙流星，3颗尾迹，亮度梯度 25%/60%/100%
  - Effect_Speed_DualGradient: 橙紫渐变往返扫描，中心=橙，边缘=紫
  - Effect_Speed_TriFlow: 紫→粉→橙三色渐变单向流水
  - Effect_Speed_Chase: 红→橙→黄双区追逐，左右半区反向
- 公共 tick_divider 控制帧率（flicker_freq 0~3 → 80ms/60ms/40ms/20ms）

### 6. `APP/mode_control.c`
- BydStateStore_t: v0x02→v0x03, payload16→payload18
- state_payload_from_frame/to_frame: 扩展到 18 字节
- LoadState: v0x03 + v0x02 向后兼容迁移
- SaveState: 18 字节 CRC
- ModeControl_Init: race_mode=OFF, flicker_freq=0 默认值
- RGB_Effects_Update: 新增 MODE_SPEED case
- OnUserAction: run_mode 循环加入 MODE_SPEED（测试+正常两处）
- ModeControl_SyncSettings: payload_len 0x0012→0x0014

### 7. `APP/peripheral.c`
- 前向声明: fill_state2_payload_from_runtime(out18[18])
- sync_crc16_payload18: 新增 18 字节 CRC 函数
- parse_state2_sync_payload: 向后兼容 16B/18B 帧
- build_state2_sync_response_frame: 18B payload, 32B 帧
- build_state2_sync_frame: 18B payload
- refresh_state2_read_cache: payload18[18], frameBuf[32]
- notify_state2_sync_snapshot: payload18[18], frameBuf[32]
- fill_state2_payload_from_runtime: 新增 race_mode/flicker_freq
- MODESTATE1ChangeCB CHAR3: syncPayload/appliedPayload 18B, 解析 race_mode/flicker_freq
- MODESTATE1ChangeCB CHAR5/CHAR6: 新增竞速开关/闪烁频率处理
- Char5Notify/Char6Notify: 新增 notify 函数
- CHAR_ECHO_DEFERRED_EVT: 新增 CHAR5/CHAR6 echo 分发

## 向后兼容策略

| 场景 | 处理 |
|------|------|
| 新固件 ↔ 新车机 | 18B payload，竞速参数正常同步 |
| 新固件 ↔ 旧车机 | 旧字段正常，新字段被忽略 |
| 旧灯 ↔ 新车机 | 收到 16B 旧帧，race_mode/flicker_freq 默认 0 |
| DataFlash v0x02 → v0x03 | 自动迁移，新字段置 0，写回 v0x03 |

## 验证方法

1. MRS IDE 编译（CLI 工具链版本不匹配，需 IDE 环境）
2. BLE 测试：CHAR5=0x03 进入竞速，CHAR7=0x00~0x03 切换效果
3. 触摸测试：双击循环 常亮→呼吸→拾音→竞速→常亮
4. 持久化：竞速模式下断电重启恢复
5. State2 同步：左右灯竞速参数同步
