/********************************** (C) COPYRIGHT *******************************
 * File Name          : LED.c
 * Author             : WCH
 * Version            : V1.2
 * Date               : 2022/01/18
 * Description        :
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/




/* 头文件包含 */
#include "HAL.h"
#include "mode_control.h"
#include <math.h>  /* powf() for Gamma correction in breath effect */
uint16_t Audio_Single_change = 0;  //??led??????λ?? Audio_Single????1
float RGB_Brightness = 1.0f;     //????
uint8_t rgb_color_mode_index = 6;     //audio
uint32_t RGBdataArray[25]={0};
void adc_val_to_rgb_mode(void);
extern LightFrame_t volatile frame;

/* JJJ-P2-50505V12MA25-Y010 datasheet:
 * Trst (reset low) minimum is 80us.
 * Keep a generous margin for different CPU clocks / compiler builds.
 */
#define WS2812_RESET_HOLD_NOPS   6000u
#define WS2812_TX_FRAME_REPEAT   1u
/* Software gain for microphone effect.
 * 100x is very aggressive and may saturate quickly.
 */
#define AUDIO_ADC_BASELINE       500u
#define AUDIO_EFFECT_GAIN        ((uint16_t)BYD_MIC_EFFECT_GAIN)

uint8_t RGB_Color_Tab[37][3] = {
{0, 0,   255},
{0, 0,   230},
{0, 0,   205},
{0, 0,   180},
{0, 0,   155},
{0, 0,   130},
{0, 0,   105},
{0, 0,    80},
{0, 0,    55},
{0, 0,    30},
{0, 30,    0},
{0, 55,    0},
{0, 80,    0},
{0, 105,   0},
{0, 130,   0},
{0, 155,   0},
{0, 180,   0},
{0, 205,   0},
{0, 230,   0},
{30, 0,    0},
{55, 0,    0},
{80, 0,    0},
{105, 0,   0},
{130, 0,   0},
{155, 0,   0},
{180, 0,   0},
{205, 0,   0},
{230, 0,   0},
{230, 30,  0},
{205, 55,  0},
{180, 80,  0},
{155, 105, 0},
{130, 130, 0},
{105, 155, 0},
{80, 180,  0},
{55, 205,  0},
{30, 230,  0}	
};

#if (BYD_TEMP_PROTECT_ENABLE)
static uint8_t s_temp_trip_cnt;
static uint8_t s_temp_sample_div;
static uint8_t s_temp_shutdown_latched;

static uint8_t byd_temp_det_trip(uint16_t adc)
{
    uint32_t r_ntc;
    uint32_t denom;

    if(adc >= 4095u)
    {
        /* Saturated high -> equivalent to extremely high NTC resistance (very cold). */
        r_ntc = 0xFFFFFFFFu;
    }
    else
    {
        denom = (uint32_t)(4095u - adc);
        if(denom == 0u)
            return 1u;
        r_ntc = ((uint32_t)BYD_TEMP_PULLUP_RES_OHM * (uint32_t)adc) / denom;
    }

    /* Hot end: resistance decreases; Cold end: resistance increases. */
    if(r_ntc <= (uint32_t)BYD_TEMP_HOT_RES_OHM)
        return 1u;
    if(r_ntc >= (uint32_t)BYD_TEMP_COLD_RES_OHM)
        return 1u;
    return 0u;
}

