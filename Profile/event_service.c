/********************************** (C) COPYRIGHT *******************************
 * File Name          : gattprofile.C
 * Author             : WCH
 * Version            : V1.0
 * Date               : 2018/12/10

 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/*********************************************************************
 * INCLUDES
 */
#include "CONFIG.h"
#include "event_service.h"

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

// Position of EVENTchar3 value in attribute array (after inserting CCCD for CHAR1 at index 3)
#define EVENT_CHAR3_VALUE_POS    7

#if (BYD_SN_STORE_ENABLE)
// Position of EVENTchar5 value in attribute array
// [0]Service [1]C1Decl [2]C1Val [3]C1CCCD [4]C2Decl [5]C2Val
// [6]C3Decl [7]C3Val [8]C3CCCD [9]C4Decl [10]C4Val
// [11]C5Decl [12]C5Val [13]C5CCCD
#define EVENT_CHAR5_VALUE_POS    12
#endif

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */
// Simple GATT Profile Service UUID: 0xFFF0
const uint8_t EVENTServUUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0E,0x30,0x00,0x00 };

// Characteristic 1 UUID: 0xFFF1
const uint8_t EVENTchar1UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x21,0x00,0x00,0x00 };

// Characteristic 2 UUID: 0xFFF2
const uint8_t EVENTchar2UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x21,0x10,0x00,0x00 };

// Characteristic 3 UUID: 0xFFF3
const uint8_t EVENTchar3UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x22,0x00,0x00,0x00 };

// Characteristic 4 UUID: 0xFFF4
const uint8_t EVENTchar4UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x22,0x10,0x00,0x00 };

#if (BYD_SN_STORE_ENABLE)
// Characteristic 5 UUID: 0x3022 (工厂用途)
const uint8_t EVENTchar5UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x22,0x30,0x00,0x00 };
#endif

/*********************************************************************
 * EXTERNAL VARIABLES
 */

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */

/*********************************************************************
 * LOCAL VARIABLES
 */

static EVENTCBs_t *EVENT_AppCBs = NULL;

/*********************************************************************
 * Profile Attributes - variables
 */

// Simple Profile Service attribute
static const gattAttrType_t EVENTService = {ATT_UUID_SIZE, EVENTServUUID};

// Simple Profile Characteristic 1 Properties
static uint8_t EVENTChar1Props = GATT_PROP_WRITE | GATT_PROP_WRITE_NO_RSP | GATT_PROP_NOTIFY;

// Characteristic 1 Value
static uint8_t EVENTChar1[EVENT_CHAR1_LEN] = {0};

static gattCharCfg_t EVENTChar1Config[PERIPHERAL_MAX_CONNECTION];

// Simple Profile Characteristic 1 User Description
static uint8_t EVENTChar1UserDesp[] = "Characteristic 1\0";

// Simple Profile Characteristic 2 Properties
static uint8_t EVENTChar2Props = GATT_PROP_READ;

// Characteristic 2 Value
static uint8_t EVENTChar2[EVENT_CHAR2_LEN] = {0};

// Simple Profile Characteristic 2 User Description
static uint8_t EVENTChar2UserDesp[] = "Characteristic 2\0";

// Simple Profile Characteristic 3 Properties
static uint8_t EVENTChar3Props = GATT_PROP_NOTIFY;

// Characteristic 3 Value
static uint8_t EVENTChar3[EVENT_CHAR3_LEN] = {0};

static gattCharCfg_t EVENTChar3Config[PERIPHERAL_MAX_CONNECTION];

// Simple Profile Characteristic 3 User Description
static uint8_t EVENTChar3UserDesp[] = "Characteristic 3\0";

// Simple Profile Characteristic 4 Properties
static uint8_t EVENTChar4Props = GATT_PROP_READ;

// Characteristic 4 Value
static uint8_t EVENTChar4[EVENT_CHAR4_LEN] = {0};

