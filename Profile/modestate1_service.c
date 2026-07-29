/********************************** (C) COPYRIGHT *******************************
 * File Name          : gattprofile.C
 * Author             : WCH
 * Version            : V1.0
 * Date               : 2018/12/10
 * Description        : �Զ���������ֲ�ͬ���Եķ��񣬰����ɶ�����д��֪ͨ���ɶ���д����ȫ�ɶ�
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "CONFIG.h"
#include "modestate1_service.h"
#include "LED.h"
/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

// Position of MODESTATE1char1 value in attribute array
#define MODESTATE1_CHAR1_VALUE_POS    2
#define MODESTATE1_CHAR3_VALUE_POS    7
#define MODESTATE1_CHAR5_VALUE_POS    12
#define MODESTATE1_CHAR6_VALUE_POS    15

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */
// Simple GATT Profile Service UUID: 0xFFF0
const uint8_t MODESTATE1ServUUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0B,0x30,0x00,0x00 };

// Characteristic 1 UUID: 0xFFF1
const uint8_t MODESTATE1char1UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x17,0x00,0x00,0x00 };

// Characteristic 2 UUID: 0xFFF2
const uint8_t MODESTATE1char2UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x17,0x10,0x00,0x00 };

// Characteristic 3 UUID: 0xFFF3
const uint8_t MODESTATE1char3UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x18,0x00,0x00,0x00 };

// Characteristic 4 UUID: 0xFFF4
const uint8_t MODESTATE1char4UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x18,0x10,0x00,0x00 };

// Characteristic 5 UUID: Race Mode (0x0019) — 协议: 00000019-427D-EE7D-6974-7DC1FA381C06
const uint8_t MODESTATE1char5UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x19,0x00,0x00,0x00 };

// Characteristic 6 UUID: Flicker Frequency (0x001A) — 协议: 0000001A-427D-EE7D-6974-7DC1FA381C06
const uint8_t MODESTATE1char6UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x1A,0x00,0x00,0x00 };

// Characteristic 7 UUID: Race Mode JSON Description (0x1019)
const uint8_t MODESTATE1char7UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x19,0x10,0x00,0x00 };

// Characteristic 8 UUID: Flicker Frequency JSON Description (0x101A)
const uint8_t MODESTATE1char8UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x1A,0x10,0x00,0x00 };

/*********************************************************************
 * EXTERNAL VARIABLES
 */

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */

/*********************************************************************
 * LOCAL VARIABLES
 */

static MODESTATE1CBs_t *MODESTATE1_AppCBs = NULL;

/*********************************************************************
 * Profile Attributes - variables
 */

// Simple Profile Service attribute
static const gattAttrType_t MODESTATE1Service = {ATT_UUID_SIZE, MODESTATE1ServUUID};

// Simple Profile Characteristic 1 Properties
static uint8_t MODESTATE1Char1Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODESTATE1Char1Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 1 Value
static uint8_t MODESTATE1Char1[MODESTATE1_CHAR1_LEN] = {0};

// Simple Profile Characteristic 1 User Description
static uint8_t MODESTATE1Char1UserDesp[] = "Characteristic 1\0";

// Simple Profile Characteristic 2 Properties
static uint8_t MODESTATE1Char2Props = GATT_PROP_READ;

// Characteristic 2 Value
static uint8_t MODESTATE1Char2[MODESTATE1_CHAR2_LEN] = {0};

// Simple Profile Characteristic 2 User Description
static uint8_t MODESTATE1Char2UserDesp[] = "Characteristic 2\0";

// Simple Profile Characteristic 3 Properties
static uint8_t MODESTATE1Char3Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODESTATE1Char3Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 3 Value
static uint8_t MODESTATE1Char3[MODESTATE1_CHAR3_LEN] = {0};
static uint16_t MODESTATE1Char3DataLen = 16;

// Simple Profile Characteristic 3 User Description
static uint8_t MODESTATE1Char3UserDesp[] = "Characteristic 3\0";

// Simple Profile Characteristic 4 Properties
static uint8_t MODESTATE1Char4Props = GATT_PROP_READ;

// Characteristic 4 Value
static uint8_t MODESTATE1Char4[MODESTATE1_CHAR4_LEN] = {0};

