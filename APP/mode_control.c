/*
 * 灯光模式控制：灯效状态机、亮度/颜色/模式管理、DataFlash 持久化。
 * 基于 WCH 原厂模板大幅修改，保留原始版权头。
 */
#include "HAL.h"
#include "peripheral.h"
#include "modegroup1_service.h"
#include "modestate1_service.h"

extern uint16_t crc16_calc(const uint8_t *data, uint16_t len);

extern uint8_t MODEGROUP1Char7[MODEGROUP1_CHAR7_LEN];
 extern uint8_t MODEGROUP1Char5[MODEGROUP1_CHAR5_LEN];
 extern uint8_t MODEGROUP1Char9[MODEGROUP1_CHAR9_LEN];
 extern uint8_t MODEGROUP1Char11[MODEGROUP1_CHAR11_LEN];
 extern uint8_t MODEGROUP1Char13[MODEGROUP1_CHAR13_LEN];
 extern uint8_t MODEGROUP1Char15[MODEGROUP1_CHAR15_LEN];
 extern uint8_t MODEGROUP1Char17[MODEGROUP1_CHAR17_LEN];
  extern uint8_t MODEGROUP1Char19[MODEGROUP1_CHAR19_LEN];

LightFrame_t volatile frame;
TouchFrame_t Tframe;
// 引用 LED 驱动中的全局变量
extern float RGB_Brightness;
extern uint32_t RGBdataArray[RGB_LED_COUNT];

static void modegroup1_encode_color_hex18(const uint8_t in9[9], uint8_t out18[18]);

#define BYD_STATE_STORE_MAGIC   0x42594453u  /* "BYDS" */
#define BYD_STATE_STORE_VER     0x03u
#define CUSTOM_NAME_LEN         72

typedef struct __attribute__((packed)) {
    uint32_t magic;
    uint8_t version;
    uint8_t payload_len;
    uint8_t reserved[2];
    uint8_t payload18[18];
    uint8_t custom_name[CUSTOM_NAME_LEN];
    uint16_t crc16;
    uint8_t reserved2[2];
} BydStateStore_t;

static uint8_t g_custom_name[CUSTOM_NAME_LEN];  /* 运行时缓存 */

static uint16_t state_crc16_modbus(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFFu;
    uint16_t i;
    uint8_t j;
    for(i = 0; i < len; i++)
    {
        crc ^= data[i];
        for(j = 0; j < 8u; j++)
        {
            if(crc & 1u)
                crc = (uint16_t)((crc >> 1) ^ 0xA001u);
            else
                crc >>= 1;
        }
    }
    return crc;
}

static void state_payload_from_frame(uint8_t out18[18])
{
    out18[0]  = frame.payload.sleep_switch;
    out18[1]  = (uint8_t)frame.payload.color_mode;
    out18[2]  = (uint8_t)frame.payload.run_mode;
    out18[3]  = frame.payload.light_dir;
    out18[4]  = frame.payload.auto_bright_switch;
    out18[5]  = frame.payload.auto_bright_val;
    out18[6]  = frame.payload.manual_bright_val;
    out18[7]  = frame.payload.custom_rgb[0];
    out18[8]  = frame.payload.custom_rgb[1];
    out18[9]  = frame.payload.custom_rgb[2];
    out18[10] = frame.payload.grad_start_rgb[0];
    out18[11] = frame.payload.grad_start_rgb[1];
    out18[12] = frame.payload.grad_start_rgb[2];
    out18[13] = frame.payload.grad_end_rgb[0];
    out18[14] = frame.payload.grad_end_rgb[1];
    out18[15] = frame.payload.grad_end_rgb[2];
    out18[16] = frame.payload.race_mode;
    out18[17] = frame.payload.flicker_freq;
}

