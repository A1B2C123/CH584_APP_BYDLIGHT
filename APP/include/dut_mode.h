#ifndef DUT_MODE_H
#define DUT_MODE_H

#include <stdint.h>

/*********************************************************************
 * DUT/DTM 模式（RF Direct Test Mode）
 * 
 * 上电时检测 PB12（RXD1）是否被治具短接到 GND。
 * 如果是，则进入 DTM 模式，不启动正常 APP 蓝牙业务。
 * 否则走正常 APP 启动流程。
 *
 * Usage:
 *   if (DutMode_ShouldEnter()) {
 *       DutMode_Main();     // 永不返回
 *   }
 *   // 正常 APP 初始化...
 *********************************************************************/

/* 检测 PB12 是否稳定为低电平（被治具短接） */
uint8_t DutMode_ShouldEnter(void);

/* 进入 DTM 模式主循环（永不返回） */
void DutMode_Main(void);

/* Called from the DTM loop; it never writes to the DTM UART. */
void DutMode_RgbBlinkPoll(void);

/* IRQ/parser-safe event latches. RGB frames are sent only by BlinkPoll. */
void DutMode_RgbSignalUartCommand(void);
void DutMode_RgbSignalUartError(void);

#endif /* DUT_MODE_H */
