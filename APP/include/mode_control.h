#ifndef MODE_CONTROL_H
#define MODE_CONTROL_H

#include <stdint.h>
#include <stdbool.h>

/*****************************************
 * 一、协议宏定义（固定不变）
 *****************************************/
#define FRAME_HEADER        {0xA9, 0xCE, 0x31}  // 帧头
#define FRAME_VERSION       0x10                // 版本 v1.0
#define BIZ_ID_LIGHT        0x15                // 氛围灯业务ID
#define OPCODE_LIGHT_ALL    0x0001              // 全量配置指令(大端)
#define FRAME_TAIL          0x4E                // 帧尾 

// 氛围灯模式（对应 Mode Select 特性，0-2）
typedef enum {
    MODE_CONSTANT_ON = 0,// 常亮
    MODE_BREATH,        // 呼吸
    MODE_SOUND_PICKUP,  // 拾音
} AmbientLightMode;

// 竞速灯效子模式（对应 flicker_freq 字段）
typedef enum {
    SPEED_EFFECT_METEOR = 0,     // 流星灯
    SPEED_EFFECT_DUAL_GRADIENT,  // 双色渐变扫描
    SPEED_EFFECT_TRI_FLOW,       // 三色渐变流水
    SPEED_EFFECT_CHASE,          // 双区追逐
} SpeedEffectType;

#define RACE_MODE_OFF    0u
#define RACE_MODE_ON     1u
#define FLICKER_FREQ_MIN 0u
#define FLICKER_FREQ_MAX 3u

typedef enum {
    MODE_SOUND_PICKUP_1=0,  // 拾音/音乐(1)：底部->顶部渐显
    MODE_SOUND_PICKUP_2,    // 拾音/音乐(2)：顶部->底部渐显
    MODE_SOUND_PICKUP_3,    // 拾音/音乐(3)：中间->两边渐显
    MODE_SOUND_PICKUP_4     // 拾音/音乐(4)：两边->中间渐显
} AmbientPickupMode;

// 灯效主题（对应 Mode4）
typedef enum {
    LIGHT_EFFECT_SPORTS = 1,   	// 运动
    LIGHT_EFFECT_ROMANTIC,      // 浪漫
    LIGHT_EFFECT_MEDITATION,    // 冥想
    LIGHT_EFFECT_FOREST,        // 森系
    LIGHT_EFFECT_FANTASY,       // 奇幻
    LIGHT_EFFECT_MONOCHROME,    // 单色
    LIGHT_EFFECT_GRADIENT       // 渐变色
} LightEffect;


// 亮度模式
typedef enum {
    BRIGHTNESS_MODE_MANUAL = 0, 
    BRIGHTNESS_MODE_AUTO
} BrightnessMode;

// 触摸行为（Mode8）
typedef enum {
    TOUCH_ACTION_DOUBLE_CLICK = 0,  // 双击：功能切换
    TOUCH_ACTION_LONG_PRESS,         // 长按：打开智慧物联APP设置卡片
    TOUCH_ACTION_No_PRESS, 
} ALLTouchAction;


typedef struct {
    // 基础控制
    uint8_t sleep_switch;       // 0=休眠（关灯） 1=唤醒（亮灯）
    LightEffect color_mode;         // 颜色方式 1-7
    AmbientLightMode run_mode;  // 运行模式 0-2（竞速由 race_mode 独立控制）
    uint8_t light_dir;          // 光效方向(仅拾音) 0-3

    // 亮度控制
    uint8_t auto_bright_switch; // 自动亮度开关 0=关 1=开
    uint8_t auto_bright_val;    // 自动亮度值 0~255
    uint8_t manual_bright_val;  // 手动亮度值 0~255

    // 颜色参数
    uint8_t custom_rgb[3];      // 自定义RGB R/G/B
    uint8_t grad_start_rgb[3];  // 渐变起始RGB
    uint8_t grad_end_rgb[3];    // 渐变结束RGB

    // 竞速模式
    uint8_t race_mode;          // 竞速开关 0=关 1=开
    uint8_t flicker_freq;       // 闪烁频率 0~3
} __attribute__((packed)) LightPayload_t; // 紧凑对齐 18字节

/*****************************************
 * 三、完整协议帧结构体
 *****************************************/
typedef struct {
    // 协议头
    uint8_t  header[3];
    uint8_t  ver;
    uint8_t  biz_id;
    uint8_t  flags;
    uint8_t  seq_id;
    uint16_t opcode;           // 大端序
    uint16_t payload_len;      // 大端序 = payload(18) + crc(2)
    
    // 数据区
    LightPayload_t payload;
    uint16_t crc16;            // 仅对Payload校验
    
    // 帧尾
    uint8_t  tail;
} __attribute__((packed)) LightFrame_t;

typedef struct {
    // 协议头
    uint8_t  header[3];
    uint8_t  ver;
    uint8_t  biz_id;
    uint8_t  flags;
    uint8_t  seq_id;
    uint16_t opcode;           // 大端序
    uint16_t payload_len;      // 大端序 = payload(18) + crc(2)
    
    // 数据区
    ALLTouchAction         touchAction;    // 触摸行为配置
    uint16_t crc16;            // 仅对Payload校验
    
    // 帧尾
    uint8_t  tail;
} __attribute__((packed)) TouchFrame_t;

// 初始化
void ModeControl_Init(void);

// 设置触摸行为配置（Mode9）
void ModeControl_SetTouchAction(ALLTouchAction action);

// 设置触摸滑动条滑动控制（Mode10）
void ModeControl_SetTouchSlide(uint8_t direction, uint8_t steps);

// 左右灯同步设置（State2）
void ModeControl_SyncSettings(LightFrame_t *frame, uint8_t seq);

// 断电记忆：保存/恢复当前氛围灯状态
void ModeControl_SaveState(void);
void ModeControl_LoadState(void);

// 自定义名称持久化
void ModeControl_SetCustomName(const uint8_t *name, uint8_t len);
void ModeControl_GetCustomName(uint8_t *name, uint8_t *len);

// 处理双击/长按等用户操作（根据当前配置执行相应动作）
void ModeControl_OnUserAction(uint8_t eventType, uint8_t slideValue);

#endif