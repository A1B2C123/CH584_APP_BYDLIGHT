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
#define OTA_FLASH_ERASE_EVT                               0x0004
#define CHAR_ECHO_DEFERRED_EVT                            0x0002 /* Deferred CHAR echo: send notify outside GATT callback to avoid blePending */
#define STATE_SAVE_DEFERRED_EVT                           0x0008 /* Deferred DataFlash save: batch consecutive CHAR writes into single EEPROM cycle */
#define BYD_OTA_ERASE_EVT                                 0x0100 /* BYD OTA: async erase of target bank (BYD_OTA_ProcessEraseEvent) */
#define BYD_OTA_PARSE_EVT                                 0x0200 /* BYD OTA: frame parse/CRC/flash-write/reply in task context */
#define MODEGROUP1_FANOUT_NOTIFY_EVT                      0x0400 /* State2 fanout notify: queued send with retry */
#define BYD_STATE2_CONNECT_SYNC_EVT                       0x0800 /* Delayed sync notify after connect (wait CCCD ready) */
#define TOUCH_CRYPTO_HANDSHAKE_EVT                        0x1000 /* Async crypto handshake (ECDH+ECDSA+HKDF, defer from GATT callback) */
//#define TOUCH_GCM_TEST_EVT                                0x2000 /* GCM test: auto-trigger 3 encrypted slide events after handshake */
#define OTA_ROLLBACK_TEST_EVT                             0x2000 /* OTA rollback test: force reset during trial boot window */
#define STATE2_DEFERRED_SYNC_EVT                          0x4000 /* Deferred State2 sync notify: batch consecutive CHAR writes into single snapshot */
#define ECC_PRECOMPUTE_EVT                                0x0010 /* ECC k*G precompute: async recompute after cache used/corrupted */
#define ECC_CRC_CHECK_EVT                                 0x0020 /* ECC CRC check: periodic verify cache integrity every 1s */
#define AUTH_RESP_RETRY_EVT                               0x0040 /* AUTH_RESP timeout retry: resend if AUTH_RESULT not received */
#define OTA_VERIFY_PASS_EVT                               0x0080 /* A/B 分区验证通过：5 秒后标记 VERIFY_NORMAL */

// ECC 预计算触发源
#define PRECOMPUTE_TRIGGER_HANDSHAKE                      0x01   /* 签名用完缓存后触发 */
#define PRECOMPUTE_TRIGGER_DISCONNECT                     0x02   /* 断连后触发 */
#define PRECOMPUTE_TRIGGER_CRC_CHECK                      0x03   /* CRC 检测失败触发 */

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

// 设置OTA状态
extern void Peripheral_SetOTAStatus(uint8_t status);

// 温度 ADC BLE Notify 上报（测试用）
extern void temp_adc_notify(uint16_t adc_val);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
