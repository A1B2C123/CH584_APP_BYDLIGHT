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

#ifndef OTA_SERVICE_H
#define OTA_SERVICE_H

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
#define OTA_CHAR1         0           // RW uint8_t - Profile Characteristic 1 value
#define OTA_CHAR2         1           // RW uint8_t - Profile Characteristic 2 value
#define OTA_CHAR3         2           // RW uint8_t - Profile Characteristic 3 value
#define OTA_CHAR4         3           // RW uint8_t - Profile Characteristic 4 value
#define OTA_CHAR5         4           // RW uint8_t - Profile Characteristic 4 value

// Simple Profile Service UUID
#define OTA_SERV_UUID     0x3004

// Key Pressed UUID
#define OTA_CHAR1_UUID    0x200C
#define OTA_CHAR2_UUID    0x200D
#define OTA_CHAR3_UUID    0x200F
#define OTA_CHAR4_UUID    0x2013
#define OTA_CHAR5_UUID    0x2010

// Simple Keys Profile Services bit fields
#define OTA_SERVICE       0x00000001

// Length of characteristic in bytes ( Default MTU is 23 )
#define OTA_CHAR1_LEN     509
#define OTA_CHAR2_LEN     509
#define OTA_CHAR3_LEN     1
#define OTA_CHAR4_LEN     1
#define OTA_CHAR5_LEN     1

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
typedef void (*OTAChange_t)(uint8_t paramID, uint8_t *pValue, uint16_t len);

typedef struct
{
    OTAChange_t pfnOTAChange; // Called when characteristic value changes
} OTACBs_t;

/*********************************************************************
 * API FUNCTIONS
 */

/*
 * OTA_AddService- Initializes the Simple GATT Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 */

extern bStatus_t OTA_AddService(uint32_t services);

/*
 * OTA_RegisterAppCBs - Registers the application callback function.
 *                    Only call this function once.
 *
 *    appCallbacks - pointer to application callbacks.
 */
extern bStatus_t OTA_RegisterAppCBs(OTACBs_t *appCallbacks);

/*
 * OTA_SetParameter - Set a Simple GATT Profile parameter.
 *
 *    param - Profile parameter ID
 *    len - length of data to right
 *    value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 */
extern bStatus_t OTA_SetParameter(uint8_t param, uint8_t len, void *value);

/*
 * OTA_GetParameter - Get a Simple GATT Profile parameter.
 *
 *    param - Profile parameter ID
 *    value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 */
extern bStatus_t OTA_GetParameter(uint8_t param, void *value);

/*
 * OTA_Notify - Send notification.
 *
 *    connHandle - connect handle
 *    pNoti - pointer to structure to notify.
 */
extern bStatus_t OTA_Notify_CHAR2(uint16_t connHandle, attHandleValueNoti_t *pNoti);

extern bStatus_t OTA_Notify_CHAR3(uint16_t connHandle, attHandleValueNoti_t *pNoti);

extern bStatus_t OTA_Notify_CHAR4(uint16_t connHandle, attHandleValueNoti_t *pNoti);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