static void byd_temp_protect_poll(void)
{
    uint16_t adc_det;
    uint8_t trip;

    if(s_temp_shutdown_latched)
        return;

    if(++s_temp_sample_div < (uint8_t)BYD_TEMP_PROTECT_SAMPLE_DIV)
        return;
    s_temp_sample_div = 0u;

    GPIOA_ModeCfg(CH59X_DET_PIN, GPIO_ModeIN_Floating);
    ADC_ExtSingleChSampInit(SampleFreq_8, ADC_PGA_0);
    ADC_ChannelCfg(CH59X_DET_CH);
    adc_det = ADC_ExcutSingleConver();

#if (BYD_TEMP_PROTECT_LOG_ENABLE)
    {
        uint32_t r_ntc_dbg = 0;
        uint32_t denom_dbg = (uint32_t)(4095u - adc_det);
        if(denom_dbg != 0u)
            r_ntc_dbg = ((uint32_t)BYD_TEMP_PULLUP_RES_OHM * (uint32_t)adc_det) / denom_dbg;
        PRINT("TEMP DET: adc=%u ntc_r=%u ohm trip=%u cnt=%u\n",
              (unsigned)adc_det, (unsigned)r_ntc_dbg, (unsigned)trip, (unsigned)s_temp_trip_cnt);
    }
#endif

    trip = byd_temp_det_trip(adc_det);
    if(trip)
    {
        if(s_temp_trip_cnt < 0xFFu)
            s_temp_trip_cnt++;
    }
    else
    {
        s_temp_trip_cnt = 0u;
    }

    if(s_temp_trip_cnt < (uint8_t)BYD_TEMP_PROTECT_DEBOUNCE_CNT)
        return;

    s_temp_shutdown_latched = 1u;
#if (BYD_TEMP_PROTECT_LOG_ENABLE)
    PRINT("TEMP PROTECT: trip shutdown, adc_det=%u cnt=%u\n",
          (unsigned)adc_det, (unsigned)s_temp_trip_cnt);
#endif

    /* Cut RGB power first to guarantee lamp-off behavior. */
    GPIOA_ResetBits(CH59X_RGB_VCC_ON);
    tmos_memset(RGBdataArray, 0, sizeof(RGBdataArray));
    Setting_25Group_RGB();

#if (BYD_TEMP_PROTECT_SHUTDOWN_ENABLE)
    /* Enter shutdown mode after thermal trip. */
    LowPower_Shutdown(0);
    while(1)
    {
        LowPower_Shutdown(0);
    }
#endif
}
#endif

/***************************************************************************************************
 *                                            FUNCTIONS - API
 ***************************************************************************************************/
__attribute__((section(".highcode")))
void Send_A_bit(u8 VAL)
{
#if (BYD_RGB_LED_TYPE == 0)
    /* ===== 原始WS2812B(5050)硬编码时序 — 未修改 ===== */
    switch(VAL)
    {
        case 1:
        GPIOA_SetBits(CH59X_RGB_DI);
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
        GPIOA_ResetBits(CH59X_RGB_DI);
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
            break;

        case 0:
        GPIOA_SetBits(CH59X_RGB_DI);
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop();
        GPIOA_ResetBits(CH59X_RGB_DI);
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop();
            break;

        default:
            break;
    }
#else
    /* ===== 可配置时序(4020/SK6812/TM1814等) ===== */
    switch(VAL)
    {
        case 1:
        GPIOA_SetBits(CH59X_RGB_DI);
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
        #if (RGB_T1H_NOPS > 10)
         { volatile uint8_t _i; for(_i=0; _i<(RGB_T1H_NOPS-10); _i++) __nop(); }
        #endif
        GPIOA_ResetBits(CH59X_RGB_DI);
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
        #if (RGB_T1L_NOPS > 10)
         { volatile uint8_t _j; for(_j=0; _j<(RGB_T1L_NOPS-10); _j++) __nop(); }
        #endif
            break;

        case 0:
        GPIOA_SetBits(CH59X_RGB_DI);
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
        #if (RGB_T0H_NOPS > 10)
         { volatile uint8_t _k; for(_k=0; _k<(RGB_T0H_NOPS-10); _k++) __nop(); }
        #endif
        GPIOA_ResetBits(CH59X_RGB_DI);
                    __nop(); __nop(); __nop(); __nop(); __nop();
                    __nop(); __nop(); __nop(); __nop(); __nop();
        #if (RGB_T0L_NOPS > 10)
         { volatile uint8_t _m; for(_m=0; _m<(RGB_T0L_NOPS-10); _m++) __nop(); }
        #endif
            break;

        default:
            break;
    }
#endif
}

//发送24位字符（包含RGB信息各8位）*/
__attribute__((section(".highcode")))
void Send_8bits(u8 dat)        
{
//    u8 count1;               //位计数器，单字节为8位
  
    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               //数据右移，下一个位的数据,若高位先发则dat<<=1

    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               //数据右移，下一个位的数据,若高位先发则dat<<=1

    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               //数据右移，下一个位的数据,若高位先发则dat<<=1
      
    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               //数据右移，下一个位的数据,若高位先发则dat<<=1  
      
    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               //数据右移，下一个位的数据,若高位先发则dat<<=1

    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               //数据右移，下一个位的数据,若高位先发则dat<<=1

    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               //数据右移，下一个位的数据,若高位先发则dat<<=1
      
    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               //数据右移，下一个位的数据,若高位先发则dat<<=1                 
}

/* Keep WS2812 DI low long enough for frame latch/reset (>50us). */
__attribute__((section(".highcode")))
static void WS2812_ResetLowHold(void)
{
    GPIOA_ResetBits(CH59X_RGB_DI);
#if (BYD_RGB_LED_TYPE == 0)
    /* Keep reset low time explicit and stable across compiler/clock changes. */
    mDelayuS(100);
#else
    mDelayuS(RGB_RESET_US);
#endif
}

/* Prebuilt RGB bytes to keep WS2812 send path jitter-free. */
uint8_t g_ws2812_tx_rgb[25][3];

__attribute__((section(".highcode")))
static void WS2812_SendFrameOnce(void)
{
    uint8_t ii;
    for(ii = 0; ii < 25; ii++)
    {
        /* WS2812 stream must stay continuous: do not do heavy math inside this loop. */
        Send_8bits(g_ws2812_tx_rgb[ii][0]);  // R
        Send_8bits(g_ws2812_tx_rgb[ii][1]);  // G
        Send_8bits(g_ws2812_tx_rgb[ii][2]);  // B
    }
}


__attribute__((section(".highcode")))
void Setting_25Group_RGB(void)  //RGB
{
    uint8_t ii;
    float br;

    /* Stage 1: precompute RGB bytes outside IRQ-off critical section. */
    br = RGB_Brightness;
    if(br < 0.0f)
        br = 0.0f;
    if(br > 1.0f)
        br = 1.0f;
    for(ii = 0; ii < 25; ii++)
    {
        uint32_t grb = RGBdataArray[ii];
        uint8_t g = (grb >> 16) & 0xFF;
        uint8_t r = (grb >> 8) & 0xFF;
        uint8_t b = grb & 0xFF;

        g_ws2812_tx_rgb[ii][0] = (uint8_t)((float)r * br);
        g_ws2812_tx_rgb[ii][1] = (uint8_t)((float)g * br);
        g_ws2812_tx_rgb[ii][2] = (uint8_t)((float)b * br);
    }

    /* Borrowed stable strategy: do not disable IRQ during RGB update. */
    for(uint8_t pass = 0; pass < WS2812_TX_FRAME_REPEAT; pass++)
    {
        WS2812_ResetLowHold();
        WS2812_SendFrameOnce();
        /* Keep DI low after frame so LEDs latch data deterministically. */
        WS2812_ResetLowHold();
    }
}

////////////////////////////////////////effect/////////////////////////////////////////////////////////////////