// Simple Profile Characteristic 4 User Description
static uint8_t EVENTChar4UserDesp[] = "Characteristic 4\0";

#if (BYD_SN_STORE_ENABLE)
// Simple Profile Characteristic 5 Properties (Write + Notify, 工厂SN写入)
static uint8_t EVENTChar5Props = GATT_PROP_WRITE | GATT_PROP_WRITE_NO_RSP | GATT_PROP_NOTIFY;

// Characteristic 5 Value
static uint8_t EVENTChar5[EVENT_CHAR5_LEN] = {0};

static gattCharCfg_t EVENTChar5Config[PERIPHERAL_MAX_CONNECTION];
#endif

/*********************************************************************
 * Profile Attributes - Table
 */

static gattAttribute_t EVENTAttrTbl[] = {
    // Simple Profile Service
    {
        {ATT_BT_UUID_SIZE, primaryServiceUUID}, /* type */
        GATT_PERMIT_READ,                       /* permissions */
        0,                                      /* handle */
        (uint8_t *)&EVENTService                /* pValue */
    },

    // Characteristic 1 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &EVENTChar1Props},

    // Characteristic Value 1
    {
        {ATT_UUID_SIZE, EVENTchar1UUID},
        GATT_PERMIT_WRITE,
        0,
        EVENTChar1},

    // Characteristic 1 Client Characteristic Configuration Descriptor
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)EVENTChar1Config},

    // // Characteristic 1 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     EVENTChar1UserDesp},

    // Characteristic 2 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &EVENTChar2Props},

    // Characteristic Value 2
    {
        {ATT_UUID_SIZE, EVENTchar2UUID},
        GATT_PERMIT_READ,
        0,
        EVENTChar2},

    // // Characteristic 2 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     EVENTChar2UserDesp},

    // Characteristic 3 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &EVENTChar3Props},

    // Characteristic Value 3
    {
        {ATT_UUID_SIZE, EVENTchar3UUID},
        0,
        0,
        EVENTChar3},

    // Characteristic 3 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)EVENTChar3Config},

    // // Characteristic 3 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     EVENTChar3UserDesp},

    // Characteristic 4 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &EVENTChar4Props},

    // Characteristic Value 4
    {
        {ATT_UUID_SIZE, EVENTchar4UUID},
        GATT_PERMIT_READ,
        0,
        EVENTChar4},

    // // Characteristic 4 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     EVENTChar4UserDesp},

#if (BYD_SN_STORE_ENABLE)
    // Characteristic 5 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &EVENTChar5Props},

    // Characteristic Value 5
    {
        {ATT_UUID_SIZE, EVENTchar5UUID},
        GATT_PERMIT_WRITE,
        0,
        EVENTChar5},

    // Characteristic 5 Client Characteristic Configuration Descriptor
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)EVENTChar5Config},
#endif
};

/*********************************************************************
 * LOCAL FUNCTIONS
 */
static bStatus_t EVENT_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                          uint8_t *pValue, uint16_t *pLen, uint16_t offset, uint16_t maxLen, uint8_t method);
static bStatus_t EVENT_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method);

static void EVENT_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType);

/*********************************************************************
 * PROFILE CALLBACKS
 */
// Simple Profile Service Callbacks
gattServiceCBs_t EVENTCBs = {
    EVENT_ReadAttrCB,  // Read callback function pointer
    EVENT_WriteAttrCB, // Write callback function pointer
    NULL                       // Authorization callback function pointer
};

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      EVENT_AddService
 *
 * @brief   Initializes the Simple Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 *
 * @return  Success or Failure
 */
bStatus_t EVENT_AddService(uint32_t services)
{
    uint8_t status = SUCCESS;

    // Initialize Client Characteristic Configuration attributes

    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, EVENTChar1Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, EVENTChar3Config);