// Simple Profile Characteristic 4 User Description
static uint8_t MODESTATE1Char4UserDesp[] = "Characteristic 4\0";

// Characteristic 5: Race Mode
static uint8_t MODESTATE1Char5Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;
static gattCharCfg_t MODESTATE1Char5Config[PERIPHERAL_MAX_CONNECTION];
static uint8_t MODESTATE1Char5[MODESTATE1_CHAR5_LEN] = {0};

// Characteristic 6: Flicker Frequency
static uint8_t MODESTATE1Char6Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;
static gattCharCfg_t MODESTATE1Char6Config[PERIPHERAL_MAX_CONNECTION];
static uint8_t MODESTATE1Char6[MODESTATE1_CHAR6_LEN] = {0};

/*********************************************************************
 * Profile Attributes - Table
 */

static gattAttribute_t MODESTATE1AttrTbl[] = {
    // Simple Profile Service
    {
        {ATT_BT_UUID_SIZE, primaryServiceUUID}, /* type */
        GATT_PERMIT_READ,                       /* permissions */
        0,                                      /* handle */
        (uint8_t *)&MODESTATE1Service           /* pValue */
    },

    // Characteristic 1 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODESTATE1Char1Props},

    // Characteristic Value 1
    {
        {ATT_UUID_SIZE, MODESTATE1char1UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODESTATE1Char1},

    // Characteristic 1 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODESTATE1Char1Config},

    // // Characteristic 1 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODESTATE1Char1UserDesp},

    // Characteristic 2 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODESTATE1Char2Props},

    // Characteristic Value 2
    {
        {ATT_UUID_SIZE, MODESTATE1char2UUID},
        GATT_PERMIT_READ,
        0,
        MODESTATE1Char2},

    // // Characteristic 2 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODESTATE1Char2UserDesp},

    // Characteristic 3 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODESTATE1Char3Props},

    // Characteristic Value 3
    {
        {ATT_UUID_SIZE, MODESTATE1char3UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODESTATE1Char3},

    // Characteristic 3 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODESTATE1Char3Config},

    // // Characteristic 3 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODESTATE1Char3UserDesp},

    // Characteristic 4 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODESTATE1Char4Props},

    // Characteristic Value 4
    {
        {ATT_UUID_SIZE, MODESTATE1char4UUID},
        GATT_PERMIT_READ,
        0,
        MODESTATE1Char4},


    // // Characteristic 4 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODESTATE1Char4UserDesp},

    // Characteristic 5 Declaration (Race Mode)
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODESTATE1Char5Props},

    // Characteristic Value 5
    {
        {ATT_UUID_SIZE, MODESTATE1char5UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODESTATE1Char5},

    // Characteristic 5 CCCD
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODESTATE1Char5Config},

    // Characteristic 6 Declaration (Flicker Frequency)
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODESTATE1Char6Props},

    // Characteristic Value 6
    {
        {ATT_UUID_SIZE, MODESTATE1char6UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODESTATE1Char6},

    // Characteristic 6 CCCD
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODESTATE1Char6Config},

    // Characteristic 7 Declaration (Race Mode JSON Description)
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODESTATE1Char6Props},  // reuse props

    // Characteristic Value 7 (Race Mode JSON)
    {
        {ATT_UUID_SIZE, MODESTATE1char7UUID},
        GATT_PERMIT_READ,
        0,
        NULL},  // dynamic JSON in ReadAttrCB

    // Characteristic 8 Declaration (Flicker Frequency JSON Description)
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODESTATE1Char6Props},

    // Characteristic Value 8 (Flicker Frequency JSON)
    {
        {ATT_UUID_SIZE, MODESTATE1char8UUID},
        GATT_PERMIT_READ,
        0,
        NULL},  // dynamic JSON in ReadAttrCB
};

/*********************************************************************
 * LOCAL FUNCTIONS
 */
static bStatus_t MODESTATE1_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                          uint8_t *pValue, uint16_t *pLen, uint16_t offset, uint16_t maxLen, uint8_t method);
static bStatus_t MODESTATE1_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method);

static void MODESTATE1_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType);

/*********************************************************************
 * PROFILE CALLBACKS
 */