static void state_payload_to_frame(const uint8_t in18[18])
{
    frame.payload.sleep_switch       = in18[0];
    frame.payload.color_mode         = (LightEffect)in18[1];
    frame.payload.run_mode           = (AmbientLightMode)in18[2];
    frame.payload.light_dir          = in18[3];
    frame.payload.auto_bright_switch = in18[4];
    frame.payload.auto_bright_val    = in18[5];
    frame.payload.manual_bright_val  = in18[6];
    frame.payload.custom_rgb[0]      = in18[7];
    frame.payload.custom_rgb[1]      = in18[8];
    frame.payload.custom_rgb[2]      = in18[9];
    frame.payload.grad_start_rgb[0]  = in18[10];
    frame.payload.grad_start_rgb[1]  = in18[11];
    frame.payload.grad_start_rgb[2]  = in18[12];
    frame.payload.grad_end_rgb[0]    = in18[13];
    frame.payload.grad_end_rgb[1]    = in18[14];
    frame.payload.grad_end_rgb[2]    = in18[15];
    frame.payload.race_mode          = in18[16];
    frame.payload.flicker_freq       = in18[17];
}

void ModeControl_SetCustomName(const uint8_t *name, uint8_t len)
{
    tmos_memset(g_custom_name, 0, CUSTOM_NAME_LEN);
    if(name != NULL && len > 0u)
    {
        if(len > (CUSTOM_NAME_LEN - 1u)) len = CUSTOM_NAME_LEN - 1u;  /* 留1字节给\0 */
        tmos_memcpy(g_custom_name, name, len);
    }
}

void ModeControl_GetCustomName(uint8_t *name, uint8_t *len)
{
    *len = (uint8_t)tmos_strlen((const char *)g_custom_name);
    tmos_memcpy(name, g_custom_name, *len);
    name[*len] = 0;
}

static void modecontrol_refresh_profile_mirror(void)
{
    MODEGROUP1Char5[0] = frame.payload.run_mode;
    MODEGROUP1Char7[0] = frame.payload.light_dir;
    MODEGROUP1Char9[0] = frame.payload.color_mode;

    {
        uint8_t rgb9[9];
        uint8_t hex18[18];

        rgb9[0] = frame.payload.custom_rgb[0];
        rgb9[1] = frame.payload.custom_rgb[1];
        rgb9[2] = frame.payload.custom_rgb[2];
        rgb9[3] = frame.payload.grad_start_rgb[0];
        rgb9[4] = frame.payload.grad_start_rgb[1];
        rgb9[5] = frame.payload.grad_start_rgb[2];
        rgb9[6] = frame.payload.grad_end_rgb[0];
        rgb9[7] = frame.payload.grad_end_rgb[1];
        rgb9[8] = frame.payload.grad_end_rgb[2];

        modegroup1_encode_color_hex18(rgb9, hex18);
        tmos_memset(MODEGROUP1Char11, 0, MODEGROUP1_CHAR11_LEN);
        tmos_memcpy(MODEGROUP1Char11, hex18, 18);
    }

    MODEGROUP1Char13[0] = frame.payload.auto_bright_switch;
    MODEGROUP1Char15[0] = frame.payload.manual_bright_val;
    MODEGROUP1Char17[0] = 0;
    MODEGROUP1Char19[0] = 0x00;
}

static void modegroup1_encode_color_hex18(const uint8_t in9[9], uint8_t out18[18])
{
    static const uint8_t hex_lut[16] = "0123456789abcdef";
    uint8_t i;
    for(i = 0; i < 9u; i++)
    {
        out18[(uint8_t)(i * 2u)] = hex_lut[(uint8_t)(in9[i] >> 4)];
        out18[(uint8_t)(i * 2u + 1u)] = hex_lut[(uint8_t)(in9[i] & 0x0Fu)];
    }
}
// 预设效果配置（写死的颜色和效果）
typedef struct {
    uint8_t r, g, b;
} PresetEffect;

