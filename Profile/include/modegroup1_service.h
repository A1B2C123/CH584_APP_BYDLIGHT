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

#ifndef MODEGROUP1_SERVICE_H
#define MODEGROUP1_SERVICE_H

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
#define MODEGROUP1_CHAR1          0           // RW uint8_t - Profile Characteristic 1 value
#define MODEGROUP1_CHAR2          1           // RW uint8_t - Profile Characteristic 2 value
#define MODEGROUP1_CHAR3          2           // RW uint8_t - Profile Characteristic 3 value
#define MODEGROUP1_CHAR4          3           // RW uint8_t - Profile Characteristic 4 value
#define MODEGROUP1_CHAR5          4           // RW uint8_t - Profile Characteristic 5 value
#define MODEGROUP1_CHAR6          5           // RW uint8_t - Profile Characteristic 6 value
#define MODEGROUP1_CHAR7          6           // RW uint8_t - Profile Characteristic 7 value
#define MODEGROUP1_CHAR8          7           // RW uint8_t - Profile Characteristic 8 value
#define MODEGROUP1_CHAR9          8           // RW uint8_t - Profile Characteristic 9 value
#define MODEGROUP1_CHAR10         9           // RW uint8_t - Profile Characteristic 10 value
#define MODEGROUP1_CHAR11         10          // RW uint8_t - Profile Characteristic 11 value
#define MODEGROUP1_CHAR12         11          // RW uint8_t - Profile Characteristic 12 value
#define MODEGROUP1_CHAR13         12          // RW uint8_t - Profile Characteristic 13 value
#define MODEGROUP1_CHAR14         13          // RW uint8_t - Profile Characteristic 14 value
#define MODEGROUP1_CHAR15         14          // RW uint8_t - Profile Characteristic 15 value
#define MODEGROUP1_CHAR16         15          // RW uint8_t - Profile Characteristic 16 value
#define MODEGROUP1_CHAR17         16          // RW uint8_t - Profile Characteristic 17 value
#define MODEGROUP1_CHAR18         17          // RW uint8_t - Profile Characteristic 18 value
#define MODEGROUP1_CHAR19         18          // RW uint8_t - Profile Characteristic 19 value
#define MODEGROUP1_CHAR20         19          // RW uint8_t - Profile Characteristic 20 value

// Simple Profile Service UUID
#define MODEGROUP1_SERV_UUID     0x3004

// Key Pressed UUID
#define MODEGROUP1_CHAR1_UUID    0x000D
#define MODEGROUP1_CHAR2_UUID    0x100D
#define MODEGROUP1_CHAR3_UUID    0x000E
#define MODEGROUP1_CHAR4_UUID    0x100E
#define MODEGROUP1_CHAR5_UUID    0x000F
#define MODEGROUP1_CHAR6_UUID    0x100F
#define MODEGROUP1_CHAR7_UUID    0x0010
#define MODEGROUP1_CHAR8_UUID    0x1010
#define MODEGROUP1_CHAR9_UUID    0x0011
#define MODEGROUP1_CHAR10_UUID   0x1011
#define MODEGROUP1_CHAR11_UUID   0x0012
#define MODEGROUP1_CHAR12_UUID   0x1012
#define MODEGROUP1_CHAR13_UUID   0x0013
#define MODEGROUP1_CHAR14_UUID   0x1013
#define MODEGROUP1_CHAR15_UUID   0x0014
#define MODEGROUP1_CHAR16_UUID   0x1014
#define MODEGROUP1_CHAR17_UUID   0x0015
#define MODEGROUP1_CHAR18_UUID   0x1015
#define MODEGROUP1_CHAR19_UUID   0x0016
#define MODEGROUP1_CHAR20_UUID   0x1016

// Simple Keys Profile Services bit fields
#define MODEGROUP1_SERVICE       0x00000001

// Length of characteristic in bytes ( Default MTU is 23 )
#define MODEGROUP1_CHAR1_LEN      72
#define MODEGROUP1_CHAR2_LEN      20
#define MODEGROUP1_CHAR3_LEN      20
#define MODEGROUP1_CHAR4_LEN      20
#define MODEGROUP1_CHAR5_LEN      1
#define MODEGROUP1_CHAR6_LEN      20
#define MODEGROUP1_CHAR7_LEN      1
#define MODEGROUP1_CHAR8_LEN      20
#define MODEGROUP1_CHAR9_LEN      1
#define MODEGROUP1_CHAR10_LEN     20
#define MODEGROUP1_CHAR11_LEN     20
#define MODEGROUP1_CHAR12_LEN     20
#define MODEGROUP1_CHAR13_LEN     1
#define MODEGROUP1_CHAR14_LEN     20
#define MODEGROUP1_CHAR15_LEN     1
#define MODEGROUP1_CHAR16_LEN     20
#define MODEGROUP1_CHAR17_LEN     1
#define MODEGROUP1_CHAR18_LEN     20
#define MODEGROUP1_CHAR19_LEN     2
#define MODEGROUP1_CHAR20_LEN     20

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
typedef void (*MODEGROUP1Change_t)(uint8_t paramID, uint8_t *pValue, uint16_t len);

typedef struct
{
    MODEGROUP1Change_t pfnMODEGROUP1Change; // Called when characteristic value changes
} MODEGROUP1CBs_t;

/*********************************************************************
 * API FUNCTIONS
 */

/*
 * MODEGROUP1_AddService- Initializes the Simple GATT Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 */

extern bStatus_t MODEGROUP1_AddService(uint32_t services);

/*
 * MODEGROUP1_RegisterAppCBs - Registers the application callback function.
 *                    Only call this function once.
 *
 *    appCallbacks - pointer to application callbacks.
 */
extern bStatus_t MODEGROUP1_RegisterAppCBs(MODEGROUP1CBs_t *appCallbacks);

/*
 * MODEGROUP1_SetParameter - Set a Simple GATT Profile parameter.
 *
 *    param - Profile parameter ID
 *    len - length of data to right
 *    value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 */
extern bStatus_t MODEGROUP1_SetParameter(uint8_t param, uint8_t len, void *value);

/*
 * MODEGROUP1_GetParameter - Get a Simple GATT Profile parameter.
 *
 *    param - Profile parameter ID
 *    value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 */
extern bStatus_t MODEGROUP1_GetParameter(uint8_t param, void *value);

/*
 * MODEGROUP1_Notify - Send notification.
 *
 *    connHandle - connect handle
 *    pNoti - pointer to structure to notify.
 */
extern bStatus_t MODEGROUP1_Notify_CHAR1(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR5(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR7(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR9(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR11(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR13(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR15(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR17(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR19(uint16_t connHandle, attHandleValueNoti_t *pNoti);
extern bStatus_t MODEGROUP1_Notify_CHAR20(uint16_t connHandle, attHandleValueNoti_t *pNoti);

/*********************************************************************
*********************************************************************/

#ifdef __cplusplus
}
#endif

#endif