// Simple Profile Service Callbacks
gattServiceCBs_t MODESTATE1CBs = {
    MODESTATE1_ReadAttrCB,  // Read callback function pointer
    MODESTATE1_WriteAttrCB, // Write callback function pointer
    NULL                       // Authorization callback function pointer
};

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      MODESTATE1_AddService
 *
 * @brief   Initializes the Simple Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 *
 * @return  Success or Failure
 */
bStatus_t MODESTATE1_AddService(uint32_t services)
{
    uint8_t status = SUCCESS;

    // Initialize Client Characteristic Configuration attributes

    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODESTATE1Char1Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODESTATE1Char3Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODESTATE1Char5Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODESTATE1Char6Config);

    // Register with Link DB to receive link status change callback
    linkDB_Register(MODESTATE1_HandleConnStatusCB);

    if(services & MODESTATE1_SERVICE)
    {
        // Register GATT attribute list and CBs with GATT Server App
        status = GATTServApp_RegisterService(MODESTATE1AttrTbl,
                                             GATT_NUM_ATTRS(MODESTATE1AttrTbl),
                                             GATT_MAX_ENCRYPT_KEY_SIZE,
                                             &MODESTATE1CBs);
    }

    return (status);
}

/*********************************************************************
 * @fn      MODESTATE1_RegisterAppCBs
 *
 * @brief   Registers the application callback function. Only call
 *          this function once.
 *
 * @param   callbacks - pointer to application callbacks.
 *
 * @return  SUCCESS or bleAlreadyInRequestedMode
 */
bStatus_t MODESTATE1_RegisterAppCBs(MODESTATE1CBs_t *appCallbacks)
{
    if(appCallbacks)
    {
        MODESTATE1_AppCBs = appCallbacks;

        return (SUCCESS);
    }
    else
    {
        return (bleAlreadyInRequestedMode);
    }
}

/*********************************************************************
 * @fn      MODESTATE1_SetParameter
 *
 * @brief   Set a Simple Profile parameter.
 *
 * @param   param - Profile parameter ID
 * @param   len - length of data to right
 * @param   value - pointer to data to write.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 *
 * @return  bStatus_t
 */