static const PresetEffect g_preset[5] = {
    [LIGHT_EFFECT_SPORTS-1]   = {0xFF, 0x33, 0x00},
    [LIGHT_EFFECT_ROMANTIC-1] = {0xFF, 0x00, 0x33},
    [LIGHT_EFFECT_MEDITATION-1] = {50, 0, 70},
    [LIGHT_EFFECT_FOREST-1]   = {0, 0, 50},
    [LIGHT_EFFECT_FANTASY-1]  = {100, 0, 50},
};

// 应用当前状态到 LED 驱动
void RGB_Effects_Update(void)
{
    if (!frame.payload.sleep_switch)
    {
        // 	  for(uint8_t ii=0; ii<RGB_LED_COUNT; ii++)
        //     {
        //    	 RGBdataArray[ii] = 0;
        //     }
        //   Setting_25Group_RGB(); // 立即关闭所有灯珠
        GPIOA_ResetBits(CH59X_RGB_VCC_ON);

        return;
    }
    else
    {

        GPIOA_SetBits(CH59X_RGB_VCC_ON);
    }

    /* 亮度设置：设备端不区分自动/手动，统一使用 manual_bright_val
     * 车机通过 CHAR15 (0x0014) 写入亮度值，映射到 [最低亮度, 最大亮度]
     * 映射公式：实际亮度 = 最低亮度 + (车机值 * (最大亮度 - 最低亮度) / 100) */
    uint8_t bright = frame.payload.manual_bright_val;
    uint8_t min_bright = (frame.payload.race_mode == RACE_MODE_ON) ? BYD_BRIGHT_MIN_RACE : BYD_BRIGHT_MIN_NORMAL;
    uint8_t mapped = min_bright + (uint8_t)((uint16_t)bright * (BYD_BRIGHT_MAX - min_bright) / 100u);
    RGB_Brightness = (float)mapped / 100.0f;

    // 颜色选择 - 竞速模式跳过（颜色由速度效果函数硬编码）
    if (frame.payload.race_mode != RACE_MODE_ON)
    {
        if (frame.payload.color_mode >= LIGHT_EFFECT_SPORTS &&
            frame.payload.color_mode <= LIGHT_EFFECT_FANTASY)
        {
            Effect_Wave();
        }
        else       //自定义颜色
        {
             if(frame.payload.color_mode==LIGHT_EFFECT_MONOCHROME)
             {
                float ratio;
                unsigned char r,g,b;
                for(uint8_t ii=0; ii<RGB_LED_COUNT; ii++)
                {
                    ratio = (float)ii / (float)RGB_LED_INDEX_MAX;
                    r = frame.payload.custom_rgb[0] + (frame.payload.custom_rgb[0] - frame.payload.custom_rgb[0]) * ratio;
                    g = frame.payload.custom_rgb[1] + (frame.payload.custom_rgb[1] - frame.payload.custom_rgb[1]) * ratio;
                    b = frame.payload.custom_rgb[2] + (frame.payload.custom_rgb[2] - frame.payload.custom_rgb[2]) * ratio;
                    RGBdataArray[ii] = (r<<16)|(g<<8) |(b<<0) ;
                }
             }
             else if(frame.payload.color_mode==LIGHT_EFFECT_GRADIENT)
             {
                float ratio;
                unsigned char r,g,b;
                for(uint8_t ii=0; ii<RGB_LED_COUNT; ii++)
                {
                    ratio = (float)ii / (float)RGB_LED_INDEX_MAX;
                    r = frame.payload.grad_start_rgb[0] + (frame.payload.grad_end_rgb[0] - frame.payload.grad_start_rgb[0]) * ratio;
                    g = frame.payload.grad_start_rgb[1] + (frame.payload.grad_end_rgb[1] - frame.payload.grad_start_rgb[1]) * ratio;
                    b = frame.payload.grad_start_rgb[2] + (frame.payload.grad_end_rgb[2] - frame.payload.grad_start_rgb[2]) * ratio;
                    RGBdataArray[ii] = (r<<16)|(g<<8) |(b<<0) ;
                }
             }
        }
    }

    // 竞速模式由 race_mode 独立控制，优先级高于 run_mode
    if (frame.payload.race_mode == RACE_MODE_ON)
    {
        uint8_t effect = frame.payload.flicker_freq;
        if(effect > 3u) effect = 0u;
        Effect_Speed_TriFlow(effect);
    }
    else switch (frame.payload.run_mode)
    {
	    case MODE_CONSTANT_ON:
	        /* Constant mode keeps the precomputed color result from color_mode stage:
	         * - theme: fixed RGB_LED_COUNT theme palette
	         * - monochrome: fixed single color
	         * - gradient: fixed RGB_LED_COUNT gradient from start/end values
	         */
	        break;

	    case MODE_BREATH:
	        Effect_Breath();
	        break;

	    case MODE_SOUND_PICKUP:
	    {
	        uint8_t pickup_dir = frame.payload.light_dir;
	        /* 枚举值 0~3 对应 4 个拾音方向，BLE 写入已用 &0x03 截断 */
	        if(pickup_dir==MODE_SOUND_PICKUP_1)
	        {
	        	Audio_light_down_To_up();
	        }
	        else if(pickup_dir==MODE_SOUND_PICKUP_2)
	        {
	        	Audio_light_up_To_down();
	        }
	        else if(pickup_dir==MODE_SOUND_PICKUP_3)
	        {
	        	Audio_light_middle_To_side();
	        }
	        else if(pickup_dir==MODE_SOUND_PICKUP_4)
	        {
	        	Audio_light_side_To_middle();
	        }
	    }
	        break;

	    default:
	        break;
    }
}

