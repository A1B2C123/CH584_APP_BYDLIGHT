/********************************** (C) COPYRIGHT *******************************
* File Name          : peripheral.h
* Author             : WCH
* Version            : V1.0
* Date               : 2018/12/11
* Description        : 
            
*******************************************************************************/

#ifndef PERIPHERAL_H
#define PERIPHERAL_H

#ifdef __cplusplus
extern "C"
{
#endif

/*********************************************************************
* INCLUDES
*/

/*********************************************************************
* CONSTANTS
*/
// Peripheral Task Events
#define SBP_START_DEVICE_EVT                              0x0001
#define SBP_PERIODIC_EVT        													0x0002
#define OTA_FLASH_ERASE_EVT                               0x0004
#define SBP_PARAM_UPDATE_EVT                              0x0008
#define OTA_FLASH_CRC_EVT                              		0x0010
#define OTA_STATUS_REPORT_EVT                             0x0020
#define BRIGHTNESS_REPORT_EVT                             0x0040
#define TOUCH_SLIDE_REPORT_EVT                            0x0080
#define BYD_OTA_ERASE_EVT                                 0x0100 /* BYD OTA: async erase of target bank (BYD_OTA_ProcessEraseEvent) */
#define BYD_OTA_PARSE_EVT                                 0x0200 /* BYD OTA: frame parse/CRC/flash-write/reply in task context */
#define MODEGROUP1_FANOUT_NOTIFY_EVT                      0x0400 /* State2 fanout notify: queued send with retry */
#define BYD_STATE2_CONNECT_SYNC_EVT                       0x0800 /* Delayed sync notify after connect (wait CCCD ready) */
#define TOUCH_CRYPTO_HANDSHAKE_EVT                        0x1000 /* Async crypto handshake (ECDH+ECDSA+HKDF, defer from GATT callback) */
#define TOUCH_GCM_TEST_EVT                                0x2000 /* GCM test: auto-trigger 3 encrypted slide events after handshake */
#define STATE2_DEFERRED_SYNC_EVT                          0x4000 /* Deferred State2 sync notify: batch consecutive CHAR writes into single snapshot */

// 触摸事件类型定义（文档 5.3：TV 格式，大端）
// - 单击/双击/长按：仅上报 1 字节 [T]
// - 上滑/下滑：上报 2 字节 [T,V]，其中 V=1~6
#define TOUCH_EVENT_CLICK         0x03 // 单击
#define TOUCH_EVENT_DOUBLE_CLICK  0x04 // 双击
#define TOUCH_EVENT_LONG_PRESS    0x05 // 长按
#define TOUCH_EVENT_SLIDE_UP      0x06 // 上滑
#define TOUCH_EVENT_SLIDE_DOWN    0x07 // 下滑
/*********************************************************************
* MACROS
*/
typedef struct
{
  uint16 connHandle;           // Connection handle of current connection
  uint16 connInterval;
  uint16 connSlaveLatency;
  uint16 connTimeout;
} peripheralConnItem_t;
/*********************************************************************
* FUNCTIONS
*/
//extern void S_TO_M_PeriodicTask(void);
/*
* Task Initialization for the BLE Application
*/
extern void Peripheral_Init( void );

/*
* Task Event Processor for the BLE Application
*/
extern uint16 Peripheral_ProcessEvent( uint8 task_id, uint16 events );

// 上报触摸事件
extern void Peripheral_ReportTouchEvent(uint8_t eventType, uint8_t eventValue);

// 设置触摸滑动条数据
extern void Peripheral_SetTouchSlideData(uint8_t direction, uint8_t steps);

// 设置亮度值
extern void Peripheral_SetBrightness(uint8_t brightness);

// 设置OTA状态
extern void Peripheral_SetOTAStatus(uint8_t status);

// OTA完成后的状态重置
extern void Peripheral_OTAComplete(void);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif