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
#include "ota_service.h"

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

// Position of OTAchar4 value in attribute array
#define OTA_CHAR2_VALUE_POS    4
#define OTA_CHAR3_VALUE_POS    7
#define OTA_CHAR4_VALUE_POS    10

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */
// Simple GATT Profile Service UUID: 0x3004
const uint8_t OTAServUUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x04,0x30,0x00,0x00 };

// Characteristic 1 UUID: 0x200C
const uint8_t OTAchar1UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0C,0x20,0x00,0x00 };

// Characteristic 2 UUID: 0x200D
const uint8_t OTAchar2UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0D,0x20,0x00,0x00 };

// Characteristic 3 UUID: 0x200F
const uint8_t OTAchar3UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0F,0x20,0x00,0x00 };

// Characteristic 4 UUID: 0x2013
const uint8_t OTAchar4UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x13,0x20,0x00,0x00 };

// Characteristic 5 UUID: 0x2010
const uint8_t OTAchar5UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x10,0x20,0x00,0x00 };

/*********************************************************************
 * EXTERNAL VARIABLES
 */

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */

/*********************************************************************
 * LOCAL VARIABLES
 */

static OTACBs_t *OTA_AppCBs = NULL;

/*********************************************************************
 * Profile Attributes - variables
 */

// Simple Profile Service attribute
static const gattAttrType_t OTAService = {ATT_UUID_SIZE, OTAServUUID};

// Simple Profile Characteristic 1 Properties
static uint8_t OTAChar1Props = GATT_PROP_WRITE;

// Characteristic 1 Value
static uint8_t OTAChar1[OTA_CHAR1_LEN] = {0};

// Simple Profile Characteristic 1 User Description
static uint8_t OTAChar1UserDesp[] = "Write Data\0";

// Simple Profile Characteristic 2 Properties
static uint8_t OTAChar2Props = GATT_PROP_NOTIFY;

// Characteristic 2 Value
static uint8_t OTAChar2[OTA_CHAR2_LEN] = {0};

// Simple Profile Characteristic 2 User Description
static uint8_t OTAChar2UserDesp[] = "Notify\0";

static gattCharCfg_t OTAChar2Config[PERIPHERAL_MAX_CONNECTION];

// Simple Profile Characteristic 3 Properties
static uint8_t OTAChar3Props = GATT_PROP_READ | GATT_PROP_WRITE | GATT_PROP_NOTIFY;

// Characteristic 3 Value
static uint8_t OTAChar3[OTA_CHAR3_LEN] = {0};

static gattCharCfg_t OTAChar3Config[PERIPHERAL_MAX_CONNECTION];

// Simple Profile Characteristic 3 User Description
static uint8_t OTAChar3UserDesp[] = "Characteristic 3\0";

// Simple Profile Characteristic 4 Properties
static uint8_t OTAChar4Props = GATT_PROP_READ | GATT_PROP_NOTIFY;

// Characteristic 4 Value
static uint8_t OTAChar4[OTA_CHAR4_LEN] = {0};

// Simple Profile Characteristic 4 Configuration Each client has its own
// instantiation of the Client Characteristic Configuration. Reads of the
// Client Characteristic Configuration only shows the configuration for
// that client and writes only affect the configuration of that client.
static gattCharCfg_t OTAChar4Config[PERIPHERAL_MAX_CONNECTION];

// Simple Profile Characteristic 4 User Description
static uint8_t OTAChar4UserDesp[] = "Characteristic 4\0";

// Simple Profile Characteristic 5 Properties
static uint8_t OTAChar5Props = GATT_PROP_READ;

// Characteristic 5 Value
static uint8_t OTAChar5[OTA_CHAR5_LEN] = {0};

// Simple Profile Characteristic 5 User Description
static uint8_t OTAChar5UserDesp[] = "Characteristic 5\0";

/*********************************************************************
 * Profile Attributes - Table
 */