// 公共接口实现
void ModeControl_Init(void)
{
    memset(&frame, 0, sizeof(frame));

    // ================== 填充参数 ==================
    frame.payload.sleep_switch        = 0x01; // 不休眠
    frame.payload.color_mode          = 0x06; // 单色模式 (LIGHT_EFFECT_MONOCHROME)
    frame.payload.run_mode            = 0x01; // 拾音模式
    frame.payload.light_dir           = 0x01; // 从下至上

    frame.payload.auto_bright_switch  = BRIGHTNESS_MODE_MANUAL; // 默认手动亮度
    frame.payload.auto_bright_val     = 65; // 自动亮度初始值（百分比）
    frame.payload.manual_bright_val   = 65; // 手动亮度初始值（百分比）

    // 自定义红色
    frame.payload.custom_rgb[0] = 0xFF;
    frame.payload.custom_rgb[1] = 0xFF;
    frame.payload.custom_rgb[2] = 0xFF;

    frame.payload.grad_start_rgb[0] = 0xFF;
    frame.payload.grad_start_rgb[1] = 0xFF;
    frame.payload.grad_start_rgb[2] = 0xFF;
    frame.payload.grad_end_rgb[0] = 0xFF;
    frame.payload.grad_end_rgb[1] = 0xFF;
    frame.payload.grad_end_rgb[2] = 0xFF;

    // 渐变：蓝→绿
    memset(frame.payload.grad_start_rgb, 0x00, 3);
    frame.payload.grad_start_rgb[2] = 0xFF;
    frame.payload.grad_end_rgb[1] = 0xFF;

    frame.payload.race_mode    = RACE_MODE_OFF;
    frame.payload.flicker_freq = SPEED_EFFECT_METEOR;

    Tframe.touchAction = TOUCH_ACTION_No_PRESS;

    /* 上电恢复断电前状态（若无有效记录，则保持默认值）。 */
    ModeControl_LoadState();

    /* Read/Notify 对外镜像值刷新。 */
    modecontrol_refresh_profile_mirror();

}