//呼吸灯 - V3.0 动态对比度增强版（解决低亮度无呼吸感问题）
__attribute__((section(".highcode")))
void Effect_Breath(void)
{

  static uint8_t breath_val = 0;
	static uint8_t breath_dir = 0;

  if (breath_dir == 0)
  {
      if (breath_val > 0)
      	breath_val--;
      else
      	breath_dir = 1;
  }
  else
  {
      if (breath_val < 255)
      	breath_val++;
      else
      	breath_dir = 0;
  }


   /* ★ V3.0 核心改进：动态对比度增强
    * ================================
    * 问题：V2.0版本在低亮度下呼吸感弱（只变暗了一点）
    * 原因：最小保底5%太高 + Gamma不够激进 → 动态范围被压缩
    *
    * 解决策略（三管齐下）：
    *   1. 降低保底线至 2%（几乎看不见但非零）
    *   2. 使用超增强Gamma (pow(x, 0.333)) 拉大暗部差异
    *   3. 低亮度时自动提升对比度倍率（动态boost）
    */
   {
       float base = RGB_Brightness;
       float wave = (float)breath_val / 255.0f;
       float boost = (float)BYD_BREATH_BRIGHTNESS_BOOST_PCT / 100.0f;

       /* 线性计算 */
       float linear = base * wave * boost;

       /* ★ 改进1：动态对比度增强
        * 当base很低时，自动提高有效boost系数，
        * 确保即使5%的基础亮度也能产生明显的明暗变化。
        *
        * 公式：effective_boost = 1.0 + (1.0 - base) * 2.0
        * - base=1.0(100%) → effective_boost=1.0 (不增强)
        * - base=0.5 (50%)  → effective_boost=2.0 (翻倍)
        * - base=0.1 (10%)  → effective_boost=2.8 (近3倍)
        * - base=0.05(5%)   → effective_boost=2.9 (接近3倍)
        */
       float dynamic_boost = 1.0f + (1.0f - base) * 2.0f;
       float enhanced = linear * dynamic_boost;

       /* ★ 改进2：超激进Gamma校正 (指数0.333 = 1/3)
        * 相比标准Gamma 2.2 (指数0.4545)，使用更强的非线性：
        * - pow(0.01, 0.333) = 0.215  (提升21倍!)
        * - pow(0.001, 0.333) = 0.1 (提升100倍!!)
        *
        * 这让极微弱的信号也能产生可见的变化。
        */
       float gamma_out;
       if(enhanced > 0.0f)
           gamma_out = powf(enhanced, 0.333333f);  /* 1/3 超增强 */
       else
           gamma_out = 0.0f;

       /* ★ 改进3：极低保底 (仅防止完全熄灭)
        * 从5%降到2%，允许更深的暗部，
        * 让呼吸的"低谷"足够暗，形成强烈对比。
        */
       const float MIN_VISIBLE_BRIGHTNESS = 0.02f;  /* 仅2%保底（几乎不可见） */
       if(gamma_out < MIN_VISIBLE_BRIGHTNESS && base > 0.005f)
           gamma_out = MIN_VISIBLE_BRIGHTNESS;

       /* 范围限制 */
       if(gamma_out > 1.0f)
           gamma_out = 1.0f;
       if(gamma_out < 0.0f)
           gamma_out = 0.0f;

       RGB_Brightness = gamma_out;
   }
}

/* ---- Theme multi-color static gradient ---- */

typedef struct { uint8_t r, g, b; } ColorStop_t;

/* 运动赛场: red → yellow → white → light blue → deep blue */
static const ColorStop_t g_sports[] = {
    {0xF2,0x0D,0x28}, {0xFF,0xFF,0x00}, {0xFF,0xFF,0xFF}, {0x4E,0xC0,0xFB}, {0x15,0x52,0xF4}
};
/* 浪漫节日: gold → pink → purple → blue-purple → deep indigo */
static const ColorStop_t g_romantic[] = {
    {0xFF,0xDE,0x76}, {0xF2,0x99,0xEF}, {0xD5,0x72,0xED}, {0x76,0x71,0xDB}, {0x34,0x45,0xAD}
};
/* 冥想山林: cream → ice blue → teal → light green */
static const ColorStop_t g_meditation[] = {
    {0xF2,0xE4,0xAA}, {0xDF,0xF8,0xFD}, {0x71,0xCC,0xB6}, {0x88,0xDD,0x92}
};
/* 奇幻绮梦: light purple → cyan → blue-purple → deep blue */
static const ColorStop_t g_fantasy[] = {
    {0xE0,0xA2,0xEF}, {0x3F,0xFA,0xDE}, {0x5C,0x3E,0xF9}, {0x13,0x4E,0xEB}
};
/* 自然森林: orange → gold → green */
static const ColorStop_t g_forest[] = {
    {0xE2,0x66,0x30}, {0xEC,0xC2,0x41}, {0x25,0xB7,0x51}
};

static const ColorStop_t * const g_theme_stops[5] = {
    g_sports, g_romantic, g_meditation, g_forest, g_fantasy
};
static const uint8_t g_theme_count[5] = { 5, 5, 4, 3, 4 };

