/********************************** (C) COPYRIGHT *******************************
 * File Name          : dut_mode.c
 * Author             : BYD_LED
 * Description        : DUT/DTM 模式入口检测与主循环
 *
 * PB12 (RXD1) 被治具短接到 GND 时进入 RF Direct Test Mode。
 * 检测采用多次采样消抖，避免上电毛刺误触发。
 *******************************************************************************/

#include "CONFIG.h"
#include "CH58x_common.h"
#include "dut_mode.h"
#include "rf_test.h"
#include "LED.h"

/* 引用 LED 驱动全局变量 */
extern float RGB_Brightness;
extern uint32_t RGBdataArray[RGB_LED_COUNT];

/*********************************************************************
 * DutMode_ShouldEnter
 *
 * 检测 PB12 是否稳定为低电平（被治具短接到 GND）。
 * 先延时躲过上电毛刺，再连续采样多次，全部为低才判定进入。
 *
 * 返回：1 = 进入 DUT 模式，0 = 正常启动
 *********************************************************************/
uint8_t DutMode_ShouldEnter(void)
{
#if (BYD_DUT_MODE_ENABLE == 0)
    return 0;
#else
    volatile uint32_t i;
    uint8_t sample;
    uint8_t low_count = 0;

    /* 等待上电稳定 */
    for(i = 0; i < BYD_DUT_ENTER_BOOT_DELAY_MS; i++)
        mDelayuS(1000);

    /* 连续采样 N 次，每次间隔，全部为低才确认 */
    for(sample = 0; sample < BYD_DUT_ENTER_SAMPLE_CNT; sample++)
    {
        if(BYD_DUT_ENTER_PORT_READ(BYD_DUT_ENTER_PIN) == 0)
            low_count++;
        for(i = 0; i < BYD_DUT_ENTER_SAMPLE_MS; i++)
            mDelayuS(1000);
    }

    return (low_count >= BYD_DUT_ENTER_SAMPLE_CNT) ? 1 : 0;
#endif
}

/*********************************************************************
 * DutMode_Uart1Init
 *
 * DTM 专用 UART1 初始化，包含 RX 中断使能。
 * 与 main.c 中 #ifdef DEBUG 的串口初始化不同，
 * DTM 需要 UART1 RX 中断来接收 HCI 命令。
 *********************************************************************/
static void DutMode_Uart1Init(void)
{
    /* 配置 PB13(TXD1) 推挽输出, PB12(RXD1) 上拉输入 */
    GPIOB_SetBits(GPIO_Pin_13);
    GPIOB_ModeCfg(GPIO_Pin_12, GPIO_ModeIN_PU);
    GPIOB_ModeCfg(GPIO_Pin_13, GPIO_ModeOut_PP_5mA);

    /* 重映射 UART1 到 PB12/PB13 */
    GPIOPinRemap(ENABLE, RB_PIN_UART1);

    /* UART1 基本初始化（115200 8N1） */
    UART1_DefInit();

    /* 配置 7 字节触发 + 使能 RX 中断 */
    UART1_ByteTrigCfg(UART_7BYTE_TRIG);
    UART1_INTCfg(ENABLE, RB_IER_RECV_RDY | RB_IER_LINE_STAT);
    PFIC_EnableIRQ(UART1_IRQn);

    PRINT("DUT: UART1 (PB12/PB13) 115200 8N1, IRQ enabled\r\n");
}

/*********************************************************************
 * DutMode_RgbHint
 *
 * DOT 模式 RGB 静态提示：前一半灯珠红色，后一半蓝色。
 * 不依赖 HAL_Init / LED_Init，直接操作 WS2812 驱动。
 *********************************************************************/
#if (BYD_DUT_RGB_HINT_ENABLE)
static void DutMode_RgbHint(void)
{
    uint8_t i;

    /* 使能 RGB VCC */
    GPIOA_SetBits(CH59X_RGB_VCC_ON);
    GPIOA_ModeCfg(CH59X_RGB_VCC_ON, GPIO_ModeOut_PP_20mA);
    GPIOA_ResetBits(CH59X_RGB_DI);
    GPIOA_ModeCfg(CH59X_RGB_DI, GPIO_ModeOut_PP_20mA);

    RGB_Brightness = 0.2f;

    for(i = 0; i < RGB_LED_COUNT; i++)
    {
        if(i < (RGB_LED_COUNT / 2u))
            RGBdataArray[i] = 0xFF0000u;   /* red */
        else
            RGBdataArray[i] = 0x0000FFu;   /* blue */
    }

    Setting_25Group_RGB();
}
#endif

/*********************************************************************
 * DutMode_Main
 *
 * DTM 模式主函数：初始化 BLE 底层 + DTM RF 角色 + UART 命令处理。
 * 不调用 ReadImageFlag、SnStore_Init、项目 HAL_Init、
 * GAPRole_PeripheralInit、Peripheral_Init 等业务初始化。
 *
 * 永不返回。
 *********************************************************************/
void DutMode_Main(void)
{
    PRINT("DUT: enter Direct Test Mode, PB12 low confirmed\r\n");

    /* DTM 专用 UART1 初始化（含 RX 中断） */
    DutMode_Uart1Init();

#if (BYD_DUT_RGB_HINT_ENABLE)
    /* RGB 静态提示：前 12 红、后 12 蓝 */
    DutMode_RgbHint();
#endif

    /* BLE 库底层初始化（仅内存/SNV/IRQ/低功耗回调，不注册 GATT 服务） */
    CH58x_BLEInit();

    /* DTM RF 角色初始化 */
    RFRole_Init();

    /* DTM 命令处理循环（永不返回） */
    DtmProcess();
}
