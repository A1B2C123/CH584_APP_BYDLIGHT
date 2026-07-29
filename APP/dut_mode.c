/********************************** (C) COPYRIGHT *******************************
 * File Name          : dut_mode.c
 * Author             : BYD_LED
 * Description        : DUT/DTM entry detection and main loop.
 *******************************************************************************/

#include "CONFIG.h"
#include "HAL.h"
#include "CH58x_common.h"
#include "dut_mode.h"
#include "rf_test.h"
#include "LED.h"

extern float RGB_Brightness;
extern uint32_t RGBdataArray[RGB_LED_COUNT];

/*********************************************************************
 * @fn      DutMode_ShouldEnter
 *
 * @brief   Sample PB12 at power-up. Enter DUT mode only when PB12 stays low
 *          for the full debounce window.
 *
 * @return  1: enter DUT mode, 0: normal boot.
 */
uint8_t DutMode_ShouldEnter(void)
{
#if (BYD_DUT_MODE_ENABLE == 0)
    return 0;
#else
    volatile uint32_t i;
    uint8_t sample;
    uint8_t low_count = 0;

    for(i = 0; i < BYD_DUT_ENTER_BOOT_DELAY_MS; i++)
    {
        mDelayuS(1000);
    }

    for(sample = 0; sample < BYD_DUT_ENTER_SAMPLE_CNT; sample++)
    {
        if(BYD_DUT_ENTER_PORT_READ(BYD_DUT_ENTER_PIN) == 0)
        {
            low_count++;
        }

        for(i = 0; i < BYD_DUT_ENTER_SAMPLE_MS; i++)
        {
            mDelayuS(1000);
        }
    }

    return (low_count >= BYD_DUT_ENTER_SAMPLE_CNT) ? 1 : 0;
#endif
}

static void DutMode_Uart1Init(void)
{
    GPIOB_SetBits(GPIO_Pin_13);
    GPIOB_ModeCfg(GPIO_Pin_12, GPIO_ModeIN_PU);
    GPIOB_ModeCfg(GPIO_Pin_13, GPIO_ModeOut_PP_5mA);

    GPIOPinRemap(ENABLE, RB_PIN_UART1);

    UART1_DefInit();
    UART1_ByteTrigCfg(UART_7BYTE_TRIG);
    UART1_INTCfg(ENABLE, RB_IER_RECV_RDY | RB_IER_LINE_STAT);
    PFIC_EnableIRQ(UART1_IRQn);
}

#if (BYD_DUT_RGB_HINT_ENABLE)
static uint8_t s_dut_rgb_initialized;
static uint8_t s_dut_rgb_on;
static uint32_t s_dut_rgb_last_tick;
static volatile uint8_t s_dut_rgb_uart_event;
static uint8_t s_dut_rgb_signal_active;
static uint8_t s_dut_rgb_signal_on;
static uint8_t s_dut_rgb_signal_count;
static uint32_t s_dut_rgb_signal_color;
static uint32_t s_dut_rgb_signal_tick;

#define DUT_RGB_YELLOW              0xFFFF00u
#define DUT_RGB_GREEN               0x00FF00u
#define DUT_RGB_BLUE                0x0000FFu
#define DUT_RGB_CYAN                0x00FFFFu
#define DUT_RGB_WHITE               0xFFFFFFu
#define DUT_RGB_RED                 0xFF0000u
#define DUT_RGB_PULSE_MS            150u
#define DUT_RGB_EVENT_MS            100u
#define DUT_RGB_EVENT_CMD           0x01u
#define DUT_RGB_EVENT_ERROR         0x02u

static void DutMode_RgbApplySolid(uint32_t color)
{
    uint8_t i;

    for(i = 0; i < RGB_LED_COUNT; i++)
    {
        RGBdataArray[i] = color;
    }

    Setting_25Group_RGB();
}

static void DutMode_RgbApply(uint8_t on)
{
    uint8_t i;

    for(i = 0; i < RGB_LED_COUNT; i++)
    {
        if(on == 0u)
        {
            RGBdataArray[i] = RGB_BLACK;
        }
        else
        {
            RGBdataArray[i] = DUT_RGB_CYAN;
        }
    }

    Setting_25Group_RGB();
}

static void DutMode_RgbPulse(uint32_t color, uint8_t count)
{
    uint8_t i;

    for(i = 0u; i < count; i++)
    {
        DutMode_RgbApplySolid(color);
        mDelaymS(DUT_RGB_PULSE_MS);
        DutMode_RgbApplySolid(RGB_BLACK);
        mDelaymS(DUT_RGB_PULSE_MS);
    }
}