#if (BYD_SN_STORE_ENABLE)
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, EVENTChar5Config);
#endif


    // Register with Link DB to receive link status change callback
    linkDB_Register(EVENT_HandleConnStatusCB);

    if(services & EVENT_SERVICE)
    {
        // Register GATT attribute list and CBs with GATT Server App
        status = GATTServApp_RegisterService(EVENTAttrTbl,
                                             GATT_NUM_ATTRS(EVENTAttrTbl),
                                             GATT_MAX_ENCRYPT_KEY_SIZE,
                                             &EVENTCBs);
    }

    return (status);
}

/*********************************************************************
 * @fn      EVENT_RegisterAppCBs
 *
 * @brief   Registers the application callback function. Only call
 *          this function once.
 *
 * @param   callbacks - pointer to application callbacks.
 *
 * @return  SUCCESS or bleAlreadyInRequestedMode
 */
bStatus_t EVENT_RegisterAppCBs(EVENTCBs_t *appCallbacks)
{
    if(appCallbacks)
    {
        EVENT_AppCBs = appCallbacks;

        return (SUCCESS);
    }
    else
    {
        return (bleAlreadyInRequestedMode);
    }
}

/*********************************************************************
 * @fn      EVENT_SetParameter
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
bStatus_t EVENT_SetParameter(uint8_t param, uint8_t len, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case EVENT_CHAR1:
            if(len == EVENT_CHAR1_LEN)
            {
                tmos_memcpy(EVENTChar1, value, EVENT_CHAR1_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case EVENT_CHAR2:
            if(len == EVENT_CHAR2_LEN)
            {
                tmos_memcpy(EVENTChar2, value, EVENT_CHAR2_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case EVENT_CHAR3:
            if(len == EVENT_CHAR3_LEN)
            {
                tmos_memcpy(EVENTChar3, value, EVENT_CHAR3_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case EVENT_CHAR4:
            if(len == EVENT_CHAR4_LEN)
            {
                tmos_memcpy(EVENTChar4, value, EVENT_CHAR4_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

#if (BYD_SN_STORE_ENABLE)
        case EVENT_CHAR5:
            if(len == EVENT_CHAR5_LEN)
            {
                tmos_memcpy(EVENTChar5, value, EVENT_CHAR5_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;
#endif

        default:
            ret = INVALIDPARAMETER;
            break;
    }

    return (ret);
}

/*********************************************************************
 * @fn      EVENT_GetParameter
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
bStatus_t EVENT_GetParameter(uint8_t param, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case EVENT_CHAR1:
            tmos_memcpy(value, EVENTChar1, EVENT_CHAR1_LEN);
            break;

        case EVENT_CHAR2:
            tmos_memcpy(value, EVENTChar2, EVENT_CHAR2_LEN);
            break;

        case EVENT_CHAR3:
            tmos_memcpy(value, EVENTChar3, EVENT_CHAR3_LEN);
            break;

        case EVENT_CHAR4:
            tmos_memcpy(value, EVENTChar4, EVENT_CHAR4_LEN);
            break;

#if (BYD_SN_STORE_ENABLE)
        case EVENT_CHAR5:
            tmos_memcpy(value, EVENTChar5, EVENT_CHAR5_LEN);
            break;
#endif

        default:
            ret = INVALIDPARAMETER;
            break;
    }

    return (ret);
}

/*********************************************************************
 * @fn          EVENT_Notify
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
 * @fn          EVENT_Notify
 *
 * @brief       Send a notification containing a heart rate
 *              measurement.
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification structure
 *
 * @return      Success or Failure
 */