__attribute__((section(".highcode")))
void Effect_Wave(void)
{
    const ColorStop_t *stops;
    uint8_t nstops;
    uint8_t i;

    if(frame.payload.color_mode < LIGHT_EFFECT_SPORTS ||
       frame.payload.color_mode > LIGHT_EFFECT_FANTASY)
        return;

    stops = g_theme_stops[frame.payload.color_mode - LIGHT_EFFECT_SPORTS];
    nstops = g_theme_count[frame.payload.color_mode - LIGHT_EFFECT_SPORTS];

    for(i = 0; i < 25u; i++)
    {
        uint16_t pos = (uint16_t)i * 255u / 24u;
        uint16_t seg_len = 255u / (nstops - 1u);
        uint8_t seg = (uint8_t)(pos / seg_len);
        uint16_t frac;
        uint8_t r, g, b;

        if(seg >= nstops - 1u) {
            seg = nstops - 2u;
            frac = 255u;
        } else {
            frac = (pos - (uint16_t)seg * seg_len) * 256u / seg_len;
        }

        r = stops[seg].r + (int16_t)(stops[seg+1].r - stops[seg].r) * (int16_t)frac / 256;
        g = stops[seg].g + (int16_t)(stops[seg+1].g - stops[seg].g) * (int16_t)frac / 256;
        b = stops[seg].b + (int16_t)(stops[seg+1].b - stops[seg].b) * (int16_t)frac / 256;
        RGBdataArray[i] = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    }
}

__attribute__((section(".highcode")))
static uint8_t audio_active_led_count(void)
{
    /* Map 0..36 audio bucket to 0..25 active LEDs.
     * Silence keeps all LEDs off; LEDs light up only when audio level rises.
     */
    uint16_t v = (uint16_t)rgb_color_mode_index;
    uint16_t n = (uint16_t)(v * 25u + 18u);
    return (uint8_t)(n / 36u);
}

__attribute__((section(".highcode")))
static uint32_t pack_rgb(uint8_t r, uint8_t g, uint8_t b)
{
    return ((uint32_t)r << 16) | ((uint32_t)g << 8) | ((uint32_t)b << 0);
}

__attribute__((section(".highcode")))
static uint8_t audio_lerp_u8(uint8_t a, uint8_t b, uint8_t idx, uint8_t max_idx)
{
    int16_t delta = (int16_t)b - (int16_t)a;
    int16_t v = (int16_t)a + (int16_t)((delta * idx) / max_idx);
    if(v < 0)
        v = 0;
    if(v > 255)
        v = 255;
    return (uint8_t)v;
}

__attribute__((section(".highcode")))
static void audio_fill_theme_gradient(uint8_t color_mode, uint32_t out[25])
{
    uint8_t sr = 0u, sg = 0u, sb = 0u;
    uint8_t er = 0u, eg = 0u, eb = 0u;

    switch(color_mode)
    {
        /* Theme colors are fixed in pickup mode: use high-contrast spans for obvious gradients. */
        case LIGHT_EFFECT_SPORTS:     sr = 0xFF; sg = 0x00; sb = 0x00; er = 0x00; eg = 0x00; eb = 0xFF; break; /* red -> blue */
        case LIGHT_EFFECT_ROMANTIC:   sr = 0xFF; sg = 0x00; sb = 0x80; er = 0x00; eg = 0xFF; eb = 0xFF; break; /* pink -> cyan */
        case LIGHT_EFFECT_MEDITATION: sr = 0x00; sg = 0x00; sb = 0xFF; er = 0xFF; eg = 0xFF; eb = 0x00; break; /* blue -> yellow */
        case LIGHT_EFFECT_FOREST:     sr = 0x00; sg = 0xFF; sb = 0x00; er = 0xFF; eg = 0x00; eb = 0xFF; break; /* green -> magenta */
        case LIGHT_EFFECT_FANTASY:    sr = 0x00; sg = 0xFF; sb = 0xFF; er = 0xFF; eg = 0x80; eb = 0x00; break; /* cyan -> orange */
        default:                      sr = 0x30; sg = 0x30; sb = 0x30; er = 0xC0; eg = 0xC0; eb = 0xC0; break;
    }

    for(uint8_t i = 0; i < 25u; i++)
    {
        uint8_t r = audio_lerp_u8(sr, er, i, 24u);
        uint8_t g = audio_lerp_u8(sg, eg, i, 24u);
        uint8_t b = audio_lerp_u8(sb, eb, i, 24u);
        out[i] = pack_rgb(r, g, b);
    }
}