static gattAttribute_t OTAAttrTbl[] = {
    // Simple Profile Service
    {
        {ATT_BT_UUID_SIZE, primaryServiceUUID}, /* type */
        GATT_PERMIT_READ,                       /* permissions */
        0,                                      /* handle */
        (uint8_t *)&OTAService                  /* pValue */
    },

    // Characteristic 1 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &OTAChar1Props},

    // Characteristic Value 1
    {
        {ATT_UUID_SIZE, OTAchar1UUID},
        GATT_PERMIT_WRITE,
        0,
        OTAChar1},

    // // Characteristic 1 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     OTAChar1UserDesp},

    // Characteristic 2 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &OTAChar2Props},

    // Characteristic Value 2
    {
        {ATT_UUID_SIZE, OTAchar2UUID},
        GATT_PERMIT_READ,
        0,
        OTAChar2},

    // Characteristic 2 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)OTAChar2Config},

    // // Characteristic 2 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     OTAChar2UserDesp},

    // Characteristic 3 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &OTAChar3Props},

    // Characteristic Value 3
    {
        {ATT_UUID_SIZE, OTAchar3UUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        OTAChar3},

    // Characteristic 3 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)OTAChar3Config},

    // // Characteristic 3 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     OTAChar3UserDesp},

    // Characteristic 4 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &OTAChar4Props},

    // Characteristic Value 4
    {
        {ATT_UUID_SIZE, OTAchar4UUID},
        GATT_PERMIT_READ,
        0,
        OTAChar4},

    // Characteristic 4 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)OTAChar4Config},

    // // Characteristic 4 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     OTAChar4UserDesp},

    // Characteristic 5 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &OTAChar5Props},

    // Characteristic Value 5
    {
        {ATT_UUID_SIZE, OTAchar5UUID},
        GATT_PERMIT_READ,
        0,
        OTAChar5},

    // // Characteristic 5 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     OTAChar5UserDesp},
};

/*********************************************************************
 * LOCAL FUNCTIONS
 */
static bStatus_t OTA_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                          uint8_t *pValue, uint16_t *pLen, uint16_t offset, uint16_t maxLen, uint8_t method);
static bStatus_t OTA_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method);
static void OTA_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType);

/*********************************************************************
 * PROFILE CALLBACKS
 */
// Simple Profile Service Callbacks
gattServiceCBs_t OTACBs = {
    OTA_ReadAttrCB,  // Read callback function pointer
    OTA_WriteAttrCB, // Write callback function pointer
    NULL                       // Authorization callback function pointer
};

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      OTA_AddService
 *
 * @brief   Initializes the Simple Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 *
 * @return  Success or Failure
 */
bStatus_t OTA_AddService(uint32_t services)
{
    uint8_t status = SUCCESS;

    // Initialize Client Characteristic Configuration attributes
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, OTAChar2Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, OTAChar3Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, OTAChar4Config);

    // Register with Link DB to receive link status change callback
    linkDB_Register(OTA_HandleConnStatusCB);

    if(services & OTA_SERVICE)
    {
        // Register GATT attribute list and CBs with GATT Server App
        status = GATTServApp_RegisterService(OTAAttrTbl,
                                             GATT_NUM_ATTRS(OTAAttrTbl),
                                             GATT_MAX_ENCRYPT_KEY_SIZE,
                                             &OTACBs);
    }

    return (status);
}

/*********************************************************************
 * @fn      OTA_RegisterAppCBs
 *
 * @brief   Registers the application callback function. Only call
 *          this function once.
 *
 * @param   callbacks - pointer to application callbacks.
 *
 * @return  SUCCESS or bleAlreadyInRequestedMode
 */
bStatus_t OTA_RegisterAppCBs(OTACBs_t *appCallbacks)
{
    if(appCallbacks)
    {
        OTA_AppCBs = appCallbacks;

        return (SUCCESS);
    }
    else
    {
        return (bleAlreadyInRequestedMode);
    }
}