static void DutMode_RgbBlinkInit(void)
{
    GPIOA_SetBits(CH59X_RGB_VCC_ON);
    GPIOA_ModeCfg(CH59X_RGB_VCC_ON, GPIO_ModeOut_PP_20mA);
    GPIOA_ResetBits(CH59X_RGB_DI);
    GPIOA_ModeCfg(CH59X_RGB_DI, GPIO_ModeOut_PP_20mA);

    RGB_Brightness = 0.2f;
    s_dut_rgb_on = 1u;
    s_dut_rgb_initialized = 1u;
    /* Yellow means the PB12 strap was accepted and DUT init has started. */
    DutMode_RgbApplySolid(DUT_RGB_YELLOW);
}

static void DutMode_RgbMarkBleReady(void)
{
    /* Green double-pulse means the BLE stack base init returned. */
    DutMode_RgbPulse(DUT_RGB_GREEN, 2u);
}

static void DutMode_RgbMarkRfReady(void)
{
    /* Blue double-pulse means the RF direct-test role is ready. */
    DutMode_RgbPulse(DUT_RGB_BLUE, 2u);
    s_dut_rgb_on = 1u;
    s_dut_rgb_last_tick = SYS_GetSysTickCnt();
    DutMode_RgbApply(s_dut_rgb_on);
}

void DutMode_RgbSignalUartCommand(void)
{
    s_dut_rgb_uart_event = DUT_RGB_EVENT_CMD;
}

void DutMode_RgbSignalUartError(void)
{
    s_dut_rgb_uart_event = DUT_RGB_EVENT_ERROR;
}

void DutMode_RgbBlinkPoll(void)
{
    uint32_t now;
    const uint32_t interval_ticks = ((uint32_t)FREQ_SYS / 1000u) *
                                    BYD_DUT_RGB_BLINK_INTERVAL_MS;

    uint8_t event;

    if(s_dut_rgb_initialized == 0u)
    {
        return;
    }

    now = SYS_GetSysTickCnt();
    event = s_dut_rgb_uart_event;
    if(event != 0u)
    {
        s_dut_rgb_uart_event = 0u;
        s_dut_rgb_signal_active = 1u;
        s_dut_rgb_signal_on = 1u;
        s_dut_rgb_signal_count = (event == DUT_RGB_EVENT_ERROR) ? 3u : 1u;
        s_dut_rgb_signal_color = (event == DUT_RGB_EVENT_ERROR) ? DUT_RGB_RED : DUT_RGB_WHITE;
        s_dut_rgb_signal_tick = now;
        DutMode_RgbApplySolid(s_dut_rgb_signal_color);
        return;
    }

    if(s_dut_rgb_signal_active != 0u)
    {
        if((uint32_t)(now - s_dut_rgb_signal_tick) <
           ((uint32_t)FREQ_SYS / 1000u) * DUT_RGB_EVENT_MS)
        {
            return;
        }

        s_dut_rgb_signal_tick = now;
        if(s_dut_rgb_signal_on != 0u)
        {
            s_dut_rgb_signal_on = 0u;
            DutMode_RgbApplySolid(RGB_BLACK);
            return;
        }

        if(--s_dut_rgb_signal_count == 0u)
        {
            s_dut_rgb_signal_active = 0u;
            s_dut_rgb_on = 1u;
            s_dut_rgb_last_tick = now;
            DutMode_RgbApply(s_dut_rgb_on);
            return;
        }

        s_dut_rgb_signal_on = 1u;
        DutMode_RgbApplySolid(s_dut_rgb_signal_color);
        return;
    }

    if(s_dut_rgb_last_tick == 0u)
    {
        s_dut_rgb_last_tick = now;
        return;
    }

    if((uint32_t)(now - s_dut_rgb_last_tick) >= interval_ticks)
    {
        s_dut_rgb_last_tick = now;
        s_dut_rgb_on ^= 1u;
        DutMode_RgbApply(s_dut_rgb_on);
    }
}
#else
void DutMode_RgbBlinkPoll(void)
{
}

void DutMode_RgbSignalUartCommand(void)
{
}

void DutMode_RgbSignalUartError(void)
{
}
#endif

void DutMode_Main(void)
{
    DutMode_Uart1Init();
    PRINT("%s\n", VER_LIB);

#if (BYD_DUT_RGB_HINT_ENABLE)
    DutMode_RgbBlinkInit();
#endif

    CH58x_BLEInit();
#if (BYD_DUT_RGB_HINT_ENABLE)
    DutMode_RgbMarkBleReady();
#endif
    RFRole_Init();
#if (BYD_DUT_RGB_HINT_ENABLE)
    DutMode_RgbMarkRfReady();
#endif
    DtmProcess();
}