__attribute__((section(".highcode")))
static void audio_fill_custom_gradient(uint32_t out[25], uint8_t sr, uint8_t sg, uint8_t sb, uint8_t er, uint8_t eg, uint8_t eb)
{
    for(uint8_t i = 0; i < 25u; i++)
    {
        uint8_t r = audio_lerp_u8(sr, er, i, 24u);
        uint8_t g = audio_lerp_u8(sg, eg, i, 24u);
        uint8_t b = audio_lerp_u8(sb, eb, i, 24u);
        out[i] = pack_rgb(r, g, b);
    }
}

__attribute__((section(".highcode")))
static void audio_build_color_lut(uint32_t out[25])
{
    if(frame.payload.color_mode >= LIGHT_EFFECT_SPORTS && frame.payload.color_mode <= LIGHT_EFFECT_FANTASY)
    {
        audio_fill_theme_gradient((uint8_t)frame.payload.color_mode, out);
        return;
    }

    if(frame.payload.color_mode == LIGHT_EFFECT_GRADIENT)
    {
        audio_fill_custom_gradient(out,
                                   frame.payload.grad_start_rgb[0], frame.payload.grad_start_rgb[1], frame.payload.grad_start_rgb[2],
                                   frame.payload.grad_end_rgb[0], frame.payload.grad_end_rgb[1], frame.payload.grad_end_rgb[2]);
        return;
    }

    /* LIGHT_EFFECT_MONOCHROME and fallback: fully custom color. */
    {
        uint32_t c = pack_rgb(frame.payload.custom_rgb[0], frame.payload.custom_rgb[1], frame.payload.custom_rgb[2]);
        for(uint8_t i = 0; i < 25u; i++)
            out[i] = c;
    }
}

__attribute__((section(".highcode")))
static void audio_apply_by_order(const uint8_t *order, uint8_t active, const uint32_t lut[25])
{
    uint8_t n = active;

    if(n > 25u)
        n = 25u;
    for(uint8_t k = 0; k < n; k++)
    {
        uint8_t idx = order[k];
        RGBdataArray[idx] = lut[idx];
    }
}

__attribute__((section(".highcode")))
static void audio_clear_strip(void)
{
    for(uint8_t i = 0; i < 25u; i++)
    {
        RGBdataArray[i] = 0u;
    }
}

__attribute__((section(".highcode")))
static void audio_prepare_level(void)
{
    adc_val_to_rgb_mode();
    Audio_Single_change = 0;
}


void Audio_light_down_To_up(void)
{
    uint8_t active;
    uint32_t lut[25];
    static const uint8_t order[25] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
        13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24
    };

    audio_prepare_level();
    audio_clear_strip();
    active = audio_active_led_count();
    audio_build_color_lut(lut);
    audio_apply_by_order(order, active, lut);
}

void Audio_light_up_To_down(void)
{
    uint8_t active;
    uint32_t lut[25];
    static const uint8_t order[25] = {
        24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12,
        11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0
    };

    audio_prepare_level();
    audio_clear_strip();
    active = audio_active_led_count();
    audio_build_color_lut(lut);
    audio_apply_by_order(order, active, lut);
}

void Audio_light_middle_To_side(void)
{
    uint8_t active;
    uint32_t lut[25];
    static const uint8_t order[25] = {
        12, 11, 13, 10, 14, 9, 15, 8, 16, 7, 17, 6, 18,
        5, 19, 4, 20, 3, 21, 2, 22, 1, 23, 0, 24
    };

    audio_prepare_level();
    audio_clear_strip();
    active = audio_active_led_count();
    audio_build_color_lut(lut);
    audio_apply_by_order(order, active, lut);
}

void Audio_light_side_To_middle(void)
{
    uint8_t active;
    uint32_t lut[25];
    static const uint8_t order[25] = {
        0, 24, 1, 23, 2, 22, 3, 21, 4, 20, 5, 19, 6,
        18, 7, 17, 8, 16, 9, 15, 10, 14, 11, 13, 12
    };

    audio_prepare_level();
    audio_clear_strip();
    active = audio_active_led_count();
    audio_build_color_lut(lut);
    audio_apply_by_order(order, active, lut);
}
///////////////////////////////////////////////////////////////////////////////////////////////////////////
/*********************************************************************
 * @fn      HAL_LedInit
 *
 * @brief   Initialize LED Service
 *
 * @return  none
 */
void HAL_LedInit(void)
{
#if (BYD_FEATURE_RGB_ENABLE)
    /* Initialize all LEDs to OFF */
    GPIOA_ModeCfg(CH59X_DET_PIN, GPIO_ModeIN_Floating);
    GPIOA_SetBits(CH59X_RGB_VCC_ON);
//    GPIOA_ResetBits(GPIO_Pin_11);
    GPIOA_ModeCfg(CH59X_RGB_VCC_ON, GPIO_ModeOut_PP_20mA);
//		GPIOA_ModeCfg(GPIO_Pin_14|GPIO_Pin_15, GPIO_ModeOut_PP_5mA);
    GPIOA_ResetBits(CH59X_RGB_DI);
    GPIOA_ModeCfg(CH59X_RGB_DI, GPIO_ModeOut_PP_20mA);
    /* Power-on deterministic state: clear strip once to avoid stale display. */
    tmos_memset(RGBdataArray, 0, sizeof(RGBdataArray));
    Setting_25Group_RGB();
    tmos_start_task(halTaskID, LED_BLINK_EVENT, HAL_LED_POLLING_VALUE); /* Schedule event */
#endif
}
/*********************************************************************
 * @fn      HalLedUpdate
 *
 * @brief   Update leds to work with blink
 *
 * @return  none
 */

