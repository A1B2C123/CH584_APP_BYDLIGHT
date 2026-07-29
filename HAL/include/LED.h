/********************************** (C) COPYRIGHT *******************************
 * File Name          : LED.h
 * Author             : WCH
 * Version            : V1.0
 * Date               : 2016/04/12
 * Description        :
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
#ifndef __LED_H
#define __LED_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * CONSTANTS
 */
#define HAL_LED_POLLING_VALUE    		50
#define CH59X_RGB_Brightness                0.6  /* 已废弃，使用全局变量 RGB_Brightness */

/* 灯珠数量衍生宏（基于 CONFIG.h 中的 BYD_RGB_LED_COUNT） */
#define RGB_LED_COUNT                       BYD_RGB_LED_COUNT
#define RGB_LED_INDEX_MAX                   (RGB_LED_COUNT - 1)
#if (RGB_LED_COUNT == 24)
 /* 24灯双中心：左中心11，右中心12 */
 #define RGB_LED_CENTER_L                   11u
 #define RGB_LED_CENTER_R                   12u
 #define RGB_LED_CENTER                     11u  /* 竞速模式主中心 */
#else
 /* 25灯单中心：中心12 */
 #define RGB_LED_CENTER_L                   12u
 #define RGB_LED_CENTER_R                   12u
 #define RGB_LED_CENTER                     12u
#endif
/* BYD RGB MCU(1).pdf net mapping:
 * DET        -> PA4(A0)
 * RGB DI     -> PA5
 * RGB VCC ON -> PA14
 * MIC IN     -> PA15(A5)
 */
#define CH59X_DET_PIN                        GPIO_Pin_4
#define CH59X_DET_CH                         0
#define CH59X_RGB_DI                         GPIO_Pin_5
#define CH59X_RGB_VCC_ON                     GPIO_Pin_14
#define CH59X_MIC_IN_PIN                     GPIO_Pin_15
#define CH59X_MIC_IN_CH                      5
/* LEDS - The LED number is the same as the bit position */
/* 颜色宏为 GRB 格式，50%亮度（0x80），例如 RGB_RED = GRB(0x00,0x80,0x00) */

#define RGB_WHITE    	0x808080    // GRB: G=0x80, R=0x80, B=0x80 即50%白
#define RGB_ORANGE    0x800000		// GRB: G=0x80, R=0x00, B=0x00
#define RGB_RED    		0x800000
#define RGB_BLUE    	0x000080
#define RGB_GREEN    	0x008000
#define RGB_BLACK    	0x000000
#define RGB_Yellow    0x808000
#define RGB_Cyan    	0x008080
#define RGB_Magenta   0x800080

#define RGB_Sienna3    	0xCD6839
#define RGB_RosyBrown1  0xFFC0CB


/**
 * @brief   Initialize LED Service.
 */
void HAL_LedInit(void);

/**
 * @brief   update time LED Service.
 */
void HalLedUpdate(void);
void Setting_25Group_RGB(void);

void Effect_Breath(void);
void Effect_Breath_ResetPhase(void);
void Effect_Wave(void);
void Audio_light_down_To_up(void);
void Audio_light_up_To_down(void);
void Audio_light_middle_To_side(void);
void Audio_light_side_To_middle(void);

void Effect_Speed_TriFlow(uint8_t flicker_freq);
/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