/*********************************************************************
 * @fn      OTA_SetParameter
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
bStatus_t OTA_SetParameter(uint8_t param, uint8_t len, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case OTA_CHAR1:
            if(len == OTA_CHAR1_LEN)
            {
                tmos_memcpy(OTAChar1, value, OTA_CHAR1_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case OTA_CHAR2:
            if(len == OTA_CHAR2_LEN)
            {
                tmos_memcpy(OTAChar2, value, OTA_CHAR2_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case OTA_CHAR3:
            if(len == OTA_CHAR3_LEN)
            {
                tmos_memcpy(OTAChar3, value, OTA_CHAR3_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case OTA_CHAR4:
            if(len == OTA_CHAR4_LEN)
            {
                tmos_memcpy(OTAChar4, value, OTA_CHAR4_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case OTA_CHAR5:
            if(len == OTA_CHAR5_LEN)
            {
                tmos_memcpy(OTAChar5, value, OTA_CHAR5_LEN);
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
 * @fn      OTA_GetParameter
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
bStatus_t OTA_GetParameter(uint8_t param, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case OTA_CHAR1:
            tmos_memcpy(value, OTAChar1, OTA_CHAR1_LEN);
            break;

        case OTA_CHAR2:
            tmos_memcpy(value, OTAChar2, OTA_CHAR2_LEN);
            break;

        case OTA_CHAR3:
            tmos_memcpy(value, OTAChar3, OTA_CHAR3_LEN);
            break;

        case OTA_CHAR4:
            tmos_memcpy(value, OTAChar4, OTA_CHAR4_LEN);
            break;

        case OTA_CHAR5:
            tmos_memcpy(value, OTAChar5, OTA_CHAR5_LEN);
            break;

        default:
            ret = INVALIDPARAMETER;
            break;
    }

    return (ret);
}

/*********************************************************************
 * @fn          OTA_Notify
 *
 * @brief       Send a notification containing a heart rate
 *              measurement.
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification structure
 *
 * @return      Success or Failure
 */
bStatus_t OTA_Notify_CHAR2(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, OTAChar2Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = OTAAttrTbl[OTA_CHAR2_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

/*********************************************************************
 * @fn          OTA_Notify
 *
 * @brief       Send a notification containing a heart rate
 *              measurement.
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification structure
 *
 * @return      Success or Failure
 */
bStatus_t OTA_Notify_CHAR3(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, OTAChar3Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = OTAAttrTbl[OTA_CHAR3_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

/*********************************************************************
 * @fn          OTA_Notify
 *
 * @brief       Send a notification containing a heart rate
 *              measurement.
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification structure
 *
 * @return      Success or Failure
 */
bStatus_t OTA_Notify_CHAR4(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, OTAChar4Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = OTAAttrTbl[OTA_CHAR4_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

/*********************************************************************
 * @fn          OTA_ReadAttrCB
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
static bStatus_t OTA_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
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
            case OTA_CHAR1_UUID:
                if(maxLen > OTA_CHAR1_LEN)
                {
                    *pLen = OTA_CHAR1_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case OTA_CHAR2_UUID:
                if(maxLen > OTA_CHAR2_LEN)
                {
                    *pLen = OTA_CHAR2_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case OTA_CHAR4_UUID:
                if(maxLen > OTA_CHAR4_LEN)
                {
                    *pLen = OTA_CHAR4_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case OTA_CHAR5_UUID:
                if(maxLen > OTA_CHAR5_LEN)
                {
                    *pLen = OTA_CHAR5_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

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

            case OTA_CHAR3_UUID:
                if(maxLen > OTA_CHAR3_LEN)
                {
                    *pLen = OTA_CHAR3_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case OTA_CHAR4_UUID:
                if(maxLen > OTA_CHAR4_LEN)
                {
                    *pLen = OTA_CHAR4_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case OTA_CHAR5_UUID:
                if(maxLen > OTA_CHAR5_LEN)
                {
                    *pLen = OTA_CHAR5_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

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
 * @fn      OTA_WriteAttrCB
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
static bStatus_t OTA_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method)
{
    bStatus_t status = SUCCESS;
    uint8_t   notifyApp = 0xFF;
    uint16_t dbg_uuid;

    if(pAttr->type.len == ATT_BT_UUID_SIZE)
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[0], pAttr->type.uuid[1]);
    else
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[12], pAttr->type.uuid[13]);
    PRINT("OTA WriteAttrCB: uuid=0x%04X len=%u off=%u method=%u\n",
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
            case OTA_CHAR1_UUID:
                //Validate the value - OTA升级过程中车机向IOT设备发送的数据 (多帧 uint8[n] 数据格式)
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > OTA_CHAR1_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }

                //Write the value（按实际写入长度拷贝，便于比亚迪 OTA 变长帧）
                if(status == SUCCESS)
                {
                    if(len > 0)
                    {
                        PRINT("OTA_CHAR1 write: len=%u off=%u method=%u head=%02X %02X %02X %02X tail=%02X\n",
                              (unsigned)len, (unsigned)offset, (unsigned)method,
                              pValue[0], (len > 1) ? pValue[1] : 0,
                              (len > 2) ? pValue[2] : 0, (len > 3) ? pValue[3] : 0,
                              pValue[len - 1]);
                        if(len <= 40)
                        {
                            uint16_t k;
                            PRINT("OTA_CHAR1 bytes:");
                            for(k = 0; k < len; k++)
                                PRINT(" %02X", pValue[k]);
                            PRINT("\n");
                        }
                    }
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    if(len < OTA_CHAR1_LEN)
                        tmos_memset(pAttr->pValue + len, 0, OTA_CHAR1_LEN - len);
                    notifyApp = OTA_CHAR1;
                }
                break;

            case OTA_CHAR3_UUID:
                //Validate the value - OTA Capability (0~1)
                // 0=Not Support, 1=Support
                // 同时支持 Read、Write、Notify
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > OTA_CHAR3_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, OTA_CHAR3_LEN);
                    notifyApp = OTA_CHAR3;
                }
                break;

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
            case OTA_CHAR1_UUID:
                //Validate the value - OTA升级过程中车机向IOT设备发送的数据 (多帧 uint8[n] 数据格式)
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > OTA_CHAR1_LEN)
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
                    if(len > 0)
                    {
                        PRINT("OTA_CHAR1 write(128b): len=%u off=%u method=%u head=%02X %02X %02X %02X tail=%02X\n",
                              (unsigned)len, (unsigned)offset, (unsigned)method,
                              pValue[0], (len > 1) ? pValue[1] : 0,
                              (len > 2) ? pValue[2] : 0, (len > 3) ? pValue[3] : 0,
                              pValue[len - 1]);
                        if(len <= 40)
                        {
                            uint16_t k;
                            PRINT("OTA_CHAR1 bytes:");
                            for(k = 0; k < len; k++)
                                PRINT(" %02X", pValue[k]);
                            PRINT("\n");
                        }
                    }
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    if(len < OTA_CHAR1_LEN)
                        tmos_memset(pAttr->pValue + len, 0, OTA_CHAR1_LEN - len);
                    notifyApp = OTA_CHAR1;
                }
                break;

            case OTA_CHAR3_UUID:
                //Validate the value - OTA Capability (0~1)
                // 0=Not Support, 1=Support
                // 同时支持 Read、Write、Notify
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > OTA_CHAR3_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, OTA_CHAR3_LEN);
                    notifyApp = OTA_CHAR3;
                }
                break;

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
    if((notifyApp != 0xFF) && OTA_AppCBs && OTA_AppCBs->pfnOTAChange)
    {
        OTA_AppCBs->pfnOTAChange(notifyApp, pValue, len);
    }

    return (status);
}

/*********************************************************************
 * @fn          OTA_HandleConnStatusCB
 *
 * @brief       Simple Profile link status change handler function.
 *
 * @param       connHandle - connection handle
 * @param       changeType - type of change
 *
 * @return      none
 */
static void OTA_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType)
{
    // Make sure this is not loopback connection
    if(connHandle != LOOPBACK_CONNHANDLE)
    {
        // Reset Client Char Config if connection has dropped
        if((changeType == LINKDB_STATUS_UPDATE_REMOVED) ||
           ((changeType == LINKDB_STATUS_UPDATE_STATEFLAGS) &&
            (!linkDB_Up(connHandle))))
        {
            GATTServApp_InitCharCfg(connHandle, OTAChar2Config);
            GATTServApp_InitCharCfg(connHandle, OTAChar3Config);
            GATTServApp_InitCharCfg(connHandle, OTAChar4Config);
        }
    }
}

/*********************************************************************
*********************************************************************/