void adc_val_to_rgb_mode(void)
{
#if !(BYD_FEATURE_MIC_ENABLE)
    rgb_color_mode_index = 0u;
    return;
#else
    uint16_t average = 0;
    uint16_t smooth;
    uint32_t amp;
    uint8_t target_index;
    static uint16_t s_mic_smooth = AUDIO_ADC_BASELINE;
    static uint8_t s_log_div = 0;

	GPIOA_ModeCfg(CH59X_MIC_IN_PIN, GPIO_ModeIN_PD);		//GPIO_ModeIN_Floating  GPIO_ModeIN_PD
	ADC_ExtSingleChSampInit(SampleFreq_8, ADC_PGA_0);		//SampleFreq_3_2	 SampleFreq_8	 	 
	ADC_ChannelCfg(CH59X_MIC_IN_CH);
	average = ADC_ExcutSingleConver();

    /* Amplify dynamic range above baseline (software mic gain). */
    if (average > AUDIO_ADC_BASELINE)
    {
        amp = (uint32_t)AUDIO_ADC_BASELINE +
              ((uint32_t)(average - AUDIO_ADC_BASELINE) * (uint32_t)AUDIO_EFFECT_GAIN);
        if (amp > 4095u)
            amp = 4095u;
        average = (uint16_t)amp;
    }

    /* 1) EMA smoothing: reduce flicker caused by ADC jitter. */
    smooth = (uint16_t)(((uint32_t)s_mic_smooth * (100u - (uint32_t)BYD_MIC_SMOOTH_ALPHA_PCT) +
                         (uint32_t)average * (uint32_t)BYD_MIC_SMOOTH_ALPHA_PCT) /
                        100u);
    s_mic_smooth = smooth;

    /* 2) Threshold mapping to target bucket (0..36). */
    if(smooth < 500u) target_index = 0u;
    else if(smooth < 550u) target_index = 1u;
    else if(smooth < 600u) target_index = 2u;
    else if(smooth < 650u) target_index = 3u;
    else if(smooth < 700u) target_index = 4u;
    else if(smooth < 750u) target_index = 5u;
    else if(smooth < 800u) target_index = 6u;
    else if(smooth < 850u) target_index = 7u;
    else if(smooth < 900u) target_index = 8u;
    else if(smooth < 950u) target_index = 9u;
    else if(smooth < 1000u) target_index = 10u;
    else if(smooth < 1150u) target_index = 11u;
    else if(smooth < 1200u) target_index = 12u;
    else if(smooth < 1250u) target_index = 13u;
    else if(smooth < 1300u) target_index = 14u;
    else if(smooth < 1350u) target_index = 15u;
    else if(smooth < 1400u) target_index = 16u;
    else if(smooth < 1450u) target_index = 17u;
    else if(smooth < 1500u) target_index = 18u;
    else if(smooth < 1550u) target_index = 19u;
    else if(smooth < 1600u) target_index = 20u;
    else if(smooth < 1650u) target_index = 21u;
    else if(smooth < 1700u) target_index = 22u;
    else if(smooth < 1750u) target_index = 23u;
    else if(smooth < 1800u) target_index = 24u;
    else if(smooth < 1850u) target_index = 25u;
    else if(smooth < 1900u) target_index = 26u;
    else if(smooth < 1950u) target_index = 27u;
    else if(smooth < 2000u) target_index = 28u;
    else if(smooth < 2100u) target_index = 29u;
    else if(smooth < 2200u) target_index = 30u;
    else if(smooth < 2300u) target_index = 31u;
    else if(smooth < 2400u) target_index = 32u;
    else if(smooth < 2600u) target_index = 33u;
    else if(smooth < 2800u) target_index = 34u;
    else if(smooth < 3200u) target_index = 35u;
    else target_index = 36u;

    /* 3) Attack/Release envelope on bucket index: fast rise, slow decay. */
    if(target_index > rgb_color_mode_index)
    {
        uint8_t step = (uint8_t)BYD_MIC_ATTACK_STEP;
        uint16_t v = (uint16_t)rgb_color_mode_index + step;
        rgb_color_mode_index = (v > target_index) ? target_index : (uint8_t)v;
    }
    else if(target_index < rgb_color_mode_index)
    {
        uint8_t step = (uint8_t)BYD_MIC_RELEASE_STEP;
        if(rgb_color_mode_index > step)
            rgb_color_mode_index -= step;
        else
            rgb_color_mode_index = 0u;
        if(rgb_color_mode_index < target_index)
            rgb_color_mode_index = target_index;
    }

#if (BYD_MIC_DEBUG_LOG_ENABLE)
    s_log_div++;
    if(s_log_div >= (uint8_t)BYD_MIC_DEBUG_LOG_DIV)
    {
        s_log_div = 0u;
        PRINT("MIC DBG: raw=%u smooth=%u target=%u idx=%u\n",
              (unsigned)average, (unsigned)smooth,
              (unsigned)target_index, (unsigned)rgb_color_mode_index);
    }
#endif
#endif
}

void Audio_Single_Detect(void)
{
	static uint32_t rgb_color_mode_index_backup;
	
	adc_val_to_rgb_mode();		
	if(1)//((rgb_color_mode_index!=rgb_color_mode_index_backup ))
	{
		Audio_Single_change = 0;
		uint32_t RGB_write_value; 
		
		rgb_color_mode_index_backup=rgb_color_mode_index;
		RGB_write_value=(RGB_Color_Tab[rgb_color_mode_index][0]<<16)|(RGB_Color_Tab[rgb_color_mode_index][1]<<8)|RGB_Color_Tab[rgb_color_mode_index][2];

		for(uint8_t jj=0;jj<25;jj++)
		{
			RGBdataArray[jj]=RGB_write_value;	
		}	
		
		Setting_25Group_RGB();
	}	
	//RGB_Brightness = (float)breath_max_percent / 100.0f;	
}


void HalLedUpdate(void)
{
    
#if (BYD_FEATURE_RGB_ENABLE)
#if (BYD_TEMP_PROTECT_ENABLE)
    byd_temp_protect_poll();
#endif
	RGB_Effects_Update();   
    Setting_25Group_RGB();
#endif
  //  printf("HalLedUpdate\n");
    
}