void ModeControl_LoadState(void)
{
#if (BYD_STATE_PERSIST_ENABLE)
    __attribute__((aligned(4))) BydStateStore_t rec;
    uint16_t calc;
    uint8_t valid = 0u;

    tmos_memset(&rec, 0, sizeof(rec));
    EEPROM_READ(BYD_STATE_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));

    BYD_TLOG_PERSIST("Persist load: addr=0x%08lX size=%u magic=0x%08lX ver=%u len=%u crc=0x%04X\n",
                     (unsigned long)BYD_STATE_STORE_ADDR,
                     (unsigned)sizeof(rec),
                     (unsigned long)rec.magic,
                     (unsigned)rec.version,
                     (unsigned)rec.payload_len,
                     (unsigned)rec.crc16);

    if(rec.magic == BYD_STATE_STORE_MAGIC && rec.payload_len == 18u)
    {
        if(rec.version == 0x03u)
        {
            /* v0x03: CRC 覆盖 payload18 + custom_name */
            calc = state_crc16_modbus((const uint8_t *)rec.payload18, 18u + CUSTOM_NAME_LEN);
            if(rec.crc16 == calc)
            {
                state_payload_to_frame(rec.payload18);
                tmos_memcpy(g_custom_name, rec.custom_name, CUSTOM_NAME_LEN);
                valid = 1u;
                BYD_TLOG_PERSIST("Persist v0x03 restore OK: name=%s\n", g_custom_name);
            }
        }
    }
    else if(rec.magic == BYD_STATE_STORE_MAGIC && rec.payload_len == 16u)
    {
        if(rec.version == 0x02u)
        {
            /* v0x02: CRC 覆盖 payload16 + custom_name，迁移到 v0x03 */
            calc = state_crc16_modbus((const uint8_t *)rec.payload18, 16u + CUSTOM_NAME_LEN);
            if(rec.crc16 == calc)
            {
                /* 前16字节有效，后2字节(race_mode/flicker_freq)已由 memset 清零 */
                state_payload_to_frame(rec.payload18);
                tmos_memcpy(g_custom_name, rec.custom_name, CUSTOM_NAME_LEN);
                valid = 1u;
                ModeControl_SaveState();  /* 迁移写回 v0x03 */
                BYD_TLOG_PERSIST("Persist v0x02→v0x03 migrate OK\n");
            }
        }
        else if(rec.version == 0x01u)
        {
            /* v0x01: CRC 仅覆盖前16字节，迁移为 v0x03 */
            calc = state_crc16_modbus((const uint8_t *)rec.payload18, 16u);
            if(rec.crc16 == calc)
            {
                state_payload_to_frame(rec.payload18);
                tmos_memset(g_custom_name, 0, CUSTOM_NAME_LEN);
                valid = 1u;
                BYD_TLOG_PERSIST("Persist v0x01 migrate -> v0x03\n");
                ModeControl_SaveState();  /* 迁移写回 */
            }
        }
    }

    if(valid)
    {
        if(frame.payload.color_mode < LIGHT_EFFECT_SPORTS || frame.payload.color_mode > LIGHT_EFFECT_GRADIENT)
            frame.payload.color_mode = LIGHT_EFFECT_MONOCHROME;
        if(frame.payload.run_mode > MODE_SOUND_PICKUP)
            frame.payload.run_mode = MODE_CONSTANT_ON;
        if(frame.payload.light_dir > MODE_SOUND_PICKUP_4)
            frame.payload.light_dir = MODE_SOUND_PICKUP_1;
        if(frame.payload.race_mode > RACE_MODE_ON)
            frame.payload.race_mode = RACE_MODE_OFF;
        if(frame.payload.flicker_freq > FLICKER_FREQ_MAX)
            frame.payload.flicker_freq = SPEED_EFFECT_METEOR;
        if(frame.payload.auto_bright_switch > BRIGHTNESS_MODE_AUTO)
            frame.payload.auto_bright_switch = BRIGHTNESS_MODE_MANUAL;
        if(frame.payload.auto_bright_val > 100u)
            frame.payload.auto_bright_val = 100u;
        if(frame.payload.manual_bright_val > 100u)
            frame.payload.manual_bright_val = 100u;
        BYD_TLOG_PERSIST("Persist restore OK: mode=%u color=%u dir=%u bright(M/A)=%u/%u auto_sw=%u\n",
                         (unsigned)frame.payload.run_mode, (unsigned)frame.payload.color_mode,
                         (unsigned)frame.payload.light_dir,
                         (unsigned)frame.payload.manual_bright_val, (unsigned)frame.payload.auto_bright_val,
                         (unsigned)frame.payload.auto_bright_switch);

        /* 同步 GATT 属性，确保 JSON 读取返回正确值 */
        {
            uint8_t vb = frame.payload.sleep_switch & 0x01;
            MODESTATE1_SetParameter(MODESTATE1_CHAR1, 1, &vb);
        }
        {
            uint8_t rm = frame.payload.race_mode & 0x01;
            MODESTATE1_SetParameter(MODESTATE1_CHAR5, 1, &rm);
        }
        {
            uint8_t ff = frame.payload.flicker_freq & 0x03;
            MODESTATE1_SetParameter(MODESTATE1_CHAR6, 1, &ff);
        }
    }
    else
    {
        const char *reason = "unknown";
        if(rec.magic != BYD_STATE_STORE_MAGIC)
            reason = "magic_mismatch";
        else if(rec.payload_len != 18u && rec.payload_len != 16u)
            reason = "length_mismatch";
        else if(rec.version != 0x01u && rec.version != 0x02u && rec.version != 0x03u)
            reason = "version_unknown";
        else
            reason = "crc_mismatch";
        BYD_TLOG_PERSIST("Persist restore skip: reason=%s\n", reason);
    }
