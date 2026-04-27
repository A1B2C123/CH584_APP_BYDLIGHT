/********************************** (C) COPYRIGHT *******************************
 * File Name          : KEY.c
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
#include <stdint.h>
#include "HAL.h"
#include "protocol.h"
/**************************************************************************************************
 *                                        GLOBAL VARIABLES
 **************************************************************************************************/
//static uint8_t halKeySavedKeys; /* 保留按键最后的状态，用于查询是否有键值变化 */
const uint8_t AES_KEY[32] = {
    0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,
    0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F,
    0x10,0x11,0x12,0x13,0x14,0x15,0x16,0x17,
    0x18,0x19,0x1A,0x1B,0x1C,0x1D,0x1E,0x1F
};

const uint8_t AES_IV[16] = {
    0x00,0x01,0x02,0x03,0x04,0x05,0x06,0x07,
    0x08,0x09,0x0A,0x0B,0x0C,0x0D,0x0E,0x0F
};
/**************************************************************************************************
 *                                        FUNCTIONS - Local
 **************************************************************************************************/
/* Touch bar pins by schematic:
 * SDA -> PB4, SCL -> PB5, INT -> PB6
 */
#define CH59X_SDA_PIN								GPIO_Pin_4
#define CH59X_CLK_PIN								GPIO_Pin_5
#define CH59X_INT_PIN                               GPIO_Pin_6

// i2c driver
#define SET_SDA1                 		GPIOB_SetBits(CH59X_SDA_PIN)
#define CLR_SDA1                 		GPIOB_ResetBits(CH59X_SDA_PIN)
#define CHECKI2CSDA1()              GPIOB_ReadPortPin(CH59X_SDA_PIN)

#define SET_SCL1                 		GPIOB_SetBits(CH59X_CLK_PIN)
#define CLR_SCL1                 		GPIOB_ResetBits(CH59X_CLK_PIN)
/*****************************************************************************/
/*函 数 名：I2C_Delay														 */
/*功能描述：I2C延时															 */
/*函数说明：																 */
/*调用函数：																 */
/*全局变量：无																 */
/*输    入：无																 */
/*返    回：无																 */
/*设 计 者：						时间：									 */
/*修 改 者：						时间：									 */
/*版    本：																 */
/*****************************************************************************/
void KTDelay5us(void)
{
	mDelayuS(20);
}

void Send_NoAck1 (void)
{
	  SET_SDA1;   // SET SDA OUTPUT H
		KTDelay5us();
		SET_SCL1;
		KTDelay5us();
		CLR_SCL1;
		KTDelay5us();
		CLR_SDA1;
}

void Send_Ack1(void)
{
	  CLR_SDA1;
		KTDelay5us();
		SET_SCL1;
		KTDelay5us();
		CLR_SCL1;
		KTDelay5us();		
}	

void Send_Stop1(void)
{  
	  CLR_SDA1;
		KTDelay5us();	
	  SET_SCL1;
	  KTDelay5us();
	  CLR_SDA1;
		KTDelay5us();
		SET_SDA1;   // SET SDA OUTPUT H
		KTDelay5us();
		CLR_SCL1;
		GPIOB_ModeCfg(CH59X_SDA_PIN, GPIO_ModeIN_PU);
		GPIOB_ModeCfg(CH59X_CLK_PIN, GPIO_ModeIN_PU);		
}

void Send_Start1 (void)
{	
	  GPIOB_SetBits(CH59X_SDA_PIN|CH59X_CLK_PIN);
	  GPIOB_ModeCfg(CH59X_SDA_PIN|CH59X_CLK_PIN, GPIO_ModeOut_PP_5mA);			
	  SET_SDA1;   // SET SDA OUTPUT H
		KTDelay5us();
		SET_SCL1;
		KTDelay5us();
		CLR_SDA1;
		KTDelay5us();
		CLR_SCL1;
}

unsigned char Read_Data1(void)
{
		uint8_t read_data=0x0;
		uint8_t read_bit_pointer=0x80;
		uint8_t i;

	  GPIOB_ModeCfg(CH59X_SDA_PIN, GPIO_ModeIN_PU);
		KTDelay5us();	  
		for (i=0;i<8;i++)
		{
			SET_SCL1; 
			KTDelay5us();
			if(!CHECKI2CSDA1())
			{
				read_data &=~(read_bit_pointer>>i);	
			}			
			else
			{
				read_data |=(read_bit_pointer>>i);
			}
			CLR_SCL1;
			KTDelay5us();			
		}	
	  GPIOB_ResetBits(CH59X_SDA_PIN);
	  GPIOB_ModeCfg(CH59X_SDA_PIN, GPIO_ModeOut_PP_5mA);	
	  KTDelay5us();	
		return read_data;
}

