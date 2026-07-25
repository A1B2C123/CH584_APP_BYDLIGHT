/********************************** (C) COPYRIGHT *******************************
 * File Name          : gattprofile.h
 * Author             : WCH
 * Version            : V1.0
 * Date               : 2018/12/11
 * Description        :
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

#ifndef EVENT_SERVICE_H
#define EVENT_SERVICE_H

#ifdef __cplusplus
extern "C" {
#endif

/*********************************************************************
 * INCLUDES
 */

/*********************************************************************
 * CONSTANTS
 */

// Profile Parameters
#define EVENT_CHAR1         0           // RW uint8_t - Profile Characteristic 1 value
#define EVENT_CHAR2         1           // RW uint8_t - Profile Characteristic 2 value
#define EVENT_CHAR3         2           // RW uint8_t - Profile Characteristic 3 value
#define EVENT_CHAR4         3           // RW uint8_t - Profile Characteristic 4 value
#define EVENT_CHAR5         4           // RW uint8_t - Profile Characteristic 4 value

// Simple Profile Service UUID
#define EVENT_SERV_UUID     0x3004

// Key Pressed UUID
#define EVENT_CHAR1_UUID    0x0021
#define EVENT_CHAR2_UUID    0x1021
#define EVENT_CHAR3_UUID    0x0022
#define EVENT_CHAR4_UUID    0x1022
#if (BYD_SN_STORE_ENABLE)
#define EVENT_CHAR5_UUID    0x3022     /* 工厂用途，普通车机不使用 */
#endif

// Simple Keys Profile Services bit fields
#define EVENT_SERVICE       0x00000001

// Length of characteristic in bytes ( Default MTU is 23 )
/* CHAR1 (0x0021) receives framed crypto protocol handshake frames from gateway.
 * Must accommodate GW_INIT_CHL (~69B), AUTH_RESULT (~18B), and future commands.
 * Recommended: 240 bytes (covers all handshake + encrypted payload scenarios). */
#define EVENT_CHAR1_LEN     240
#define EVENT_CHAR2_LEN     20
/* Response1 (0x0022) carries framed crypto protocol payload; needs to cover
 * handshake/error frames and encrypted TV event frames. */
#define EVENT_CHAR3_LEN     128
#define EVENT_CHAR4_LEN     20
#if (BYD_SN_STORE_ENABLE)
#define EVENT_CHAR5_LEN     32        /* SN写入命令：[0x01][25B SN][6B padding] */
#endif

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * Profile Callbacks
 */

// Callback when a characteristic value has changed
typedef void (*EVENTChange_t)(uint8_t paramID, uint8_t *pValue, uint16_t len);

typedef struct
{
    EVENTChange_t pfnEVENTChange; // Called when characteristic value changes
} EVENTCBs_t;

/*********************************************************************
 * API FUNCTIONS
 */

/*
 * EVENT_AddService- Initializes the Simple GATT Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 */

extern bStatus_t EVENT_AddService(uint32_t services);

/*
 * EVENT_RegisterAppCBs - Registers the application callback function.
 *                    Only call this function once.
 *
 *    appCallbacks - pointer to application callbacks.
 */
extern bStatus_t EVENT_RegisterAppCBs(EVENTCBs_t *appCallbacks);

/*
 * EVENT_SetParameter - Set a Simple GATT Profile parameter.
 *
 *    param - Profile parameter ID
 *    len - length of data to right
 *    value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 */
extern bStatus_t EVENT_SetParameter(uint8_t param, uint8_t len, void *value);

/*
 * EVENT_GetParameter - Get a Simple GATT Profile parameter.
 *
 *    param - Profile parameter ID
 *    value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 */
extern bStatus_t EVENT_GetParameter(uint8_t param, void *value);

/*
 * EVENT_Notify - Send notification.
 *
 *    connHandle - connect handle
 *    pNoti - pointer to structure to notify.
 */
extern bStatus_t EVENT_Notify_CHAR1(uint16_t connHandle, attHandleValueNoti_t *pNoti);

extern bStatus_t EVENT_Notify_CHAR2(uint16_t connHandle, attHandleValueNoti_t *pNoti);

extern bStatus_t EVENT_Notify_CHAR3(uint16_t connHandle, attHandleValueNoti_t *pNoti);

extern bStatus_t EVENT_Notify_CHAR4(uint16_t connHandle, attHandleValueNoti_t *pNoti);

#if (BYD_SN_STORE_ENABLE)
extern bStatus_t EVENT_Notify_CHAR5(uint16_t connHandle, attHandleValueNoti_t *pNoti);
#endif

extern uint16_t EVENT_GetChar3NotifyCfg(uint16_t connHandle);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
