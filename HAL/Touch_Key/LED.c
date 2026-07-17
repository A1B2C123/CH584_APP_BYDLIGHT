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
#include "peripheral.h"
#include <math.h>  /* powf() for Gamma correction in breath effect */
uint16_t Audio_Single_change = 0;  /* 音频信号变化标志，检测到变化时置1触发重绘 */
float RGB_Brightness = 1.0f;     /* 全局亮度系数 0.0~1.0 */
uint8_t rgb_color_mode_index = 6;     /* 当前拾音灯效索引 */
uint32_t RGBdataArray[RGB_LED_COUNT]={0};
void adc_val_to_rgb_mode(void);
extern LightFrame_t volatile frame;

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
#define AUDIO_ADC_MAX            4095u

/* 动态底噪估计（自适应阈值） */
static uint16_t g_noise_floor = AUDIO_ADC_BASELINE;

/* 节拍检测状态（FastLED BeatDetector 算法） */
static uint16_t g_beat_bg_ema = AUDIO_ADC_BASELINE;  /* 慢速背景能量 EMA */
static uint8_t  g_beat_cooldown = 0;                   /* 冷却计数器 */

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
static uint8_t s_adc_initialized;       /* ADC GPIO 是否已初始化 */
static signed short s_adc_calib_value;  /* ADC Rough 校准值 */

/* 温度采样次数（丢弃首次 + 多次采样取平均） */
#ifndef BYD_TEMP_PROTECT_SAMPLE_COUNT
#define BYD_TEMP_PROTECT_SAMPLE_COUNT   5u
#endif

/*
 * ADC 阈值直接判断（方案①）— 零除法、零浮点
 *
 * 电路：VCC(3V) → R_pullup(51K) → ADC(PA4) → NTC(10K@25°C, B3950) → GND
 * 公式：ADC = 4095 × R_ntc / (R_pullup + R_ntc)
 *
 * 手册查表（Rnor 列）+ 插值计算：
 *   75°C:  R_ntc = 1.459KΩ → ADC = 114
 *   73°C:  R_ntc ≈ 1.604KΩ → ADC = 125  (2°C 余量)
 *   -30°C: R_ntc = 175.8KΩ → ADC = 3174
 *   -28°C: R_ntc ≈ 152.6KΩ → ADC = 3069  (2°C 余量)
 *
 * NTC 特性：温度↑ → 阻值↓ → ADC↓
 *   过热判断：adc ≤ 阈值（阻值小）
 *   过冷判断：adc ≥ 阈值（阻值大）
 */
#ifndef NTC_HOT_ADC_THRESHOLD
#define NTC_HOT_ADC_THRESHOLD     125u   /* ≤此值=过热(≥73°C) */
#endif
#ifndef NTC_COLD_ADC_THRESHOLD
#define NTC_COLD_ADC_THRESHOLD    3069u  /* ≥此值=过冷(≤-28°C) */
#endif

