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
#define HAL_LED_POLLING_VALUE    		10
#define CH59X_RGB_Brightness                0.6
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
//白色：rgb(255,255,255)
//黑色：rgb(0,0,0)
//红色：rgb(255,0,0)
//绿色：rgb(0,255,0)
//蓝色：rgb(0,0,255)
//青色：rgb(0,255,255)
//紫色：rgb(255,0,255)
/* 连接一个LED用于监控演示程序的进度,低电平LED亮 */

#define RGB_WHITE    	0x808080    //0x000008 bule   0x080808 white    GRB
#define RGB_ORANGE    0x800000		//0x080800
#define RGB_RED    		0x800000
#define RGB_BLUE    	0x000080
#define RGB_GREEN    	0x008000
#define RGB_BLACK    	0x000000
#define RGB_Yellow    0x808000
#define RGB_Cyan    	0x008080
#define RGB_Magenta   0x800080

#define RGB_Sienna3    	0xCD6839
#define RGB_RosyBrown1  0xFFC0CB


//#define SHOW_RGB_COLOR   RGB_BLUE

//#define HAL_LED_OFF_RED()     GPIOA_SetBits(GPIO_Pin_15)
//#define HAL_LED_OFF_WHITE()		GPIOA_SetBits(GPIO_Pin_14)
//
//#define HAL_LED_ON_RED()      GPIOA_ResetBits(GPIO_Pin_15)
//#define HAL_LED_ON_WHITE()		GPIOA_ResetBits(GPIO_Pin_14)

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
void Effect_Wave(void);
void Audio_light_down_To_up(void);
void Audio_light_up_To_down(void);
void Audio_light_middle_To_side(void);
void Audio_light_side_To_middle(void);
/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