bStatus_t EVENT_Notify_CHAR3(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, EVENTChar3Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = EVENTAttrTbl[EVENT_CHAR3_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

uint16_t EVENT_GetChar3NotifyCfg(uint16_t connHandle)
{
    return GATTServApp_ReadCharCfg(connHandle, EVENTChar3Config);
}

#if (BYD_SN_STORE_ENABLE)
/*********************************************************************
 * @fn          EVENT_Notify_CHAR5
 *
 * @brief       Send notification for Characteristic 5 (0x3022).
 *              工厂 SN 写入结果回传通道。
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification data
 *
 * @return      Success or Failure
 */
bStatus_t EVENT_Notify_CHAR5(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, EVENTChar5Config);

    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        pNoti->handle = EVENTAttrTbl[EVENT_CHAR5_VALUE_POS].handle;
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}
#endif

/*********************************************************************
 * @fn          EVENT_Notify_CHAR1
 *
 * @brief       Send notification for Characteristic 1 (0x0021).
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification data
 *
 * @return      Success or Failure
 */
bStatus_t EVENT_Notify_CHAR1(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, EVENTChar1Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle to CHAR1 value attribute (index 2 in EVENTAttrTbl)
        pNoti->handle = EVENTAttrTbl[2].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

/*********************************************************************
 * @fn          EVENT_ReadAttrCB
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
static bStatus_t EVENT_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                          uint8_t *pValue, uint16_t *pLen, uint16_t offset, uint16_t maxLen, uint8_t method)
{
    bStatus_t status = SUCCESS;
    // Make sure it's not a blob operation (no attributes in the profile are long)
    if(offset > 0)
    {
        return (ATT_ERR_ATTR_NOT_LONG);
    }

    if(pAttr->type.len == ATT_BT_UUID_SIZE)
    {
        // 16-bit UUID
        uint16_t uuid = BUILD_UINT16(pAttr->type.uuid[0], pAttr->type.uuid[1]);
        switch(uuid)
        {
            // No need for "GATT_SERVICE_UUID" or "GATT_CLIENT_CHAR_CFG_UUID" cases;
            // gattserverapp handles those reads

            // characteristics 1 and 2 have read permissions
            // characteritisc 3 does not have read permissions; therefore it is not
            //   included here
            // characteristic 4 does not have read permissions, but because it
            //   can be sent as a notification, it is included here
            case EVENT_CHAR1_UUID:
                if(maxLen > EVENT_CHAR1_LEN)
                {
                    *pLen = EVENT_CHAR1_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case EVENT_CHAR2_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Request\",\"format\":\"uint8[n]\",\"values\":\"%d\"}", pAttr->pValue[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > EVENT_CHAR2_LEN)
                        {
                            *pLen = EVENT_CHAR2_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case EVENT_CHAR3_UUID:
                if(maxLen > EVENT_CHAR3_LEN)
                {
                    *pLen = EVENT_CHAR3_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case EVENT_CHAR4_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Response\",\"format\":\"uint8[n]\",\"values\":\"%d\"}", pAttr->pValue[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > EVENT_CHAR4_LEN)
                        {
                            *pLen = EVENT_CHAR4_LEN;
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
        uint16_t uuid = BUILD_UINT16(pAttr->type.uuid[12], pAttr->type.uuid[13]);
        switch(uuid)
        {
            // No need for "GATT_SERVICE_UUID" or "GATT_CLIENT_CHAR_CFG_UUID" cases;
            // gattserverapp handles those reads

            // characteristics 1 and 2 have read permissions
            // characteritisc 3 does not have read permissions; therefore it is not
            //   included here
            // characteristic 4 does not have read permissions, but because it
            //   can be sent as a notification, it is included here
            case EVENT_CHAR1_UUID:
                if(maxLen > EVENT_CHAR1_LEN)
                {
                    *pLen = EVENT_CHAR1_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case EVENT_CHAR2_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Request\",\"format\":\"uint8[n]\",\"values\":\"%d\"}", pAttr->pValue[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > EVENT_CHAR2_LEN)
                        {
                            *pLen = EVENT_CHAR2_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case EVENT_CHAR3_UUID:
                if(maxLen > EVENT_CHAR3_LEN)
                {
                    *pLen = EVENT_CHAR3_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case EVENT_CHAR4_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Response\",\"format\":\"uint8[n]\",\"values\":\"%d\"}", pAttr->pValue[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > EVENT_CHAR4_LEN)
                        {
                            *pLen = EVENT_CHAR4_LEN;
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

    return (status);
}

/*********************************************************************
 * @fn      EVENT_WriteAttrCB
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
static bStatus_t EVENT_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method)
{
    bStatus_t status = SUCCESS;
    uint8_t   notifyApp = 0xFF;
    uint16_t dbg_uuid;

    if(pAttr->type.len == ATT_BT_UUID_SIZE)
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[0], pAttr->type.uuid[1]);
    else
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[12], pAttr->type.uuid[13]);
    PRINT("EVENT WriteAttrCB: uuid=0x%04X len=%u off=%u method=%u\n",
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
            case EVENT_CHAR1_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > EVENT_CHAR1_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    notifyApp = EVENT_CHAR1;
                }
                break;

            case EVENT_CHAR3_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > EVENT_CHAR3_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, EVENT_CHAR3_LEN);
                    notifyApp = EVENT_CHAR3;
                }
                break;

#if (BYD_SN_STORE_ENABLE)
            case EVENT_CHAR5_UUID:
                if(offset == 0)
                {
                    if(len > EVENT_CHAR5_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }

                if(status == SUCCESS)
                {
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    notifyApp = EVENT_CHAR5;
                }
                break;
#endif

            case GATT_CLIENT_CHAR_CFG_UUID:
                status = GATTServApp_ProcessCCCWriteReq(connHandle, pAttr, pValue, len,
                                                        offset, GATT_CLIENT_CFG_NOTIFY);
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
            case EVENT_CHAR1_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > EVENT_CHAR1_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    notifyApp = EVENT_CHAR1;
                }
                break;

            case EVENT_CHAR3_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > EVENT_CHAR3_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, EVENT_CHAR3_LEN);
                    notifyApp = EVENT_CHAR3;
                }
                break;

#if (BYD_SN_STORE_ENABLE)
            case EVENT_CHAR5_UUID:
                if(offset == 0)
                {
                    if(len > EVENT_CHAR5_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }

                if(status == SUCCESS)
                {
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    notifyApp = EVENT_CHAR5;
                }
                break;
#endif

            case GATT_CLIENT_CHAR_CFG_UUID:
                status = GATTServApp_ProcessCCCWriteReq(connHandle, pAttr, pValue, len,
                                                        offset, GATT_CLIENT_CFG_NOTIFY);
                break;

            default:
                // Should never get here! (characteristics 2 and 4 do not have write permissions)
                status = ATT_ERR_ATTR_NOT_FOUND;
                break;
        }
    }

    // If a charactersitic value changed then callback function to notify application of change
    if((notifyApp != 0xFF) && EVENT_AppCBs && EVENT_AppCBs->pfnEVENTChange)
    {
        EVENT_AppCBs->pfnEVENTChange(notifyApp, pValue, len);
    }

    return (status);
}

/*********************************************************************
 * @fn          EVENT_HandleConnStatusCB
 *
 * @brief       Simple Profile link status change handler function.
 *
 * @param       connHandle - connection handle
 * @param       changeType - type of change
 *
 * @return      none
 */
static void EVENT_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType)
{
    // Make sure this is not loopback connection
    if(connHandle != LOOPBACK_CONNHANDLE)
    {
        // Reset Client Char Config if connection has dropped
        if((changeType == LINKDB_STATUS_UPDATE_REMOVED) ||
           ((changeType == LINKDB_STATUS_UPDATE_STATEFLAGS) &&
            (!linkDB_Up(connHandle))))
        {

            GATTServApp_InitCharCfg(connHandle, EVENTChar1Config);
            GATTServApp_InitCharCfg(connHandle, EVENTChar3Config);
#if (BYD_SN_STORE_ENABLE)
            GATTServApp_InitCharCfg(connHandle, EVENTChar5Config);
#endif

        }
    }
}

/*********************************************************************
*********************************************************************/