static uint8_t byd_temp_det_trip(uint16_t adc)
{
    if(adc <= NTC_HOT_ADC_THRESHOLD)   return 1u;  /* 过热 */
    if(adc >= NTC_COLD_ADC_THRESHOLD)  return 1u;  /* 过冷 */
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

    /* 首次调用时初始化 ADC GPIO 和校准（参考官方例程） */
    if(!s_adc_initialized)
    {
        GPIOA_ModeCfg(CH59X_DET_PIN, GPIO_ModeIN_Floating);
        ADC_ExtSingleChSampInit(SampleFreq_8_or_4, ADC_PGA_0);
        ADC_ChannelCfg(CH59X_DET_CH);
        R8_ADC_CONVERT |= RB_ADC_SAMPLE_TIME;  /* 7时钟采样时间，高阻抗源必须 */
        s_adc_calib_value = ADC_DataCalib_Rough();
        s_adc_initialized = 1u;
#if (BYD_TEMP_PROTECT_LOG_ENABLE)
        PRINT("TEMP DET: ADC initialized, calib=%d\n", (int)s_adc_calib_value);
#endif
    }

    /* 每次采样前恢复 ADC 配置（麦克风 adc_val_to_rgb_mode() 可能已覆盖通道） */
    ADC_ExtSingleChSampInit(SampleFreq_8_or_4, ADC_PGA_0);
    ADC_ChannelCfg(CH59X_DET_CH);
    R8_ADC_CONVERT |= RB_ADC_SAMPLE_TIME;

    /* 丢弃首次采样（ADC 充电效应，参考官方例程） */
    ADC_ExcutSingleConver();  /* 丢弃首次 */

    /* 多次采样取平均（参考官方例程：20次采样） */
    {
        uint32_t adc_sum = 0u;
        uint8_t i;
        for(i = 0; i < (uint8_t)BYD_TEMP_PROTECT_SAMPLE_COUNT; i++)
        {
            adc_sum += (uint32_t)ADC_ExcutSingleConver();
        }
        adc_det = (uint16_t)(adc_sum / (uint32_t)BYD_TEMP_PROTECT_SAMPLE_COUNT);
        /* 加上校准值（参考官方例程） */
        adc_det = (uint16_t)((int)adc_det + (int)s_adc_calib_value);
    }

    trip = byd_temp_det_trip(adc_det);

#if !BYD_TEMP_PROTECT_SHUTDOWN_ENABLE
    trip = 0u;  /* 只读 ADC，不触发保护 */
#endif

#if (BYD_TEMP_ADC_NOTIFY_ENABLE)
    /* BLE notify 上报 ADC 原始值（测试用，恒温箱调试） */
    temp_adc_notify(adc_det);
#endif

#if (BYD_TEMP_PROTECT_LOG_ENABLE)
    // PRINT("TEMP: adc=%u hot<=%u cold>=%u trip=%u cnt=%u\n",
    //       (unsigned)adc_det, (unsigned)NTC_HOT_ADC_THRESHOLD,
    //       (unsigned)NTC_COLD_ADC_THRESHOLD, (unsigned)trip, (unsigned)s_temp_trip_cnt);
#endif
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
    // PRINT("TEMP PROTECT: trip shutdown, adc_det=%u cnt=%u\n",
    //       (unsigned)adc_det, (unsigned)s_temp_trip_cnt);
#endif

    /* Cut RGB power to guarantee lamp-off behavior. */
    GPIOA_ResetBits(CH59X_RGB_VCC_ON);
    tmos_memset(RGBdataArray, 0, sizeof(RGBdataArray));
    Setting_25Group_RGB();

#if (BYD_TEMP_PROTECT_SHUTDOWN_ENABLE)
    /* Enter Halt loop: CPU paused, GPIO state preserved (RGB power stays off).
     * RTC wakes CPU every 5s to recheck temperature.
     * When temperature recovers, clear flag and return to normal TMOS loop.
     *
     * Use Halt (not Shutdown) because Shutdown triggers reset,
     * and startup .highcode copy would overwrite retained RAM. */
    {
        uint32_t rtc_now;
        uint16_t adc_s;
        uint32_t adc_t;
        uint8_t i;

        /* Configure RTC 32K clock source */
#if (CLK_OSC32K == 1)
        sys_safe_access_enable();
        R8_CK32K_CONFIG |= RB_CLK_INT32K_PON;
        sys_safe_access_disable();
#elif (CLK_OSC32K == 0)
        sys_safe_access_enable();
        R8_CK32K_CONFIG |= RB_CLK_OSC32K_XT | RB_CLK_XT32K_PON;
        sys_safe_access_disable();
#endif
        /* 使能 RTC 唤醒和触发模式 */
        sys_safe_access_enable();
        R8_SLP_WAKE_CTRL |= RB_SLP_RTC_WAKE;
        sys_safe_access_disable();
        sys_safe_access_enable();
        R8_RTC_MODE_CTRL |= RB_RTC_TRIG_EN;
        sys_safe_access_disable();
        PFIC_EnableIRQ(RTC_IRQn);

        while(1)
        {
            /* Recheck temperature (ADC config preserved in RAM) */
            ADC_ExtSingleChSampInit(SampleFreq_8_or_4, ADC_PGA_0);
            ADC_ChannelCfg(CH59X_DET_CH);
            R8_ADC_CONVERT |= RB_ADC_SAMPLE_TIME;
            ADC_ExcutSingleConver();  /* discard */
            adc_t = 0u;
            for(i = 0; i < (uint8_t)BYD_TEMP_PROTECT_SAMPLE_COUNT; i++)
                adc_t += (uint32_t)ADC_ExcutSingleConver();
            adc_s = (uint16_t)(adc_t / (uint32_t)BYD_TEMP_PROTECT_SAMPLE_COUNT);

#if (BYD_TEMP_PROTECT_LOG_ENABLE)
            PRINT("HALT WAKE: adc=%u hot_recover>=%u cold_recover<=%u\n",
                  (unsigned)adc_s, (unsigned)NTC_HOT_ADC_RECOVER,
                  (unsigned)NTC_COLD_ADC_RECOVER);
#endif

            /* Temperature normal → exit Halt loop, return to TMOS
             * 使用滞回阈值：恢复条件比触发条件宽松，避免在边界反复跳动 */
            if(adc_s > NTC_HOT_ADC_RECOVER && adc_s < NTC_COLD_ADC_RECOVER)
                break;

            /* Still hot → set RTC wake in 5s, then Halt */
            /* 参考 PM 例程：保存唤醒配置 */
            {
                uint8_t wake_ctrl = R8_SLP_WAKE_CTRL;

                /* 配置 RTC 唤醒 */
                sys_safe_access_enable();
                R8_SLP_WAKE_CTRL = RB_WAKE_EV_MODE | RB_SLP_RTC_WAKE;
                sys_safe_access_disable();
                sys_safe_access_enable();
                R8_RTC_MODE_CTRL |= RB_RTC_TRIG_EN;
                sys_safe_access_disable();

                /* 设置 RTC 触发时间（5秒后，32KHz时钟） */
                rtc_now = R32_RTC_CNT_32K;
                {
                    uint32_t t = rtc_now + 160000u;  /* 32000Hz × 5s */
                    if(t > RTC_MAX_COUNT)
                        t -= RTC_MAX_COUNT;
                    sys_safe_access_enable();
                    R32_RTC_TRIG = t;
                    R8_RTC_MODE_CTRL |= RB_RTC_TRIG_EN;
                    sys_safe_access_disable();
                }

                /* 等待 UART 发送完成（带超时） */
                {
                    volatile uint32_t uart_timeout = 100000u;
                    while(uart_timeout-- > 0u)
                    {
                        if(R8_UART1_LSR & RB_LSR_TX_ALL_EMP)
                            break;
                    }
                }

                /* 关闭 Flash，进入 Halt */
                FLASH_ROM_SW_RESET();
                R8_FLASH_CTRL = 0x04;
                sys_safe_access_enable();
                R8_SLP_POWER_CTRL &= ~(RB_WAKE_DLY_MOD);
                R8_SLP_POWER_CTRL |= 0x01;
                R8_FLASH_CFG = 0x57;
                R8_FLASH_SCK = R8_FLASH_SCK & (~(1u << 4));
                R16_CLK_SYS_CFG = CLK_SOURCE_HSI_4MHz;
                sys_safe_access_disable();

                PFIC->SCTLR |= (1 << 2);  /* deep sleep (Halt mode) */
                __WFI();  /* Halt 模式用 WFI，不是 WFE */
                __nop(); __nop();

                /* RTC 唤醒后：清除标志，恢复配置 */
                R8_RTC_FLAG_CTRL = (RB_RTC_TMR_CLR | RB_RTC_TRIG_CLR);
                sys_safe_access_enable();
                R8_SLP_WAKE_CTRL = wake_ctrl;
                sys_safe_access_disable();
                HSECFG_Current(HSE_RCur_100);  /* 恢复 HSE 电流 */
                SetSysClock(SYSCLK_FREQ);  /* 恢复时钟 */
            }
        }

        /* Temperature recovered */
        PFIC_DisableIRQ(RTC_IRQn);
        s_temp_shutdown_latched = 0u;
        s_temp_trip_cnt = 0u;
        GPIOA_SetBits(CH59X_RGB_VCC_ON);  /* 恢复 RGB 供电 */
#if (BYD_TEMP_PROTECT_LOG_ENABLE)
        PRINT("TEMP RECOVERED: normal temperature, resuming\n");
#endif
    }
#endif /* BYD_TEMP_PROTECT_SHUTDOWN_ENABLE */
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

/* 发送24位数据（GRB各8位） */
__attribute__((section(".highcode")))
void Send_8bits(u8 dat)        
{
    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               // 数据左移，高位先发

    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               // 数据左移，高位先发

    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               // 数据左移，高位先发
      
    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               // 数据左移，高位先发  
      
    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               // 数据左移，高位先发

    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               // 数据左移，高位先发

    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               // 数据左移，高位先发
      
    	if(dat & 0x80)         //取高位先发，则dat & 0x80
      	Send_A_bit(1);
      else
      	Send_A_bit(0);
      dat<<=1;               // 数据左移，高位先发                 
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
uint8_t g_ws2812_tx_rgb[RGB_LED_COUNT][3];

__attribute__((section(".highcode")))
static void WS2812_SendFrameOnce(void)
{
    uint8_t ii;
    for(ii = 0; ii < RGB_LED_COUNT; ii++)
    {
        /* WS2812 stream must stay continuous: do not do heavy math inside this loop. */
        Send_8bits(g_ws2812_tx_rgb[ii][0]);  // R
        Send_8bits(g_ws2812_tx_rgb[ii][1]);  // G
        Send_8bits(g_ws2812_tx_rgb[ii][2]);  // B
    }
}


/* Gamma 2.2 correction LUT for WS2812B.
 * output = round(255 * (input/255)^2.2)
 * Compensates for non-linear human brightness perception.
 */
static const uint8_t gamma_lut[256] = {
    0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  0,  1,
    1,  1,  1,  1,  1,  1,  1,  1,  1,  2,  2,  2,  2,  2,  2,  2,
    3,  3,  3,  3,  3,  4,  4,  4,  4,  5,  5,  5,  5,  6,  6,  6,
    6,  7,  7,  7,  8,  8,  8,  9,  9,  9, 10, 10, 11, 11, 11, 12,
   12, 13, 13, 13, 14, 14, 15, 15, 16, 16, 17, 17, 18, 18, 19, 19,
   20, 20, 21, 22, 22, 23, 23, 24, 25, 25, 26, 26, 27, 28, 28, 29,
   30, 30, 31, 32, 33, 33, 34, 35, 35, 36, 37, 38, 39, 39, 40, 41,
   42, 43, 43, 44, 45, 46, 47, 48, 49, 49, 50, 51, 52, 53, 54, 55,
   56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71,
   73, 74, 75, 76, 77, 78, 79, 81, 82, 83, 84, 85, 87, 88, 89, 90,
   91, 93, 94, 95, 97, 98, 99,100,102,103,105,106,107,109,110,111,
  113,114,116,117,119,120,121,123,124,126,127,129,130,132,133,135,
  137,138,140,141,143,145,146,148,149,151,153,154,156,158,159,161,
  163,165,166,168,170,172,173,175,177,179,181,182,184,186,188,190,
  192,194,196,197,199,201,203,205,207,209,211,213,215,217,219,221,
  223,225,227,229,231,234,236,238,240,242,244,246,248,251,253,255,
};

__attribute__((section(".highcode")))
void Setting_25Group_RGB(void)  //RGB
{
    uint8_t ii;
    uint8_t val;

    /* Float brightness → integer percent (1 multiply outside loop instead of 75 inside).
     * gamma_lut[0..14]=0 forms a dead zone; post-gamma minimum of 1 ensures
     * non-zero channels at non-zero brightness produce at least visible output. */
    int32_t bright_f = (int32_t)(RGB_Brightness * 100.0f);
    if (bright_f < 0)   bright_f = 0;
    if (bright_f > 100) bright_f = 100;
    uint16_t bright_val = (uint16_t)bright_f;

    for(ii = 0; ii < RGB_LED_COUNT; ii++)
    {
        uint32_t grb = RGBdataArray[ii];
        uint8_t g = (grb >> 16) & 0xFF;
        uint8_t r = (grb >> 8) & 0xFF;
        uint8_t b = grb & 0xFF;

        val = gamma_lut[(uint8_t)((uint16_t)r * bright_val / 100)];
        if(val == 0 && r > 0 && bright_val > 0) val = 1;
        g_ws2812_tx_rgb[ii][0] = val;

        val = gamma_lut[(uint8_t)((uint16_t)g * bright_val / 100)];
        if(val == 0 && g > 0 && bright_val > 0) val = 1;
        g_ws2812_tx_rgb[ii][1] = val;

        val = gamma_lut[(uint8_t)((uint16_t)b * bright_val / 100)];
        if(val == 0 && b > 0 && bright_val > 0) val = 1;
        g_ws2812_tx_rgb[ii][2] = val;
    }
    if (0)  // Replace 0 with your condition
    {
        /* 第一个灯珠始终不亮 */
        g_ws2812_tx_rgb[0][0] = 0;
        g_ws2812_tx_rgb[0][1] = 0;
        g_ws2812_tx_rgb[0][2] = 0;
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


//呼吸灯 - V5.2 统一步进版（保存原始值，步进统一 6，呼吸周期 850ms）
__attribute__((section(".highcode")))
void Effect_Breath(void)
{
  static uint8_t breath_val = 255;      /* 初始值设为最高，避免切换时闪烁 */
  static uint8_t breath_dir = 0;        /* 0=变暗，1=变亮 */
  static float breath_base = 0.0f;      /* 保存车机发的原始值（映射后） */

  const float MIN_BREATH_BRIGHTNESS = 0.02f;  /* 最低亮度 2% */
  const uint8_t step = 6;                      /* 统一步进 6，周期 850ms */

  /* ★ 核心修复：保存车机发的原始值，避免被呼吸修改后覆盖
   * 只在 RGB_Brightness 变化超过 5% 时更新（避免呼吸波动触发） */
  if (RGB_Brightness > breath_base + 0.05f || RGB_Brightness < breath_base - 0.05f) {
      breath_base = RGB_Brightness;
  }

  /* 呼吸波形更新 */
  if (breath_dir == 0)  /* 变暗 */
  {
      if (breath_val > step)
          breath_val -= step;
      else
      {
          breath_val = 0;
          breath_dir = 1;
      }
  }
  else  /* 变亮 */
  {
      if (breath_val < 255u - step)
          breath_val += step;
      else
      {
          breath_val = 255;
          breath_dir = 0;
      }
  }

  /* 呼吸亮度计算：使用保存的原始值，而不是 RGB_Brightness */
  float wave = (float)breath_val / 255.0f;     /* 0.0 ~ 1.0 */
  float breath_brightness = MIN_BREATH_BRIGHTNESS + (breath_base - MIN_BREATH_BRIGHTNESS) * wave;

  /* 范围限制 */
  if (breath_brightness > 1.0f)
      breath_brightness = 1.0f;
  if (breath_brightness < 0.0f)
      breath_brightness = 0.0f;

  RGB_Brightness = breath_brightness;
}

/* ---- Theme multi-color static gradient (progress-based) ---- */

typedef struct { uint8_t pos; uint8_t r, g, b; } ColorStop_t;
/* pos: 0~255 对应进度 0.0~1.0，支持非均匀分布 */

/* 运动赛场: red → yellow → white → sky blue → deep blue */
static const ColorStop_t g_sports[] = {
    {  0, 0xF2,0x00,0x28},  /* 0.00 red */
    { 77, 0xFF,0xFF,0x00},  /* 0.30 yellow */
    {128, 0xFF,0xFF,0xFF},  /* 0.50 white */
    {179, 0x4E,0xC0,0xFB},  /* 0.70 sky blue */
    {255, 0x19,0x52,0xF4}   /* 1.00 deep blue */
};
/* 浪漫节日: gold → pink → purple → medium purple → deep indigo */
static const ColorStop_t g_romantic[] = {
    {  0, 0xFF,0xDE,0x76},  /* 0.00 gold */
    { 66, 0xF2,0x99,0xEF},  /* 0.26 pink */
    { 94, 0xD5,0x72,0xED},  /* 0.37 purple */
    {166, 0x76,0x71,0xDB},  /* 0.65 medium purple */
    {255, 0x34,0x45,0xAD}   /* 1.00 deep indigo */
};
/* 冥想山林: cream → ice blue → teal → light green */
static const ColorStop_t g_meditation[] = {
    {  0, 0xF2,0xE4,0xAA},  /* 0.00 cream */
    { 84, 0xDF,0xF8,0xFD},  /* 0.33 ice blue */
    {168, 0x71,0xCC,0xB6},  /* 0.66 teal */
    {255, 0x8B,0xDD,0x92}   /* 1.00 light green */
};
/* 奇幻绮梦: light purple → cyan → blue → deep blue */
static const ColorStop_t g_fantasy[] = {
    {  0, 0xE0,0xA2,0xEF},  /* 0.00 light purple */
    { 84, 0x23,0xF6,0xDE},  /* 0.33 cyan */
    {168, 0x61,0xC2,0xF9},  /* 0.66 blue */
    {255, 0x13,0x4E,0xEB}   /* 1.00 deep blue */
};
/* 自然森林: orange → gold → green */
static const ColorStop_t g_forest[] = {
    {  0, 0xE2,0x66,0x30},  /* 0.00 orange */
    { 71, 0xEC,0xC2,0x41},  /* 0.28 gold */
    {222, 0x25,0xB7,0x51},  /* 0.87 green */
    {255, 0x25,0xB7,0x51}   /* 1.00 green */
};

static const ColorStop_t * const g_theme_stops[5] = {
    g_sports, g_romantic, g_meditation, g_forest, g_fantasy
};
static const uint8_t g_theme_count[5] = { 5, 5, 4, 4, 4 };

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

    for(i = 0; i < RGB_LED_COUNT; i++)
    {
        uint16_t pos = 255u - (uint16_t)i * 255u / RGB_LED_INDEX_MAX;  /* 灯珠0=结束颜色 */
        uint8_t seg = 0;
        uint16_t frac;
        uint16_t range;
        uint8_t r, g, b;

        for(uint8_t s = 0; s < nstops - 1u; s++) {
            if(pos >= stops[s].pos && pos <= stops[s+1].pos) { seg = s; break; }
        }
        range = (uint16_t)stops[seg+1].pos - (uint16_t)stops[seg].pos;
        frac = (range == 0) ? 256u : (uint16_t)(pos - stops[seg].pos) * 256u / range;

        r = stops[seg].r + (int16_t)(stops[seg+1].r - stops[seg].r) * (int16_t)frac / 256;
        g = stops[seg].g + (int16_t)(stops[seg+1].g - stops[seg].g) * (int16_t)frac / 256;
        b = stops[seg].b + (int16_t)(stops[seg+1].b - stops[seg].b) * (int16_t)frac / 256;
        RGBdataArray[i] = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    }
}

__attribute__((section(".highcode")))
static uint8_t audio_active_led_count(void)
{
    /* 音频等级 0..36 映射到 0..RGB_LED_COUNT 个亮灯。
     * 静音时全灭；音频越高亮灯越多。
     * 除数 35（非 36）：确保 v=35 时即全亮，避免最后 1 灯仅在 v=36 极端峰值才亮。 */
    uint16_t v = (uint16_t)rgb_color_mode_index;
    uint16_t n = (uint16_t)(v * (uint16_t)RGB_LED_COUNT + 17u);
    return (uint8_t)(n / 35u);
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
static void audio_fill_theme_gradient(uint8_t color_mode, uint32_t out[RGB_LED_COUNT])
{
    /* Same multi-segment interpolation as Effect_Wave(), but output to out[] instead of RGBdataArray[].
     * RGBdataArray[] may already be cleared by audio_clear_strip(), so we recompute from g_theme_stops.
     */
    if(color_mode < LIGHT_EFFECT_SPORTS || color_mode > LIGHT_EFFECT_FANTASY)
        return;

    const ColorStop_t *stops = g_theme_stops[color_mode - LIGHT_EFFECT_SPORTS];
    uint8_t nstops = g_theme_count[color_mode - LIGHT_EFFECT_SPORTS];

    for(uint8_t i = 0; i < RGB_LED_COUNT; i++)
    {
        uint16_t pos = 255u - (uint16_t)i * 255u / RGB_LED_INDEX_MAX;  /* 灯珠0=结束颜色 */
        uint8_t seg = 0;
        uint16_t frac;
        uint16_t range;
        uint8_t r, g, b;

        for(uint8_t s = 0; s < nstops - 1u; s++) {
            if(pos >= stops[s].pos && pos <= stops[s+1].pos) { seg = s; break; }
        }
        range = (uint16_t)stops[seg+1].pos - (uint16_t)stops[seg].pos;
        frac = (range == 0) ? 256u : (uint16_t)(pos - stops[seg].pos) * 256u / range;

        r = stops[seg].r + (int16_t)(stops[seg+1].r - stops[seg].r) * (int16_t)frac / 256;
        g = stops[seg].g + (int16_t)(stops[seg+1].g - stops[seg].g) * (int16_t)frac / 256;
        b = stops[seg].b + (int16_t)(stops[seg+1].b - stops[seg].b) * (int16_t)frac / 256;
        out[i] = ((uint32_t)r << 16) | ((uint32_t)g << 8) | (uint32_t)b;
    }
}

__attribute__((section(".highcode")))
static void audio_fill_custom_gradient(uint32_t out[RGB_LED_COUNT], uint8_t sr, uint8_t sg, uint8_t sb, uint8_t er, uint8_t eg, uint8_t eb)
{
    for(uint8_t i = 0; i < RGB_LED_COUNT; i++)
    {
        uint8_t r = audio_lerp_u8(sr, er, i, RGB_LED_INDEX_MAX);
        uint8_t g = audio_lerp_u8(sg, eg, i, RGB_LED_INDEX_MAX);
        uint8_t b = audio_lerp_u8(sb, eb, i, RGB_LED_INDEX_MAX);
        out[i] = pack_rgb(r, g, b);
    }
}

__attribute__((section(".highcode")))
static void audio_build_color_lut(uint32_t out[RGB_LED_COUNT])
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
        for(uint8_t i = 0; i < RGB_LED_COUNT; i++)
            out[i] = c;
    }
}

__attribute__((section(".highcode")))
static void audio_apply_by_order(const uint8_t *order, uint8_t active, const uint32_t lut[RGB_LED_COUNT])
{
    uint8_t n = active;

    if(n > RGB_LED_COUNT)
        n = RGB_LED_COUNT;
    for(uint8_t k = 0; k < n; k++)
    {
        uint8_t idx = order[k];
        RGBdataArray[idx] = lut[idx];
    }
}

__attribute__((section(".highcode")))
static void audio_clear_strip(void)
{
    for(uint8_t i = 0; i < RGB_LED_COUNT; i++)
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
    uint32_t lut[RGB_LED_COUNT];
#if (RGB_LED_COUNT == 24)
    static const uint8_t order[24] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11,
        12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23
    };
#else
    static const uint8_t order[25] = {
        0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12,
        13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 23, 24
    };
#endif

    audio_prepare_level();
    audio_clear_strip();
    active = audio_active_led_count();
    audio_build_color_lut(lut);
    audio_apply_by_order(order, active, lut);
}

void Audio_light_up_To_down(void)
{
    uint8_t active;
    uint32_t lut[RGB_LED_COUNT];
#if (RGB_LED_COUNT == 24)
    static const uint8_t order[24] = {
        23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12,
        11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0
    };
#else
    static const uint8_t order[25] = {
        24, 23, 22, 21, 20, 19, 18, 17, 16, 15, 14, 13, 12,
        11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0
    };
#endif

    audio_prepare_level();
    audio_clear_strip();
    active = audio_active_led_count();
    audio_build_color_lut(lut);
    audio_apply_by_order(order, active, lut);
}

void Audio_light_middle_To_side(void)
{
    uint8_t active;
    uint32_t lut[RGB_LED_COUNT];
#if (RGB_LED_COUNT == 24)
    /* 24灯双中心：从11和12开始向两边交替 */
    static const uint8_t order[24] = {
        11, 12, 10, 13, 9, 14, 8, 15, 7, 16, 6, 17,
        5, 18, 4, 19, 3, 20, 2, 21, 1, 22, 0, 23
    };
#else
    /* 25灯单中心：从12开始向两边交替 */
    static const uint8_t order[25] = {
        12, 11, 13, 10, 14, 9, 15, 8, 16, 7, 17, 6, 18,
        5, 19, 4, 20, 3, 21, 2, 22, 1, 23, 0, 24
    };
#endif

    audio_prepare_level();
    audio_clear_strip();
    active = audio_active_led_count();
    audio_build_color_lut(lut);
    audio_apply_by_order(order, active, lut);
}

void Audio_light_side_To_middle(void)
{
    uint8_t active;
    uint32_t lut[RGB_LED_COUNT];
#if (RGB_LED_COUNT == 24)
    /* 24灯双中心：从两边开始向11和12汇聚 */
    static const uint8_t order[24] = {
        0, 23, 1, 22, 2, 21, 3, 20, 4, 19, 5, 18,
        6, 17, 7, 16, 8, 15, 9, 14, 10, 13, 11, 12
    };
#else
    /* 25灯单中心：从两边开始向12汇聚 */
    static const uint8_t order[25] = {
        0, 24, 1, 23, 2, 22, 3, 21, 4, 20, 5, 19, 6,
        18, 7, 17, 8, 16, 9, 15, 10, 14, 11, 13, 12
    };
#endif

    audio_prepare_level();
    audio_clear_strip();
    active = audio_active_led_count();
    audio_build_color_lut(lut);
    audio_apply_by_order(order, active, lut);
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////
// 速度模式灯效 (MODE_SPEED) — 中心扩散脉冲
// 紫色从中间向两边扩散 → 满后蓝色反向扩散 → 循环
// 参数在 CONFIG.h 中定义：SPEED_PULSE_*

static const uint8_t g_speed_tick[4] = { SPEED_PULSE_TICK_F0, SPEED_PULSE_TICK_F1,
                                          SPEED_PULSE_TICK_F2, SPEED_PULSE_TICK_F3 };

__attribute__((section(".highcode")))
void Effect_Speed_TriFlow(uint8_t flicker_freq)
{
    static uint16_t tick_cnt = 0;
    static uint16_t frontier_fp = 0; /* 定点数，SPEED_PULSE_SUBPIXEL_SHIFT 位小数 */
    static uint8_t phase = 0;        /* 0=紫色扩散(蓝底), 1=蓝色扩散(紫底) */
    #define FP_ONE       (1u << SPEED_PULSE_SUBPIXEL_SHIFT)
    #define FP_MASK      (FP_ONE - 1u)
    #if (RGB_LED_COUNT == 24)
     #define FP_MAX      (11u * FP_ONE)  /* 24灯：中心到边缘最大距离=11 */
    #else
     #define FP_MAX      (12u * FP_ONE)  /* 25灯：中心到边缘最大距离=12 */
    #endif

    /* flicker_freq=0: 静态灯效 */
    if((flicker_freq & 3u) == 0u)
    {
#if (RGB_LED_COUNT == 24)
        /* 24灯双中心静态灯效：紫(0~6) 渐变(7~10) 蓝(11,12) 渐变(13~16) 紫(17~23) */
        for(uint8_t i = 0; i < 24u; i++)
        {
            uint8_t r, g, b;
            if(i == 11u || i == 12u)      /* 双中心蓝 */
            {
                r = SPEED_PULSE_BG_R; g = SPEED_PULSE_BG_G; b = SPEED_PULSE_BG_B;
            }
            else if(i >= 7u && i <= 10u)  /* 紫→蓝渐变 */
            {
                uint16_t t = (uint16_t)(i - 6u) * 256u / 5u;
                r = SPEED_PULSE_R + (int16_t)(SPEED_PULSE_BG_R - SPEED_PULSE_R) * t / 256;
                g = SPEED_PULSE_G + (int16_t)(SPEED_PULSE_BG_G - SPEED_PULSE_G) * t / 256;
                b = SPEED_PULSE_B + (int16_t)(SPEED_PULSE_BG_B - SPEED_PULSE_B) * t / 256;
            }
            else if(i >= 13u && i <= 16u) /* 蓝→紫渐变 */
            {
                uint16_t t = (uint16_t)(i - 12u) * 256u / 5u;
                r = SPEED_PULSE_BG_R + (int16_t)(SPEED_PULSE_R - SPEED_PULSE_BG_R) * t / 256;
                g = SPEED_PULSE_BG_G + (int16_t)(SPEED_PULSE_G - SPEED_PULSE_BG_G) * t / 256;
                b = SPEED_PULSE_BG_B + (int16_t)(SPEED_PULSE_B - SPEED_PULSE_BG_B) * t / 256;
            }
            else                          /* 紫色 */
            {
                r = SPEED_PULSE_R; g = SPEED_PULSE_G; b = SPEED_PULSE_B;
            }
            RGBdataArray[i] = pack_rgb(r, g, b);
        }
#else
        /* 25灯单中心静态灯效：紫(0~7) 渐变(8~11) 蓝(12) 渐变(13~16) 紫(17~24) */
        for(uint8_t i = 0; i < 25u; i++)
        {
            uint8_t r, g, b;
            if(i == 12u)                /* 中心蓝 */
            {
                r = SPEED_PULSE_BG_R; g = SPEED_PULSE_BG_G; b = SPEED_PULSE_BG_B;
            }
            else if(i >= 8u && i <= 11u) /* 紫→蓝渐变 */
            {
                uint16_t t = (uint16_t)(i - 7u) * 256u / 5u; /* 51,102,153,204 */
                r = SPEED_PULSE_R + (int16_t)(SPEED_PULSE_BG_R - SPEED_PULSE_R) * t / 256;
                g = SPEED_PULSE_G + (int16_t)(SPEED_PULSE_BG_G - SPEED_PULSE_G) * t / 256;
                b = SPEED_PULSE_B + (int16_t)(SPEED_PULSE_BG_B - SPEED_PULSE_B) * t / 256;
            }
            else if(i >= 13u && i <= 16u) /* 蓝→紫渐变 */
            {
                uint16_t t = (uint16_t)(i - 12u) * 256u / 5u; /* 51,102,153,204 */
                r = SPEED_PULSE_BG_R + (int16_t)(SPEED_PULSE_R - SPEED_PULSE_BG_R) * t / 256;
                g = SPEED_PULSE_BG_G + (int16_t)(SPEED_PULSE_G - SPEED_PULSE_BG_G) * t / 256;
                b = SPEED_PULSE_BG_B + (int16_t)(SPEED_PULSE_B - SPEED_PULSE_BG_B) * t / 256;
            }
            else                        /* 紫色 */
            {
                r = SPEED_PULSE_R; g = SPEED_PULSE_G; b = SPEED_PULSE_B;
            }
            RGBdataArray[i] = pack_rgb(r, g, b);
        }
#endif
        return;
    }

    uint8_t tick_limit = g_speed_tick[flicker_freq & 3u];

    if(++tick_cnt < tick_limit) return;
    tick_cnt = 0;

    /* 每步 +FP_ONE (= 1.0 定点)，12步到头 */
    frontier_fp += FP_ONE;
    if(frontier_fp > FP_MAX)
    {
        frontier_fp = 0u;
        phase ^= 1u;
    }

    /* 拆分整数和小数部分 */
    uint8_t frontier_int = (uint8_t)(frontier_fp >> SPEED_PULSE_SUBPIXEL_SHIFT);
    uint8_t frontier_frac = (uint8_t)(frontier_fp & FP_MASK);

    /* 根据阶段决定扩散色和底色 */
    uint8_t exp_r, exp_g, exp_b;
    uint8_t bg_r, bg_g, bg_b;
    if(phase == 0u)
    {
        exp_r = SPEED_PULSE_R;     exp_g = SPEED_PULSE_G;     exp_b = SPEED_PULSE_B;
        bg_r  = SPEED_PULSE_BG_R;  bg_g = SPEED_PULSE_BG_G;  bg_b = SPEED_PULSE_BG_B;
    }
    else
    {
        exp_r = SPEED_PULSE_BG_R;  exp_g = SPEED_PULSE_BG_G;  exp_b = SPEED_PULSE_BG_B;
        bg_r  = SPEED_PULSE_R;     bg_g = SPEED_PULSE_G;     bg_b = SPEED_PULSE_B;
    }

    /* 使用宏定义的中心点 */
    uint8_t center = RGB_LED_CENTER;

    uint8_t trans = SPEED_PULSE_TRANS_LEN;

    for(uint8_t i = 0; i < RGB_LED_COUNT; i++)
    {
        uint8_t dist = (i > center) ? (i - center) : (center - i);

        if(dist + trans <= frontier_int)
        {
            /* 纯扩散色 */
            RGBdataArray[i] = pack_rgb(exp_r, exp_g, exp_b);
        }
        else if(dist <= frontier_int)
        {
            /* 过渡区：扩散色→底色 渐变 + 亚像素插值 */
            uint8_t t = frontier_int - dist; /* 1 ~ trans */
            /* 基础混合比 = t/trans，加上亚像素微调 */
            uint16_t blend = (uint16_t)t * 256u / trans
                           + (uint16_t)frontier_frac * 256u / (trans * FP_ONE);
            if(blend > 255u) blend = 255u;
            uint8_t r = bg_r + (int16_t)(exp_r - bg_r) * (int16_t)blend / 256;
            uint8_t g = bg_g + (int16_t)(exp_g - bg_g) * (int16_t)blend / 256;
            uint8_t b = bg_b + (int16_t)(exp_b - bg_b) * (int16_t)blend / 256;
            RGBdataArray[i] = pack_rgb(r, g, b);
        }
        else
        {
            /* 底色 */
            RGBdataArray[i] = pack_rgb(bg_r, bg_g, bg_b);
        }
    }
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
    GPIOA_ModeCfg(CH59X_RGB_VCC_ON, GPIO_ModeOut_PP_20mA);
    GPIOA_ResetBits(CH59X_RGB_DI);
    GPIOA_ModeCfg(CH59X_RGB_DI, GPIO_ModeOut_PP_20mA);
    /* Power-on deterministic state: clear strip once to avoid stale display. */
    tmos_memset(RGBdataArray, 0, sizeof(RGBdataArray));
    Setting_25Group_RGB();
    tmos_start_task(halTaskID, LED_BLINK_EVENT, HAL_LED_POLLING_VALUE); /* Schedule event */
#endif
}

/*********************************************************************
 * @fn      update_noise_floor
 *
 * @brief   动态底噪估计器：快速下降/慢速上升
 *          用于自适应阈值映射，消除固定底噪对拾音灵敏度的影响
 *
 * @param   raw - ADC 原始采样值
 *
 * @return  none
 */
__attribute__((section(".highcode")))
static void update_noise_floor(uint16_t raw)
{
    if (raw < g_noise_floor)
    {
        /* 快速下降：环境变安静时立即跟踪 */
        g_noise_floor = raw;
    }
    else if (raw < g_noise_floor + (uint16_t)BYD_MIC_NOISE_GUARD_BAND)
    {
        /* 缓慢上升：在保护带内逐步提高底噪估计 */
        g_noise_floor += 1;
    }
    /* 超出保护带：不跟踪，那是音乐信号 */
}

/*********************************************************************
 * @fn      adaptive_map
 *
 * @brief   自适应阈值映射：基于动态底噪归一化到 0-36 级
 *          替代原有硬阈值映射（500-3200 固定），适应不同车载环境
 *
 * @param   raw - ADC 原始采样值（已增益）
 *
 * @return  target_index - 目标灯珠数量索引（0-36）
 */
__attribute__((section(".highcode")))
static uint8_t adaptive_map(uint16_t raw)
{
    /* 1. 减去底噪（使用增益前的固定底噪，避免增益后底噪被放大导致动态范围压缩） */
    uint16_t above_noise = (raw > AUDIO_ADC_BASELINE) ? (raw - AUDIO_ADC_BASELINE) : 0;

    /* 2. 动态范围（固定底噪到最大值） */
    uint16_t dynamic_max = AUDIO_ADC_MAX - AUDIO_ADC_BASELINE;

    /* 3. 归一化到 0-255 */
    uint16_t normalized = (uint16_t)((uint32_t)above_noise * 255u / dynamic_max);
    if (normalized > 255)
        normalized = 255;

    /* 4. 映射到 0-36 级 */
    return (uint8_t)(normalized * 36u / 255u);
}

/*********************************************************************
 * @fn      adc_val_to_rgb_mode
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

    /* 2) Update noise floor estimate (adaptive threshold). */
    update_noise_floor(smooth);

    /* 3) Adaptive threshold mapping to target bucket (0..36). */
    target_index = adaptive_map(smooth);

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

    /* 4) Beat detection (FastLED BeatDetector algorithm) */
    {
        /* Update slow background EMA */
        uint32_t bg = (uint32_t)g_beat_bg_ema * (100u - (uint32_t)BYD_MIC_BEAT_EMA_ALPHA_PCT)
                     + (uint32_t)smooth * (uint32_t)BYD_MIC_BEAT_EMA_ALPHA_PCT;
        g_beat_bg_ema = (uint16_t)(bg / 100u);

        /* Decrement cooldown */
        if(g_beat_cooldown > 0u)
            g_beat_cooldown--;

        /* Detect beat: current > background × threshold
         * On beat: jump bar graph directly to target (skip attack step) */
        if(g_beat_cooldown == 0u &&
           smooth > (uint16_t)((uint32_t)g_beat_bg_ema * (uint32_t)BYD_MIC_BEAT_THRESHOLD_RATIO / 100u))
        {
            if(target_index > rgb_color_mode_index)
                rgb_color_mode_index = target_index;
            g_beat_cooldown = (uint8_t)BYD_MIC_BEAT_COOLDOWN_FRAMES;
        }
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

/* @deprecated 已被 Audio_light_down_To_up 等函数取代 */
void Audio_Single_Detect(void)
{
	static uint32_t rgb_color_mode_index_backup;

	adc_val_to_rgb_mode();
	if(rgb_color_mode_index != rgb_color_mode_index_backup)
	{
		Audio_Single_change = 0;
		uint32_t RGB_write_value;

		rgb_color_mode_index_backup=rgb_color_mode_index;
		RGB_write_value=(RGB_Color_Tab[rgb_color_mode_index][0]<<16)|(RGB_Color_Tab[rgb_color_mode_index][1]<<8)|RGB_Color_Tab[rgb_color_mode_index][2];

		for(uint8_t jj=0;jj<RGB_LED_COUNT;jj++)
		{
			RGBdataArray[jj]=RGB_write_value;
		}

		Setting_25Group_RGB();
	}
}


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