uint8_t Send_Data1(uint8_t DATA1)
{
		uint8_t varibale=0x80;
		uint8_t i;
		uint8_t status1;
		
		for (i=0;i<8;i++)
		{
			 if((DATA1&(varibale>>i))==0)
			 {
					CLR_SDA1;
			 }	 
			 else
			 {
					SET_SDA1;
		   }
			 KTDelay5us();
			 SET_SCL1;
			 KTDelay5us();
			 CLR_SCL1;
			 KTDelay5us();
		}
	  GPIOB_ModeCfg(CH59X_SDA_PIN, GPIO_ModeIN_PU); 
		KTDelay5us();
		SET_SCL1;
		if(!CHECKI2CSDA1())
		{
				status1=1;
		}			
    else
		{
				status1=0;
	  }
		KTDelay5us();
		CLR_SCL1;
	  GPIOB_ResetBits(CH59X_SDA_PIN);
	  GPIOB_ModeCfg(CH59X_SDA_PIN, GPIO_ModeOut_PP_5mA);	
	  KTDelay5us();
		return status1;
}

void Touch_Word_Write(uint8_t device_address, uint8_t Data1, uint8_t Data2)
{	
		Send_Start1();
		if(Send_Data1(device_address & 0xFE) != _I2C_OK)
		{    	
			PRINT("FAIL 11\n");
			return;
		}		
		if(Send_Data1(Data1) != _I2C_OK)
		{    	
			PRINT("FAIL 22\n");
			return;
		}
		if(Send_Data1(Data2) != _I2C_OK)
		{    	
			PRINT("FAIL 33\n");
			return;
		}		
		Send_Stop1();
}

uint8_t Touch_Word_Read(uint8_t device_address)
{
	  uint8_t  readdata_low,readdata_high;

		Send_Start1();
		if(Send_Data1(device_address | 0x01) != _I2C_OK)
		{    	
			PRINT("FAIL 44\n");
			return _FAIL;
		}
		
		readdata_high = Read_Data1();
		Send_Ack1();
		readdata_low = Read_Data1();
		Send_NoAck1();
		Send_Stop1();					
		
		return(readdata_high&0x3f);
}
/**************************************************************************************************
 * @fn      HAL_KeyInit
 *
 * @brief   Initilize Key Service
 *
 * @param   none
 *
 * @return  None
 **************************************************************************************************/
void HAL_KeyInit(void)
{
	GPIOB_ModeCfg(CH59X_SDA_PIN | CH59X_CLK_PIN, GPIO_ModeIN_PU);
	GPIOB_ModeCfg(CH59X_INT_PIN, GPIO_ModeIN_PU);
//	GPIOA_ModeCfg(GPIO_Pin_10, GPIO_ModeIN_Floating);   //power key
//	GPIOB_ModeCfg(GPIO_Pin_12, GPIO_ModeIN_PU);   //SH3001 INT  
//	GPIOB_ModeCfg(GPIO_Pin_10|GPIO_Pin_11, GPIO_ModeIN_Floating);   //usb in   GPIOB_ReadPortPin(GPIO_Pin_10)
	tmos_start_task(halTaskID, HAL_KEY_EVENT, HAL_KEY_POLLING_VALUE); /* Kick off polling 100ms*/  
//	Protocol_Init(AES_KEY, AES_IV);
}
/**************************************************************************************************
 * @fn      HAL_KeyPoll
 *
 * @brief   Called by hal_driver to poll the keys
 *
 * @param   None
 *
 * @return  None
 **************************************************************************************************/
void HAL_KeyPoll(void)
{
	uint16_t	RoughCalib_Value;
	uint16_t  adcBuff[20];
	
    /* 单通道采样：选择adc通道1做采样，对应 PA5引脚， 带数据校准功能 */
//    PRINT("\n2.Single channel sampling...\n");
    GPIOA_ModeCfg(GPIO_Pin_5, GPIO_ModeIN_Floating);
    ADC_ExtSingleChSampInit(SampleFreq_8, ADC_PGA_0);

    RoughCalib_Value = ADC_DataCalib_Rough(); // 用于计算ADC内部偏差，记录到全局变量 RoughCalib_Value中
//    PRINT("RoughCalib_Value =%d \n", RoughCalib_Value);

    ADC_ChannelCfg(1);

    for(uint8_t i = 0; i < 20; i++)
    {
        adcBuff[i] = ADC_ExcutSingleConver() + RoughCalib_Value; // 连续采样20次
    }
//    for(uint8_t i = 0; i < 20; i++)
//    {
//        PRINT("%d \n", adcBuff[i]); // 注意：由于ADC内部偏差的存在，当采样电压在所选增益范围极限附近的时候，可能会出现数据溢出的现象
//    }
	

}

/******************************** endfile @ key ******************************/