#endif
}

void ModeControl_SaveState(void)
{
#if (BYD_STATE_PERSIST_ENABLE)
    PRINT("[SAVE] ModeControl_SaveState: ENTER, color=%u run=%u bright=%u\n",
          (unsigned)frame.payload.color_mode, (unsigned)frame.payload.run_mode, (unsigned)frame.payload.manual_bright_val);
    __attribute__((aligned(4))) BydStateStore_t rec;
    __attribute__((aligned(4))) BydStateStore_t verify;
    uint16_t verifyCalc;

    tmos_memset(&rec, 0, sizeof(rec));
    tmos_memset(&verify, 0, sizeof(verify));
    rec.magic = BYD_STATE_STORE_MAGIC;
    rec.version = BYD_STATE_STORE_VER;
    rec.payload_len = 18u;
    state_payload_from_frame(rec.payload18);
    tmos_memcpy(rec.custom_name, g_custom_name, CUSTOM_NAME_LEN);
    rec.crc16 = state_crc16_modbus((const uint8_t *)rec.payload18, 18u + CUSTOM_NAME_LEN);

    BYD_TLOG_PERSIST("Persist save: mode=%u color=%u name=%s crc=0x%04X\n",
                     (unsigned)frame.payload.run_mode, (unsigned)frame.payload.color_mode,
                     g_custom_name, (unsigned)rec.crc16);

    uint32_t t0 = TMOS_GetSystemClock();
    EEPROM_ERASE(BYD_STATE_STORE_ADDR, EEPROM_PAGE_SIZE);
    uint32_t t1 = TMOS_GetSystemClock();
    EEPROM_WRITE(BYD_STATE_STORE_ADDR, (uint32_t *)&rec, sizeof(rec));
    uint32_t t2 = TMOS_GetSystemClock();

    EEPROM_READ(BYD_STATE_STORE_ADDR, (uint32_t *)&verify, sizeof(verify));
    uint32_t t3 = TMOS_GetSystemClock();
    verifyCalc = state_crc16_modbus((const uint8_t *)verify.payload18, 18u + CUSTOM_NAME_LEN);
    PRINT("[SAVE] DONE: erase=%lu write=%lu read=%lu ticks (crc=0x%04X ok=%u)\n",
          (unsigned long)(t1-t0), (unsigned long)(t2-t1), (unsigned long)(t3-t2),
          (unsigned)verify.crc16, (unsigned)(verify.crc16 == verifyCalc));
#endif
}

void ModeControl_SetTouchAction(ALLTouchAction action)
{
	Tframe.touchAction = action;
}