bStatus_t MODESTATE1_SetParameter(uint8_t param, uint8_t len, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case MODESTATE1_CHAR1:
            if(len > 0 && len <= MODESTATE1_CHAR1_LEN)
            {
                tmos_memset(MODESTATE1Char1, 0, MODESTATE1_CHAR1_LEN);
                tmos_memcpy(MODESTATE1Char1, value, len);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODESTATE1_CHAR2:
            if(len == MODESTATE1_CHAR2_LEN)
            {
                tmos_memcpy(MODESTATE1Char2, value, MODESTATE1_CHAR2_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODESTATE1_CHAR3:
            if(len <= MODESTATE1_CHAR3_LEN)
            {
                tmos_memset(MODESTATE1Char3, 0, MODESTATE1_CHAR3_LEN);
                tmos_memcpy(MODESTATE1Char3, value, len);
                MODESTATE1Char3DataLen = len;
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODESTATE1_CHAR4:
            if(len == MODESTATE1_CHAR4_LEN)
            {
                tmos_memcpy(MODESTATE1Char4, value, MODESTATE1_CHAR4_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODESTATE1_CHAR5:
            if(len == MODESTATE1_CHAR5_LEN)
            {
                tmos_memcpy(MODESTATE1Char5, value, MODESTATE1_CHAR5_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODESTATE1_CHAR6:
            if(len == MODESTATE1_CHAR6_LEN)
            {
                tmos_memcpy(MODESTATE1Char6, value, MODESTATE1_CHAR6_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        default:
            ret = INVALIDPARAMETER;
            break;
    }

    return (ret);
}

/*********************************************************************
 * @fn      MODESTATE1_GetParameter
 *
 * @brief   Get a Simple Profile parameter.
 *
 * @param   param - Profile parameter ID
 * @param   value - pointer to data to put.  This is dependent on
 *          the parameter ID and WILL be cast to the appropriate
 *          data type (example: data type of uint16_t will be cast to
 *          uint16_t pointer).
 *
 * @return  bStatus_t
 */
bStatus_t MODESTATE1_GetParameter(uint8_t param, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case MODESTATE1_CHAR1:
            tmos_memcpy(value, MODESTATE1Char1, MODESTATE1_CHAR1_LEN);
            break;

        case MODESTATE1_CHAR2:
            tmos_memcpy(value, MODESTATE1Char2, MODESTATE1_CHAR2_LEN);
            break;

        case MODESTATE1_CHAR3:
            tmos_memcpy(value, MODESTATE1Char3, MODESTATE1Char3DataLen);
            break;

        case MODESTATE1_CHAR4:
            tmos_memcpy(value, MODESTATE1Char4, MODESTATE1_CHAR4_LEN);
            break;

        case MODESTATE1_CHAR5:
            tmos_memcpy(value, MODESTATE1Char5, MODESTATE1_CHAR5_LEN);
            break;

        case MODESTATE1_CHAR6:
            tmos_memcpy(value, MODESTATE1Char6, MODESTATE1_CHAR6_LEN);
            break;

        default:
            ret = INVALIDPARAMETER;
            break;
    }

    return (ret);
}

/*********************************************************************
 * @fn          MODESTATE1_Notify
 *
 * @brief       Send a notification containing a heart rate
 *              measurement.
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification structure
 *
 * @return      Success or Failure
 */

/*********************************************************************
 * @fn          MODESTATE1_Notify
 *
 * @brief       Send a notification containing a heart rate
 *              measurement.
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification structure
 *
 * @return      Success or Failure
 */
bStatus_t MODESTATE1_Notify_CHAR1(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODESTATE1Char1Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODESTATE1AttrTbl[MODESTATE1_CHAR1_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODESTATE1_Notify_CHAR3(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODESTATE1Char3Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODESTATE1AttrTbl[MODESTATE1_CHAR3_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

uint16_t MODESTATE1_GetChar1NotifyCfg(uint16_t connHandle)
{
    return GATTServApp_ReadCharCfg(connHandle, MODESTATE1Char1Config);
}

uint16_t MODESTATE1_GetChar3NotifyCfg(uint16_t connHandle)
{
    return GATTServApp_ReadCharCfg(connHandle, MODESTATE1Char3Config);
}

bStatus_t MODESTATE1_Notify_CHAR5(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODESTATE1Char5Config);
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        pNoti->handle = MODESTATE1AttrTbl[MODESTATE1_CHAR5_VALUE_POS].handle;
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODESTATE1_Notify_CHAR6(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODESTATE1Char6Config);
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        pNoti->handle = MODESTATE1AttrTbl[MODESTATE1_CHAR6_VALUE_POS].handle;
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

uint16_t MODESTATE1_GetChar5NotifyCfg(uint16_t connHandle)
{
    return GATTServApp_ReadCharCfg(connHandle, MODESTATE1Char5Config);
}

uint16_t MODESTATE1_GetChar6NotifyCfg(uint16_t connHandle)
{
    return GATTServApp_ReadCharCfg(connHandle, MODESTATE1Char6Config);
}

/*********************************************************************
 * @fn          MODESTATE1_ReadAttrCB
 *
 * @brief       Read an attribute.
 *
 * @param       connHandle - connection message was received on
 * @param       pAttr - pointer to attribute
 * @param       pValue - pointer to data to be read
 * @param       pLen - length of data to be read
 * @param       offset - offset of the first octet to be read
 * @param       maxLen - maximum length of data to be read
 *
 * @return      Success or Failure
 */
static bStatus_t MODESTATE1_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                          uint8_t *pValue, uint16_t *pLen, uint16_t offset, uint16_t maxLen, uint8_t method)
{
    bStatus_t status = SUCCESS;
    uint16_t uuid = 0;
    if(pAttr->type.len == ATT_BT_UUID_SIZE)
        uuid = BUILD_UINT16(pAttr->type.uuid[0], pAttr->type.uuid[1]);
    else
        uuid = BUILD_UINT16(pAttr->type.uuid[12], pAttr->type.uuid[13]);

    /* 新约定：车机 Read 0x0018 时，不通过 Read Response 返回数据，
     * 而是通过 Notify 主动上报全量同步参数（flag=0x01）。
     * Read 仍需返回一个合法响应，这里返回 0 字节。
     */
    if(uuid == MODESTATE1_CHAR3_UUID)
    {
        if(offset == 0)
        {
            uint8_t notiBuf[32];
            attHandleValueNoti_t noti;
            bStatus_t st;

            /* Prefer cached 32B frame if available; overwrite flag to 0x01. */
            if(MODESTATE1Char3DataLen >= 32u &&
               MODESTATE1Char3[0] == 0xA9u && MODESTATE1Char3[1] == 0xCEu && MODESTATE1Char3[2] == 0x31u)
            {
                tmos_memcpy(notiBuf, MODESTATE1Char3, 32u);
                notiBuf[5] = 0x01u;
            }
            else if(MODESTATE1Char3DataLen >= 30u &&
                    MODESTATE1Char3[0] == 0xA9u && MODESTATE1Char3[1] == 0xCEu && MODESTATE1Char3[2] == 0x31u)
            {
                /* 30B 旧帧 → 扩展为 32B */
                tmos_memcpy(notiBuf, MODESTATE1Char3, 30u);
                notiBuf[5] = 0x01u;
                /* Recalculate CRC over payload18 and extend to 32B */
                {
                    uint16_t crc = 0xFFFFu;
                    uint8_t i, j;
                    for(i = 0; i < 18u; i++)
                    {
                        crc ^= notiBuf[11 + i];
                        for(j = 0; j < 8u; j++)
                        {
                            if(crc & 1u) crc = (uint16_t)((crc >> 1) ^ 0xA001u);
                            else crc >>= 1;
                        }
                    }
                    notiBuf[29] = (uint8_t)(crc >> 8);
                    notiBuf[30] = (uint8_t)(crc & 0xFFu);
                    notiBuf[31] = 0x4Eu;
                }
                /* Fix payload_len to 20 (18+2) */
                notiBuf[9] = 0x00u;
                notiBuf[10] = 0x14u;
            }
            else
            {
                /* Fallback: if cache not ready, notify 32B zero frame (best effort). */
                tmos_memset(notiBuf, 0, 32u);
                notiBuf[0] = 0xA9u; notiBuf[1] = 0xCEu; notiBuf[2] = 0x31u;
                notiBuf[3] = 0x10u; notiBuf[4] = 0x02u;
                notiBuf[5] = 0x01u;
                notiBuf[7] = 0x00u; notiBuf[8] = 0x01u;
                notiBuf[9] = 0x00u; notiBuf[10] = 0x14u;
                /* CRC16-Modbus over 18 zero bytes = 0xE471 */
                notiBuf[29] = 0xE4u; notiBuf[30] = 0x71u;
                notiBuf[31] = 0x4Eu;
            }

            noti.len = 32u;
            noti.pValue = GATT_bm_alloc(connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
            if(noti.pValue)
            {
                tmos_memcpy(noti.pValue, notiBuf, noti.len);
                st = MODESTATE1_Notify_CHAR3(connHandle, &noti);
                if(st != SUCCESS)
                {
                    PRINT("MODESTATE1 Read->Notify CHAR3 failed: st=0x%02X\n", (unsigned)st);
                    GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
                }
                else
                {
                    /* Read 0x0018 已成功发送全量 State2(flag=0x01)。
                     * payload 从 notiBuf[11] 开始：
                     * [0]=sleep_switch, [2]=run_mode, [16]=race_mode。
                     */
                    if ((notiBuf[11] != 0u) &&    /* sleep_switch */
                        (notiBuf[13] == 0x01u) && /* run_mode: MODE_BREATH */
                        (notiBuf[27] == 0u))      /* race_mode: OFF */
                    {
                        Effect_Breath_ResetPhase();
                    }

                    PRINT("MODESTATE1 Read->Notify CHAR3 ok (flag=0x01)\n");
                }
            }
        }
        *pLen = 0;
        return SUCCESS;
    }

    /* For other characteristics, keep the original "no long read" behavior. */
    if(offset > 0)
        return (ATT_ERR_ATTR_NOT_LONG);

    if(pAttr->type.len == ATT_BT_UUID_SIZE)
    {
        // 16-bit UUID
        switch(uuid)
        {
            // No need for "GATT_SERVICE_UUID" or "GATT_CLIENT_CHAR_CFG_UUID" cases;
            // gattserverapp handles those reads

            // characteristics 1 and 2 have read permissions
            // characteritisc 3 does not have read permissions; therefore it is not
            //   included here
            // characteristic 4 does not have read permissions, but because it
            //   can be sent as a notification, it is included here
            case MODESTATE1_CHAR1_UUID:
                if(maxLen > MODESTATE1_CHAR1_LEN)
                {
                    *pLen = MODESTATE1_CHAR1_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODESTATE1_CHAR2_UUID:
                {
                    char jsonBuf[128];
                    uint8_t curVal = MODESTATE1Char1[0] & 0x01;
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Virtual button\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"1\",\"values\":\"%u\"}", curVal);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODESTATE1_CHAR2_LEN)
                        {
                            *pLen = MODESTATE1_CHAR2_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODESTATE1_CHAR3_UUID:
                /* Read 0x0018 is handled earlier by unified Read->Notify path (flag=0x01).
                 * Keep this branch as safety fallback.
                 */
                *pLen = 0;
                break;

            case MODESTATE1_CHAR4_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Setting Sync\",\"format\":\"array\",\"values\":\"0x00aabb..\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODESTATE1_CHAR4_LEN)
                        {
                            *pLen = MODESTATE1_CHAR4_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            default:
                // Should never get here! (characteristics 3 and 4 do not have read permissions)
                *pLen = 0;
                status = ATT_ERR_ATTR_NOT_FOUND;
                break;
        }
    }
    else
    {
        //128-bit UUID
        switch(uuid)
        {
            // No need for "GATT_SERVICE_UUID" or "GATT_CLIENT_CHAR_CFG_UUID" cases;
            // gattserverapp handles those reads

            // characteristics 1 and 2 have read permissions
            // characteritisc 3 does not have read permissions; therefore it is not
            //   included here
            // characteristic 4 does not have read permissions, but because it
            //   can be sent as a notification, it is included here
            case MODESTATE1_CHAR1_UUID:
                if(maxLen > MODESTATE1_CHAR1_LEN)
                {
                    *pLen = MODESTATE1_CHAR1_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODESTATE1_CHAR2_UUID:
                {
                    char jsonBuf[128];
                    uint8_t curVal = MODESTATE1Char1[0] & 0x01;
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Virtual button\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"1\",\"values\":\"%u\"}", curVal);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODESTATE1_CHAR2_LEN)
                        {
                            *pLen = MODESTATE1_CHAR2_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODESTATE1_CHAR3_UUID:
                /* Read 0x0018 is handled earlier by unified Read->Notify path (flag=0x01).
                 * Keep this branch as safety fallback.
                 */
                *pLen = 0;
                break;

            case MODESTATE1_CHAR4_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Setting Sync\",\"format\":\"array\",\"values\":\"0x00aabb..\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODESTATE1_CHAR4_LEN)
                        {
                            *pLen = MODESTATE1_CHAR4_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODESTATE1_CHAR5_UUID:
                {
                    if(maxLen > MODESTATE1_CHAR5_LEN)
                        *pLen = MODESTATE1_CHAR5_LEN;
                    else
                        *pLen = maxLen;
                    tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    break;
                }

            case MODESTATE1_CHAR6_UUID:
                {
                    if(maxLen > MODESTATE1_CHAR6_LEN)
                        *pLen = MODESTATE1_CHAR6_LEN;
                    else
                        *pLen = maxLen;
                    tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    break;
                }

            case MODESTATE1_CHAR7_UUID:  // Race Mode JSON Description
                {
                    char jsonBuf[128];
                    uint8_t curVal = MODESTATE1Char5[0] & 0x01;
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Race Mode\",\"format\":\"uint8\",\"values\":\"%u\"}", (unsigned)curVal);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    break;
                }

            case MODESTATE1_CHAR8_UUID:  // Flicker Frequency JSON Description
                {
                    char jsonBuf[128];
                    uint8_t curVal = MODESTATE1Char6[0] & 0x03;
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Flicker Frequency\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"%u\"}", (unsigned)curVal);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    break;
                }

            default:
                // Should never get here! (characteristics 3 and 4 do not have read permissions)
                *pLen = 0;
                status = ATT_ERR_ATTR_NOT_FOUND;
                break;
        }
    }

    return (status);
}

/*********************************************************************
 * @fn      MODESTATE1_WriteAttrCB
 *
 * @brief   Validate attribute data prior to a write operation
 *
 * @param   connHandle - connection message was received on
 * @param   pAttr - pointer to attribute
 * @param   pValue - pointer to data to be written
 * @param   len - length of data
 * @param   offset - offset of the first octet to be written
 *
 * @return  Success or Failure
 */
static bStatus_t MODESTATE1_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method)
{
    bStatus_t status = SUCCESS;
    uint8_t   notifyApp = 0xFF;
    uint16_t dbg_uuid;

    if(pAttr->type.len == ATT_BT_UUID_SIZE)
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[0], pAttr->type.uuid[1]);
    else
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[12], pAttr->type.uuid[13]);
    PRINT("MODESTATE1 WriteAttrCB: uuid=0x%04X len=%u off=%u method=%u\n",
          (unsigned)dbg_uuid, (unsigned)len, (unsigned)offset, (unsigned)method);
    // If attribute permissions require authorization to write, return error
    if(gattPermitAuthorWrite(pAttr->permissions))
    {
        // Insufficient authorization
        return (ATT_ERR_INSUFFICIENT_AUTHOR);
    }

    if(pAttr->type.len == ATT_BT_UUID_SIZE)
    {
        // 16-bit UUID
        uint16_t uuid = BUILD_UINT16(pAttr->type.uuid[0], pAttr->type.uuid[1]);
        switch(uuid)
        {
            case MODESTATE1_CHAR1_UUID:
                //Validate the value - 虚拟按键 (0~1)
                // 0=关闭/休眠灯灭通讯不断，1=打开恢复亮灯
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODESTATE1_CHAR1_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                    else if(pValue[0] > 1)
                    {
                        status = ATT_ERR_INVALID_VALUE;
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }

                //Write the value
                if(status == SUCCESS)
                {
                    tmos_memcpy(pAttr->pValue, pValue, MODESTATE1_CHAR1_LEN);
                    notifyApp = MODESTATE1_CHAR1;
                }
                break;

            case MODESTATE1_CHAR3_UUID:
                //Validate the value - 左右灯同步设置项 (字节数组)
                // 厂商自定义，包含所有需要同步的设置项（颜色、亮度、模式等）
                // 从设备A读取后写入设备B
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODESTATE1_CHAR3_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }

                //Write the value
                if(status == SUCCESS)
                {
                    tmos_memset(pAttr->pValue, 0, MODESTATE1_CHAR3_LEN);
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    MODESTATE1Char3DataLen = len;
                    notifyApp = MODESTATE1_CHAR3;
                }
                break;

            case GATT_CLIENT_CHAR_CFG_UUID:
                status = GATTServApp_ProcessCCCWriteReq(connHandle, pAttr, pValue, len,
                                                        offset, GATT_CLIENT_CFG_NOTIFY);
                PRINT("MODESTATE1 CCCD write: owner=%s val=%02X %02X status=0x%02X (16bit)\n",
                      (pAttr->pValue == (uint8_t *)MODESTATE1Char3Config) ? "CHAR3(0018)" :
                      (pAttr->pValue == (uint8_t *)MODESTATE1Char5Config) ? "CHAR5(0199)" :
                      (pAttr->pValue == (uint8_t *)MODESTATE1Char6Config) ? "CHAR6(01AA)" : "CHAR1(0017)",
                      (unsigned)((len > 0u) ? pValue[0] : 0u),
                      (unsigned)((len > 1u) ? pValue[1] : 0u),
                      (unsigned)status);
                break;

            default:
                // Should never get here! (characteristics 2 and 4 do not have write permissions)
                status = ATT_ERR_ATTR_NOT_FOUND;
                break;
        }
    }
    else
    {
        //128-bit UUID
        uint16_t uuid = BUILD_UINT16(pAttr->type.uuid[12], pAttr->type.uuid[13]);
        switch(uuid)
        {
            case MODESTATE1_CHAR1_UUID:
                //Validate the value - 虚拟按键 (0~1)
                // 0=关闭/休眠灯灭通讯不断，1=打开恢复亮灯
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODESTATE1_CHAR1_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                    else if(pValue[0] > 1)
                    {
                        status = ATT_ERR_INVALID_VALUE;
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }

                //Write the value
                if(status == SUCCESS)
                {
                    tmos_memcpy(pAttr->pValue, pValue, MODESTATE1_CHAR1_LEN);
                    notifyApp = MODESTATE1_CHAR1;
                }
                break;

            case MODESTATE1_CHAR3_UUID:
                //Validate the value - 左右灯同步设置项 (字节数组)
                // 厂商自定义，包含所有需要同步的设置项（颜色、亮度、模式等）
                // 从设备A读取后写入设备B
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODESTATE1_CHAR3_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }

                //Write the value
                if(status == SUCCESS)
                {
                    tmos_memset(pAttr->pValue, 0, MODESTATE1_CHAR3_LEN);
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    MODESTATE1Char3DataLen = len;
                    notifyApp = MODESTATE1_CHAR3;
                }
                break;

            case MODESTATE1_CHAR5_UUID:
                if(offset == 0)
                {
                    if(len > MODESTATE1_CHAR5_LEN)
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    else if(pValue[0] > 1)
                        status = ATT_ERR_INVALID_VALUE;
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }
                if(status == SUCCESS)
                {
                    tmos_memcpy(pAttr->pValue, pValue, MODESTATE1_CHAR5_LEN);
                    notifyApp = MODESTATE1_CHAR5;
                }
                break;

            case MODESTATE1_CHAR6_UUID:
                if(offset == 0)
                {
                    if(len > MODESTATE1_CHAR6_LEN)
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    else if(pValue[0] > 3)
                        status = ATT_ERR_INVALID_VALUE;
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }
                if(status == SUCCESS)
                {
                    tmos_memcpy(pAttr->pValue, pValue, MODESTATE1_CHAR6_LEN);
                    notifyApp = MODESTATE1_CHAR6;
                }
                break;

            case GATT_CLIENT_CHAR_CFG_UUID:
                status = GATTServApp_ProcessCCCWriteReq(connHandle, pAttr, pValue, len,
                                                        offset, GATT_CLIENT_CFG_NOTIFY);
                PRINT("MODESTATE1 CCCD write: owner=%s val=%02X %02X status=0x%02X (128bit)\n",
                      (pAttr->pValue == (uint8_t *)MODESTATE1Char3Config) ? "CHAR3(0018)" :
                      (pAttr->pValue == (uint8_t *)MODESTATE1Char5Config) ? "CHAR5(0199)" :
                      (pAttr->pValue == (uint8_t *)MODESTATE1Char6Config) ? "CHAR6(01AA)" : "CHAR1(0017)",
                      (unsigned)((len > 0u) ? pValue[0] : 0u),
                      (unsigned)((len > 1u) ? pValue[1] : 0u),
                      (unsigned)status);
                break;

            default:
                // Should never get here! (characteristics 2 and 4 do not have write permissions)
                status = ATT_ERR_ATTR_NOT_FOUND;
                break;
        }
    }

    // If a charactersitic value changed then callback function to notify application of change
    if((notifyApp != 0xFF) && MODESTATE1_AppCBs && MODESTATE1_AppCBs->pfnMODESTATE1Change)
    {
        MODESTATE1_AppCBs->pfnMODESTATE1Change(notifyApp, pValue, len);
    }

    return (status);
}

/*********************************************************************
 * @fn          MODESTATE1_HandleConnStatusCB
 *
 * @brief       Simple Profile link status change handler function.
 *
 * @param       connHandle - connection handle
 * @param       changeType - type of change
 *
 * @return      none
 */
static void MODESTATE1_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType)
{
    // Make sure this is not loopback connection
    if(connHandle != LOOPBACK_CONNHANDLE)
    {
        // Reset Client Char Config if connection has dropped
        if((changeType == LINKDB_STATUS_UPDATE_REMOVED) ||
           ((changeType == LINKDB_STATUS_UPDATE_STATEFLAGS) &&
            (!linkDB_Up(connHandle))))
        {

            GATTServApp_InitCharCfg(connHandle, MODESTATE1Char1Config);
            GATTServApp_InitCharCfg(connHandle, MODESTATE1Char3Config);
            GATTServApp_InitCharCfg(connHandle, MODESTATE1Char5Config);
            GATTServApp_InitCharCfg(connHandle, MODESTATE1Char6Config);
        }
    }
}

/*********************************************************************
*********************************************************************/