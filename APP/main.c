/********************************** (C) COPYRIGHT *******************************
 * File Name          : main.c
 * Author             : WCH
 * Version            : V1.0
 * Date               : 2020/08/06
 * Description        : ??��????????????????????????
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
/* ???????? */
#include "CONFIG.h"
#include "CH58x_common.h"
#include "HAL.h"
#include "gattprofile.h"
#include "peripheral.h"
#include "OTA.h"
#include "OTAprofile.h"
#include "include/byd_ota.h"
#include "devinfo_service.h"
#include "sn_store.h"
#include "dut_mode.h"

/* ????????Image */
unsigned char CurrImageFlag = 0xff;
/*********************************************************************
 * GLOBAL TYPEDEFS
 */
__attribute__((aligned(4))) uint32_t MEM_BUF[BLE_MEMHEAP_SIZE / 4];

#if(defined(BLE_MAC)) && (BLE_MAC == TRUE)
const uint8_t MacAddr[6] = {0x84, 0xC2, 0xE4, 0x03, 0x02, 0x02};
#endif

/* ????APP?��??????��?? */
const uint32_t Address = 0xFFFFFFFF;
__attribute__((aligned(4))) uint32_t Image_Flag __attribute__((section(".ImageFlag"))) = (uint32_t)&Address;

/* OTA CRC32 + 镜像分区绑定 header 占位
 * 布局由 OTA_CrcHeader_t packed struct 保证，不依赖编译器排列。
 * patch_crc32 填入 fw_size/crc32/magic/link_base。 */
#include "ota_crc.h"
__attribute__((aligned(4)))
const OTA_CrcHeader_t g_ota_header __attribute__((section(".ota_crc"))) = {
    .fw_size   = 0x00000000,
    .crc32     = 0xFFFFFFFF,
    .magic     = OTA_MAGIC_VALUE,
    .link_base = 0x00000000,   /* patch_crc32 填入实际值 */
    .reserved  = 0x00000000,
};
/* ????????????????flash?????????????��????????��??��??????????��????? */
/*********************************************************************
 * @fn      ReadImageFlag
 *
 * @brief   ????????????Image?????DataFlash??????????????ImageA
 *
 * @return  none
 */
void ReadImageFlag(void)
{
    OTADataFlashInfo_t p_image_flash;

    EEPROM_READ(OTA_DATAFLASH_ADD, &p_image_flash, sizeof(OTADataFlashInfo_t));
    CurrImageFlag = p_image_flash.ActiveFlag;

    /* 程序第一次执行，或者没有更新过，以后更新后在擦除DataFlash */
    if((CurrImageFlag != PART_FLAG_A) && (CurrImageFlag != PART_FLAG_B))
    {
        CurrImageFlag = PART_FLAG_A;
    }
}
/*********************************************************************
 * @fn      main
 *
 * @brief   ??????
 *
 * @return  none
 */
__attribute__((section(".highcode")))
__attribute__((noinline))
void Main_Circulation(void)
{
    static uint32_t loop_cnt = 0;
    while(1)
    {
        TMOS_SystemProcess();
        if(++loop_cnt >= 50000)
        {
            loop_cnt = 0;
           // PRINT("[APP] alive loop %u\r\n", loop_cnt);
        }
    }
}

int main(void)
{
#if(defined(DCDC_ENABLE)) && (DCDC_ENABLE == TRUE)
    PWR_DCDCCfg(ENABLE);
#endif
    HSECFG_Capacitance(HSECap_18p);
    SetSysClock(SYSCLK_FREQ);
#if (defined(HAL_SLEEP)) && (HAL_SLEEP == TRUE)
    GPIOA_ModeCfg(GPIO_Pin_All, GPIO_ModeIN_PU);
    GPIOB_ModeCfg(GPIO_Pin_All, GPIO_ModeIN_PU);
#endif
#ifdef DEBUG
    /* BYD RGB MCU(1).pdf debug header:
     * TXD1 -> PB13, RXD1 -> PB12
     */
    GPIOPinRemap(ENABLE, RB_PIN_UART1);
    GPIOB_SetBits(GPIO_Pin_13);
    GPIOB_ModeCfg(GPIO_Pin_12, GPIO_ModeIN_PU);
    GPIOB_ModeCfg(GPIO_Pin_13, GPIO_ModeOut_PP_5mA);
    UART1_DefInit();
#endif   
    PRINT("%s\n", VER_LIB);

    /* DUT/DTM 模式检测（必须放在 ReadImageFlag/SnStore_Init/业务日志之前） */
#if (BYD_DUT_MODE_ENABLE)
    GPIOB_ModeCfg(GPIO_Pin_12, GPIO_ModeIN_PU);
    if(DutMode_ShouldEnter())
    {
        DutMode_Main();     /* 永不返回，不会打印 APP Firmware Version */
    }
#endif

    PRINT("APP Firmware Version: %s\n", devInfoFirmwareRev);
    ReadImageFlag();
    SnStore_Init();
    CH58x_BLEInit();
    HAL_Init();		       
    GAPRole_PeripheralInit();
    Peripheral_Init();
	  //app?��?????��????擦撒擦撒吃撒擦拭
//	  SwitchImageFlag(0xff);
    Main_Circulation();
    
}

/******************************** endfile @ main ******************************/