// 设置触摸滑动条滑动控制（Mode10）
void ModeControl_SetTouchSlide(uint8_t direction, uint8_t steps)
{
	int newBright ;
    // direction: 0=下滑, 1=上滑
    // steps: 1~6

    // 根据滑动方向和格数调整亮度
    int delta = (direction == 0) ? -steps : steps;

    if (frame.payload.auto_bright_switch == BRIGHTNESS_MODE_MANUAL)
    {
      newBright = frame.payload.manual_bright_val + delta * 10; // 每格调整10%
    }
    else if (frame.payload.auto_bright_switch == BRIGHTNESS_MODE_AUTO)
    {
    	newBright = frame.payload.auto_bright_val + delta * 10; // 每格调整10%
    }


    if (newBright < 0) newBright = 0;
    if (newBright > 100) newBright = 100;

    uint8_t min_bright = (frame.payload.race_mode == RACE_MODE_ON) ? BYD_BRIGHT_MIN_RACE : BYD_BRIGHT_MIN_NORMAL;

    if (frame.payload.auto_bright_switch == BRIGHTNESS_MODE_MANUAL)
    {
     	frame.payload.manual_bright_val=newBright;
      uint8_t mapped = min_bright + (uint8_t)((uint16_t)newBright * (BYD_BRIGHT_MAX - min_bright) / 100u);
      RGB_Brightness = (float)mapped / 100.0f;
    }
    else if (frame.payload.auto_bright_switch == BRIGHTNESS_MODE_AUTO)
    {
     	frame.payload.auto_bright_val=newBright;
      uint8_t mapped = min_bright + (uint8_t)((uint16_t)newBright * (BYD_BRIGHT_MAX - min_bright) / 100u);
    	RGB_Brightness = (float)mapped / 100.0f;
    }
    PRINT("ModeControl_SetTouchSlide: direction=%d, steps=%d, newBright=%d\n", direction, steps, newBright);
    ModeControl_SaveState();
}

