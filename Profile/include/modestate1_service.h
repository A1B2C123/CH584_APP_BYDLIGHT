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

#ifndef MODESTATE1_SERVICE_H
#define MODESTATE1_SERVICE_H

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
#define MODESTATE1_CHAR1         0           // RW uint8_t - Virtual Button (sleep_switch)
#define MODESTATE1_CHAR2         1           // R  JSON   - CHAR1 descriptor
#define MODESTATE1_CHAR3         2           // RW uint8_t - State2 sync
#define MODESTATE1_CHAR4         3           // R  JSON   - CHAR3 descriptor
#define MODESTATE1_CHAR5         4           // RW uint8_t - Race Mode (竞速开关)
#define MODESTATE1_CHAR6         5           // RW uint8_t - Flicker Frequency (闪烁频率)

// Simple Profile Service UUID
#define MODESTATE1_SERV_UUID     0x300B

// Key Pressed UUID
#define MODESTATE1_CHAR1_UUID    0x0017
#define MODESTATE1_CHAR2_UUID    0x1017
#define MODESTATE1_CHAR3_UUID    0x0018
#define MODESTATE1_CHAR4_UUID    0x1018
#define MODESTATE1_CHAR5_UUID    0x0019   // Race Mode (协议: 00000019-427D-...)
#define MODESTATE1_CHAR6_UUID    0x001A   // Flicker Frequency (协议: 0000001A-427D-...)
#define MODESTATE1_CHAR7_UUID    0x1019   // Race Mode JSON Description
#define MODESTATE1_CHAR8_UUID    0x101A   // Flicker Frequency JSON Description

// Simple Keys Profile Services bit fields
#define MODESTATE1_SERVICE       0x00000001

// Length of characteristic in bytes ( Default MTU is 23 )
#define MODESTATE1_CHAR1_LEN     20
#define MODESTATE1_CHAR2_LEN     20
#define MODESTATE1_CHAR3_LEN     64
#define MODESTATE1_CHAR4_LEN     20
#define MODESTATE1_CHAR5_LEN     1      // Race Mode (uint8_t)
#define MODESTATE1_CHAR6_LEN     1      // Flicker Frequency (uint8_t)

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
typedef void (*MODESTATE1Change_t)(uint8_t paramID, uint8_t *pValue, uint16_t len);

typedef struct
{
    MODESTATE1Change_t pfnMODESTATE1Change; // Called when characteristic value changes
} MODESTATE1CBs_t;

/*********************************************************************
 * API FUNCTIONS
 */

/*
 * MODESTATE1_AddService- Initializes the Simple GATT Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 */

extern bStatus_t MODESTATE1_AddService(uint32_t services);

/*
 * MODESTATE1_RegisterAppCBs - Registers the application callback function.
 *                    Only call this function once.
 *
 *    appCallbacks - pointer to application callbacks.
 */
extern bStatus_t MODESTATE1_RegisterAppCBs(MODESTATE1CBs_t *appCallbacks);

/*
 * MODESTATE1_SetParameter - Set a Simple GATT Profile parameter.
 *
 *    param - Profile parameter ID
 *    len - length of data to right
 *    value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 */
extern bStatus_t MODESTATE1_SetParameter(uint8_t param, uint8_t len, void *value);

/*
 * MODESTATE1_GetParameter - Get a Simple GATT Profile parameter.
 *
 *    param - Profile parameter ID
 *    value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 */
extern bStatus_t MODESTATE1_GetParameter(uint8_t param, void *value);

/*
 * MODESTATE1_Notify - Send notification.
 *
 *    connHandle - connect handle
 *    pNoti - pointer to structure to notify.
 */
extern bStatus_t MODESTATE1_Notify_CHAR1(uint16_t connHandle, attHandleValueNoti_t *pNoti);

extern bStatus_t MODESTATE1_Notify_CHAR3(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODESTATE1_Notify_CHAR5(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODESTATE1_Notify_CHAR6(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern uint16_t MODESTATE1_GetChar1NotifyCfg(uint16_t connHandle);
extern uint16_t MODESTATE1_GetChar3NotifyCfg(uint16_t connHandle);
extern uint16_t MODESTATE1_GetChar5NotifyCfg(uint16_t connHandle);
extern uint16_t MODESTATE1_GetChar6NotifyCfg(uint16_t connHandle);
/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