void ModeControl_OnUserAction(uint8_t eventType, uint8_t slideValue)
{
    uint8_t changed = 0;

#if (BYD_TEST_TOUCH_LOCAL_CONTROL)
    /* ---- 测试模式：本地触摸直接控制灯光 ---- */
    if (eventType == TOUCH_EVENT_DOUBLE_CLICK)
    {
        /* 双击：切换灯效主题 运动→浪漫→冥想→森系→奇幻→单色→渐变色→运动 */
        if (frame.payload.color_mode >= LIGHT_EFFECT_GRADIENT)
            frame.payload.color_mode = LIGHT_EFFECT_SPORTS;
        else
            frame.payload.color_mode = (LightEffect)(frame.payload.color_mode + 1);
        changed = 1;
        Peripheral_ReportTouchEvent(TOUCH_EVENT_DOUBLE_CLICK, 0);
    }
    else if (eventType == TOUCH_EVENT_LONG_PRESS)
    {
        /* 长按：切换运行模式 常亮→呼吸→拾音→常亮 */
        if (frame.payload.run_mode == MODE_CONSTANT_ON)
            frame.payload.run_mode = MODE_BREATH;
        else if (frame.payload.run_mode == MODE_BREATH)
            frame.payload.run_mode = MODE_SOUND_PICKUP;
        else
            frame.payload.run_mode = MODE_CONSTANT_ON;
        /* 切换运行模式时自动关闭竞速模式 */
        if (frame.payload.race_mode != RACE_MODE_OFF)
        {
            frame.payload.race_mode = RACE_MODE_OFF;
            MODESTATE1_SetParameter(MODESTATE1_CHAR5, 1, &frame.payload.race_mode);
        }
        changed = 1;
        Peripheral_ReportTouchEvent(TOUCH_EVENT_LONG_PRESS, 0);
    }
    else if (eventType == TOUCH_EVENT_SLIDE_UP || eventType == TOUCH_EVENT_SLIDE_DOWN)
    {
        /* 滑动：改亮度 */
        uint8_t direction = (eventType == TOUCH_EVENT_SLIDE_UP) ? 1 : 0;
        Peripheral_ReportTouchEvent(eventType, slideValue);
        Peripheral_SetTouchSlideData(direction, slideValue);
        ModeControl_SetTouchSlide(direction, slideValue);
    }

#else
    /* ---- 正常模式：原逻辑 ---- */
    if (eventType == 0x04) {  // 双击
        if (Tframe.touchAction == TOUCH_ACTION_DOUBLE_CLICK)
        {
            if(frame.payload.run_mode==MODE_CONSTANT_ON)
            {
                frame.payload.run_mode =MODE_BREATH;
                changed = 1;
            }
            else if(frame.payload.run_mode==MODE_BREATH)
            {
                frame.payload.run_mode =MODE_SOUND_PICKUP;
                changed = 1;
            }
            else
            {
                frame.payload.run_mode =MODE_CONSTANT_ON;
                changed = 1;
            }
            /* 切换运行模式时自动关闭竞速模式 */
            if (changed && frame.payload.race_mode != RACE_MODE_OFF)
            {
                frame.payload.race_mode = RACE_MODE_OFF;
                MODESTATE1_SetParameter(MODESTATE1_CHAR5, 1, &frame.payload.race_mode);
            }
        }
        Peripheral_ReportTouchEvent(TOUCH_EVENT_DOUBLE_CLICK, 0);
    }
    else if (eventType == 0x05) { // 长按
        if (Tframe.touchAction == TOUCH_ACTION_LONG_PRESS)
        {
            if(frame.payload.run_mode==MODE_SOUND_PICKUP)
            {
                if(frame.payload.light_dir==MODE_SOUND_PICKUP_1)
                {
                    frame.payload.light_dir=MODE_SOUND_PICKUP_2;
                    changed = 1;
                }
                else if(frame.payload.light_dir==MODE_SOUND_PICKUP_2)
                {
                    frame.payload.light_dir=MODE_SOUND_PICKUP_3;
                    changed = 1;
                }
                else if(frame.payload.light_dir==MODE_SOUND_PICKUP_3)
                {
                    frame.payload.light_dir=MODE_SOUND_PICKUP_4;
                    changed = 1;
                }
                else
                {
                    frame.payload.light_dir=MODE_SOUND_PICKUP_1;
                    changed = 1;
                }
            }
            BYD_TLOG_TOUCH("Long press: open app card\n");
        }
        Peripheral_ReportTouchEvent(TOUCH_EVENT_LONG_PRESS, 0);
    }
    else if (eventType == 0x06 || eventType == 0x07)
    {
        uint8_t direction = (eventType == TOUCH_EVENT_SLIDE_UP) ? 1 : 0;
        Peripheral_ReportTouchEvent((eventType == 0x06) ? TOUCH_EVENT_SLIDE_UP : TOUCH_EVENT_SLIDE_DOWN, slideValue);
        Peripheral_SetTouchSlideData(direction, slideValue);
    }
#endif

    if(changed)
        ModeControl_SaveState();
}

// 左右灯同步设置（State2） //外面调用 ModeControl_SyncSettings(&frame, 0x01);
void ModeControl_SyncSettings(LightFrame_t *frame, uint8_t seq)
{
    // 1. 固定头
    memcpy(frame->header, (uint8_t[])FRAME_HEADER, 3);
    frame->ver      = FRAME_VERSION;
    frame->biz_id   = BIZ_ID_LIGHT;
    frame->flags    = 0x00;         // 无应答、不加密
    frame->seq_id   = seq;          // 自增序号
    frame->opcode   = OPCODE_LIGHT_ALL;
    frame->payload_len = 0x0014;    // 18+2=20 (大端)

    // 2. 自动计算CRC
    frame->crc16 = crc16_calc((uint8_t*)&frame->payload, sizeof(LightPayload_t));

    // 3. 帧尾
    frame->tail = FRAME_TAIL;
}
