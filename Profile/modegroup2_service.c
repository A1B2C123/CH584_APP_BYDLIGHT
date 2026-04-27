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
#include "modegroup2_service.h"

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

// Position of MODEGROUP2char1 value in attribute array
#define MODEGROUP2_CHAR1_VALUE_POS    2
#define MODEGROUP2_CHAR3_VALUE_POS    7
#define MODEGROUP2_CHAR5_VALUE_POS    12
#define MODEGROUP2_CHAR7_VALUE_POS    17
#define MODEGROUP2_CHAR9_VALUE_POS    22
#define MODEGROUP2_CHAR11_VALUE_POS   27
#define MODEGROUP2_CHAR13_VALUE_POS   32
#define MODEGROUP2_CHAR15_VALUE_POS   37
#define MODEGROUP2_CHAR16_VALUE_POS   40

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */
// Simple GATT Profile Service UUID: 0xFFF0
const uint8_t MODEGROUP2ServUUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x09,0x30,0x00,0x00 };

// Characteristic 1 UUID: 0xFFF1
const uint8_t MODEGROUP2char1UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0F,0x00,0x00,0x00 };

// Characteristic 2 UUID: 0xFFF2
const uint8_t MODEGROUP2char2UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0F,0x10,0x00,0x00 };

// Characteristic 3 UUID: 0xFFF3
const uint8_t MODEGROUP2char3UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x10,0x00,0x00,0x00 };

// Characteristic 4 UUID: 0xFFF4
const uint8_t MODEGROUP2char4UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x10,0x10,0x00,0x00 };

// Characteristic 1 UUID: 0xFFF1
const uint8_t MODEGROUP2char5UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x11,0x00,0x00,0x00 };

// Characteristic 2 UUID: 0xFFF2
const uint8_t MODEGROUP2char6UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x11,0x10,0x00,0x00 };

// Characteristic 3 UUID: 0xFFF3
const uint8_t MODEGROUP2char7UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x12,0x00,0x00,0x00 };

// Characteristic 4 UUID: 0xFFF4
const uint8_t MODEGROUP2char8UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x12,0x10,0x00,0x00 };

// Characteristic 1 UUID: 0xFFF1
const uint8_t MODEGROUP2char9UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x13,0x00,0x00,0x00 };

// Characteristic 2 UUID: 0xFFF2
const uint8_t MODEGROUP2char10UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x13,0x10,0x00,0x00 };

// Characteristic 3 UUID: 0xFFF3
const uint8_t MODEGROUP2char11UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x14,0x00,0x00,0x00 };

// Characteristic 4 UUID: 0xFFF4
const uint8_t MODEGROUP2char12UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x14,0x10,0x00,0x00 };

// Characteristic 1 UUID: 0xFFF1
const uint8_t MODEGROUP2char13UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x15,0x00,0x00,0x00 };

// Characteristic 2 UUID: 0xFFF2
const uint8_t MODEGROUP2char14UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x15,0x10,0x00,0x00 };

// Characteristic 3 UUID: 0xFFF3
const uint8_t MODEGROUP2char15UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x16,0x00,0x00,0x00 };

// Characteristic 4 UUID: 0xFFF4
const uint8_t MODEGROUP2char16UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x16,0x10,0x00,0x00 };

/*********************************************************************
 * EXTERNAL VARIABLES
 */

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */

/*********************************************************************
 * LOCAL VARIABLES
 */

static MODEGROUP2CBs_t *MODEGROUP2_AppCBs = NULL;

/*********************************************************************
 * Profile Attributes - variables
 */

// Simple Profile Service attribute
static const gattAttrType_t MODEGROUP2Service = {ATT_UUID_SIZE, MODEGROUP2ServUUID};

// Simple Profile Characteristic 1 Properties
static uint8_t MODEGROUP2Char1Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char1Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 1 Value
static uint8_t MODEGROUP2Char1[MODEGROUP2_CHAR1_LEN] = {0};

// Simple Profile Characteristic 1 User Description
static uint8_t MODEGROUP2Char1UserDesp[] = "Characteristic 1\0";

// Simple Profile Characteristic 2 Properties
static uint8_t MODEGROUP2Char2Props = GATT_PROP_READ;

// Characteristic 2 Value
static uint8_t MODEGROUP2Char2[MODEGROUP2_CHAR2_LEN] = {0};

// Simple Profile Characteristic 2 User Description
static uint8_t MODEGROUP2Char2UserDesp[] = "Characteristic 2\0";

// Simple Profile Characteristic 3 Properties
static uint8_t MODEGROUP2Char3Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char3Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 3 Value
static uint8_t MODEGROUP2Char3[MODEGROUP2_CHAR3_LEN] = {0};

// Simple Profile Characteristic 3 User Description
static uint8_t MODEGROUP2Char3UserDesp[] = "Characteristic 3\0";

// Simple Profile Characteristic 4 Properties
static uint8_t MODEGROUP2Char4Props = GATT_PROP_READ;

// Characteristic 4 Value
static uint8_t MODEGROUP2Char4[MODEGROUP2_CHAR4_LEN] = {0};

// Simple Profile Characteristic 4 User Description
static uint8_t MODEGROUP2Char4UserDesp[] = "Characteristic 4\0";

// Simple Profile Characteristic 1 Properties
static uint8_t MODEGROUP2Char5Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char5Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 1 Value
static uint8_t MODEGROUP2Char5[MODEGROUP2_CHAR5_LEN] = {0};

// Simple Profile Characteristic 1 User Description
static uint8_t MODEGROUP2Char5UserDesp[] = "Characteristic 5\0";

// Simple Profile Characteristic 2 Properties
static uint8_t MODEGROUP2Char6Props = GATT_PROP_READ;

// Characteristic 2 Value
static uint8_t MODEGROUP2Char6[MODEGROUP2_CHAR6_LEN] = {0};

// Simple Profile Characteristic 2 User Description
static uint8_t MODEGROUP2Char6UserDesp[] = "Characteristic 6\0";

// Simple Profile Characteristic 3 Properties
static uint8_t MODEGROUP2Char7Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char7Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 3 Value
static uint8_t MODEGROUP2Char7[MODEGROUP2_CHAR7_LEN] = {0};

// Simple Profile Characteristic 3 User Description
static uint8_t MODEGROUP2Char7UserDesp[] = "Characteristic 7\0";

// Simple Profile Characteristic 4 Properties
static uint8_t MODEGROUP2Char8Props = GATT_PROP_READ;

// Characteristic 4 Value
static uint8_t MODEGROUP2Char8[MODEGROUP2_CHAR8_LEN] = {0};

// Simple Profile Characteristic 4 User Description
static uint8_t MODEGROUP2Char8UserDesp[] = "Characteristic 8\0";

// Simple Profile Characteristic 1 Properties
static uint8_t MODEGROUP2Char9Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char9Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 1 Value
static uint8_t MODEGROUP2Char9[MODEGROUP2_CHAR9_LEN] = {0};

// Simple Profile Characteristic 1 User Description
static uint8_t MODEGROUP2Char9UserDesp[] = "Characteristic 9\0";

// Simple Profile Characteristic 2 Properties
static uint8_t MODEGROUP2Char10Props = GATT_PROP_READ;

// Characteristic 2 Value
static uint8_t MODEGROUP2Char10[MODEGROUP2_CHAR10_LEN] = {0};

// Simple Profile Characteristic 2 User Description
static uint8_t MODEGROUP2Char10UserDesp[] = "Characteristic 10\0";

// Simple Profile Characteristic 3 Properties
static uint8_t MODEGROUP2Char11Props = GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char11Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 3 Value
static uint8_t MODEGROUP2Char11[MODEGROUP2_CHAR11_LEN] = {0};

// Simple Profile Characteristic 3 User Description
static uint8_t MODEGROUP2Char11UserDesp[] = "Characteristic 11\0";

// Simple Profile Characteristic 4 Properties
static uint8_t MODEGROUP2Char12Props = GATT_PROP_READ;

// Characteristic 4 Value
static uint8_t MODEGROUP2Char12[MODEGROUP2_CHAR4_LEN] = {0};

// Simple Profile Characteristic 4 User Description
static uint8_t MODEGROUP2Char12UserDesp[] = "Characteristic 12\0";

// Simple Profile Characteristic 1 Properties
static uint8_t MODEGROUP2Char13Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char13Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 1 Value
static uint8_t MODEGROUP2Char13[MODEGROUP2_CHAR13_LEN] = {0};

// Simple Profile Characteristic 1 User Description
static uint8_t MODEGROUP2Char13UserDesp[] = "Characteristic 13\0";

// Simple Profile Characteristic 2 Properties
static uint8_t MODEGROUP2Char14Props = GATT_PROP_READ;

// Characteristic 2 Value
static uint8_t MODEGROUP2Char14[MODEGROUP2_CHAR14_LEN] = {0};

// Simple Profile Characteristic 2 User Description
static uint8_t MODEGROUP2Char14UserDesp[] = "Characteristic 14\0";

// Simple Profile Characteristic 3 Properties
static uint8_t MODEGROUP2Char15Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char15Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 3 Value
static uint8_t MODEGROUP2Char15[MODEGROUP2_CHAR15_LEN] = {0};

// Simple Profile Characteristic 3 User Description
static uint8_t MODEGROUP2Char15UserDesp[] = "Characteristic 15\0";

// Simple Profile Characteristic 4 Properties
static uint8_t MODEGROUP2Char16Props = GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP2Char16Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 4 Value
static uint8_t MODEGROUP2Char16[MODEGROUP2_CHAR4_LEN] = {0};

// Simple Profile Characteristic 4 User Description
static uint8_t MODEGROUP2Char16UserDesp[] = "Characteristic 16\0";

/*********************************************************************
 * Profile Attributes - Table
 */

static gattAttribute_t MODEGROUP2AttrTbl[] = {
    // Simple Profile Service
    {
        {ATT_BT_UUID_SIZE, primaryServiceUUID}, /* type */
        GATT_PERMIT_READ,                       /* permissions */
        0,                                      /* handle */
        (uint8_t *)&MODEGROUP2Service           /* pValue */
    },

    // Characteristic 1 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char1Props},

    // Characteristic Value 1
    {
        {ATT_UUID_SIZE, MODEGROUP2char1UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP2Char1},

    // Characteristic 1 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char1Config},

    // // Characteristic 1 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char1UserDesp},

    // Characteristic 2 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char2Props},

    // Characteristic Value 2
    {
        {ATT_UUID_SIZE, MODEGROUP2char2UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char2},

    // // Characteristic 2 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char2UserDesp},

    // Characteristic 3 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char3Props},

    // Characteristic Value 3
    {
        {ATT_UUID_SIZE, MODEGROUP2char3UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP2Char3},

    // Characteristic 3 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char3Config},

    // // Characteristic 3 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char3UserDesp},

    // Characteristic 4 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char4Props},

    // Characteristic Value 4
    {
        {ATT_UUID_SIZE, MODEGROUP2char4UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char4},


    // // Characteristic 4 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char4UserDesp},

    // Characteristic 5 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char5Props},

    // Characteristic Value 5
    {
        {ATT_UUID_SIZE, MODEGROUP2char5UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP2Char5},

    // Characteristic 5 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char5Config},

    // // Characteristic 5 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char5UserDesp},

    // Characteristic 6 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char6Props},

    // Characteristic Value 6
    {
        {ATT_UUID_SIZE, MODEGROUP2char6UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char6},

    // // Characteristic 6 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char6UserDesp},

    // Characteristic 7 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char7Props},

    // Characteristic Value 7
    {
        {ATT_UUID_SIZE, MODEGROUP2char7UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP2Char7},

    // Characteristic 7 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char7Config},

    // // Characteristic 7 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char7UserDesp},

    // Characteristic 8 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char8Props},

    // Characteristic Value 8
    {
        {ATT_UUID_SIZE, MODEGROUP2char8UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char8},


    // // Characteristic 8 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char8UserDesp},

    // Characteristic 9 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char9Props},

    // Characteristic Value 9
    {
        {ATT_UUID_SIZE, MODEGROUP2char9UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP2Char9},

    // Characteristic 9 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char9Config},

    // // Characteristic 9 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char9UserDesp},

    // Characteristic 10 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char10Props},

    // Characteristic Value 10
    {
        {ATT_UUID_SIZE, MODEGROUP2char10UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char10},

    // // Characteristic 10 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char10UserDesp},

    // Characteristic 11 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char11Props},

    // Characteristic Value 11
    {
        {ATT_UUID_SIZE, MODEGROUP2char11UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char11},

    // Characteristic 11 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char11Config},

    // // Characteristic 11 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char11UserDesp},

    // Characteristic 12 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char12Props},

    // Characteristic Value 12
    {
        {ATT_UUID_SIZE, MODEGROUP2char12UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char12},


    // // Characteristic 12 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char12UserDesp},

    // Characteristic 13 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char13Props},

    // Characteristic Value 13
    {
        {ATT_UUID_SIZE, MODEGROUP2char13UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP2Char13},

    // Characteristic 13 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char13Config},

    // // Characteristic 13 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char9UserDesp},

    // Characteristic 14 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char14Props},

    // Characteristic Value 14
    {
        {ATT_UUID_SIZE, MODEGROUP2char14UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char14},

    // // Characteristic 14 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char14UserDesp},

    // Characteristic 15 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char15Props},

    // Characteristic Value 15
    {
        {ATT_UUID_SIZE, MODEGROUP2char15UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP2Char15},

    // Characteristic 15 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char15Config},

    // // Characteristic 15 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char15UserDesp},

    // Characteristic 16 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP2Char16Props},

    // Characteristic Value 16
    {
        {ATT_UUID_SIZE, MODEGROUP2char16UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP2Char16},

    // Characteristic 16 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP2Char16Config},


    // // Characteristic 16 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP2Char16UserDesp},
};

/*********************************************************************
 * LOCAL FUNCTIONS
 */
static bStatus_t MODEGROUP2_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                          uint8_t *pValue, uint16_t *pLen, uint16_t offset, uint16_t maxLen, uint8_t method);
static bStatus_t MODEGROUP2_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method);

static void MODEGROUP2_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType);

/*********************************************************************
 * PROFILE CALLBACKS
 */
// Simple Profile Service Callbacks
gattServiceCBs_t MODEGROUP2CBs = {
    MODEGROUP2_ReadAttrCB,  // Read callback function pointer
    MODEGROUP2_WriteAttrCB, // Write callback function pointer
    NULL                       // Authorization callback function pointer
};

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      MODEGROUP2_AddService
 *
 * @brief   Initializes the Simple Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 *
 * @return  Success or Failure
 */
bStatus_t MODEGROUP2_AddService(uint32_t services)
{
    uint8_t status = SUCCESS;

    // Initialize Client Characteristic Configuration attributes

    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char1Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char3Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char5Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char7Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char9Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char11Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char13Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char15Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP2Char16Config);
    
    // Register with Link DB to receive link status change callback
    linkDB_Register(MODEGROUP2_HandleConnStatusCB);

    if(services & MODEGROUP2_SERVICE)
    {
        // Register GATT attribute list and CBs with GATT Server App
        status = GATTServApp_RegisterService(MODEGROUP2AttrTbl,
                                             GATT_NUM_ATTRS(MODEGROUP2AttrTbl),
                                             GATT_MAX_ENCRYPT_KEY_SIZE,
                                             &MODEGROUP2CBs);
    }

    return (status);
}

/*********************************************************************
 * @fn      MODEGROUP2_RegisterAppCBs
 *
 * @brief   Registers the application callback function. Only call
 *          this function once.
 *
 * @param   callbacks - pointer to application callbacks.
 *
 * @return  SUCCESS or bleAlreadyInRequestedMode
 */
bStatus_t MODEGROUP2_RegisterAppCBs(MODEGROUP2CBs_t *appCallbacks)
{
    if(appCallbacks)
    {
        MODEGROUP2_AppCBs = appCallbacks;

        return (SUCCESS);
    }
    else
    {
        return (bleAlreadyInRequestedMode);
    }
}

/*********************************************************************
 * @fn      MODEGROUP2_SetParameter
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
bStatus_t MODEGROUP2_SetParameter(uint8_t param, uint8_t len, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case MODEGROUP2_CHAR1:
            if(len == MODEGROUP2_CHAR1_LEN)
            {
                tmos_memcpy(MODEGROUP2Char1, value, MODEGROUP2_CHAR1_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR2:
            if(len == MODEGROUP2_CHAR2_LEN)
            {
                tmos_memcpy(MODEGROUP2Char2, value, MODEGROUP2_CHAR2_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR3:
            if(len == MODEGROUP2_CHAR3_LEN)
            {
                tmos_memcpy(MODEGROUP2Char3, value, MODEGROUP2_CHAR3_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR4:
            if(len == MODEGROUP2_CHAR4_LEN)
            {
                tmos_memcpy(MODEGROUP2Char4, value, MODEGROUP2_CHAR4_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR5:
            if(len == MODEGROUP2_CHAR5_LEN)
            {
                tmos_memcpy(MODEGROUP2Char5, value, MODEGROUP2_CHAR5_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR6:
            if(len == MODEGROUP2_CHAR6_LEN)
            {
                tmos_memcpy(MODEGROUP2Char6, value, MODEGROUP2_CHAR6_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR7:
            if(len == MODEGROUP2_CHAR7_LEN)
            {
                tmos_memcpy(MODEGROUP2Char7, value, MODEGROUP2_CHAR7_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR8:
            if(len == MODEGROUP2_CHAR8_LEN)
            {
                tmos_memcpy(MODEGROUP2Char8, value, MODEGROUP2_CHAR8_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR9:
            if(len == MODEGROUP2_CHAR9_LEN)
            {
                tmos_memcpy(MODEGROUP2Char9, value, MODEGROUP2_CHAR9_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR10:
            if(len == MODEGROUP2_CHAR10_LEN)
            {
                tmos_memcpy(MODEGROUP2Char10, value, MODEGROUP2_CHAR10_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR11:
            if(len == MODEGROUP2_CHAR11_LEN)
            {
                tmos_memcpy(MODEGROUP2Char11, value, MODEGROUP2_CHAR11_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR12:
            if(len == MODEGROUP2_CHAR12_LEN)
            {
                tmos_memcpy(MODEGROUP2Char12, value, MODEGROUP2_CHAR12_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR13:
            if(len == MODEGROUP2_CHAR13_LEN)
            {
                tmos_memcpy(MODEGROUP2Char13, value, MODEGROUP2_CHAR13_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR14:
            if(len == MODEGROUP2_CHAR6_LEN)
            {
                tmos_memcpy(MODEGROUP2Char14, value, MODEGROUP2_CHAR14_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR15:
            if(len == MODEGROUP2_CHAR15_LEN)
            {
                tmos_memcpy(MODEGROUP2Char15, value, MODEGROUP2_CHAR15_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP2_CHAR16:
            if(len == MODEGROUP2_CHAR16_LEN)
            {
                tmos_memcpy(MODEGROUP2Char16, value, MODEGROUP2_CHAR16_LEN);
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
 * @fn      MODEGROUP2_GetParameter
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
bStatus_t MODEGROUP2_GetParameter(uint8_t param, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case MODEGROUP2_CHAR1:
            tmos_memcpy(value, MODEGROUP2Char1, MODEGROUP2_CHAR1_LEN);
            break;

        case MODEGROUP2_CHAR2:
            tmos_memcpy(value, MODEGROUP2Char2, MODEGROUP2_CHAR2_LEN);
            break;

        case MODEGROUP2_CHAR3:
            tmos_memcpy(value, MODEGROUP2Char3, MODEGROUP2_CHAR3_LEN);
            break;

        case MODEGROUP2_CHAR4:
            tmos_memcpy(value, MODEGROUP2Char4, MODEGROUP2_CHAR4_LEN);
            break;

        case MODEGROUP2_CHAR5:
            tmos_memcpy(value, MODEGROUP2Char5, MODEGROUP2_CHAR5_LEN);
            break;

        case MODEGROUP2_CHAR6:
            tmos_memcpy(value, MODEGROUP2Char6, MODEGROUP2_CHAR6_LEN);
            break;

        case MODEGROUP2_CHAR7:
            tmos_memcpy(value, MODEGROUP2Char7, MODEGROUP2_CHAR7_LEN);
            break;

        case MODEGROUP2_CHAR8:
            tmos_memcpy(value, MODEGROUP2Char8, MODEGROUP2_CHAR8_LEN);
            break;        

        case MODEGROUP2_CHAR9:
            tmos_memcpy(value, MODEGROUP2Char2, MODEGROUP2_CHAR9_LEN);
            break;

        case MODEGROUP2_CHAR10:
            tmos_memcpy(value, MODEGROUP2Char3, MODEGROUP2_CHAR10_LEN);
            break;

        case MODEGROUP2_CHAR11:
            tmos_memcpy(value, MODEGROUP2Char4, MODEGROUP2_CHAR11_LEN);
            break;

        case MODEGROUP2_CHAR12:
            tmos_memcpy(value, MODEGROUP2Char5, MODEGROUP2_CHAR12_LEN);
            break;

        case MODEGROUP2_CHAR13:
            tmos_memcpy(value, MODEGROUP2Char6, MODEGROUP2_CHAR13_LEN);
            break;

        case MODEGROUP2_CHAR14:
            tmos_memcpy(value, MODEGROUP2Char7, MODEGROUP2_CHAR14_LEN);
            break;

        case MODEGROUP2_CHAR15:
            tmos_memcpy(value, MODEGROUP2Char8, MODEGROUP2_CHAR15_LEN);
            break;

        case MODEGROUP2_CHAR16:
            tmos_memcpy(value, MODEGROUP2Char8, MODEGROUP2_CHAR16_LEN);
            break;


        default:
            ret = INVALIDPARAMETER;
            break;
    }

    return (ret);
}

/*********************************************************************
 * @fn          MODEGROUP2_Notify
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
 * @fn          MODEGROUP2_Notify
 *
 * @brief       Send a notification containing a heart rate
 *              measurement.
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification structure
 *
 * @return      Success or Failure
 */
bStatus_t MODEGROUP2_Notify_CHAR1(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char1Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR1_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP2_Notify_CHAR3(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char3Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR3_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP2_Notify_CHAR5(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char5Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR5_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP2_Notify_CHAR7(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char7Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR7_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP2_Notify_CHAR9(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char9Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR9_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP2_Notify_CHAR11(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char11Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR11_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP2_Notify_CHAR13(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char13Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR13_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP2_Notify_CHAR15(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char15Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR15_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP2_Notify_CHAR16(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP2Char16Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP2AttrTbl[MODEGROUP2_CHAR16_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

/*********************************************************************
 * @fn          MODEGROUP2_ReadAttrCB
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
static bStatus_t MODEGROUP2_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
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
            case MODEGROUP2_CHAR1_UUID:
                if(maxLen > MODEGROUP2_CHAR1_LEN)
                {
                    *pLen = MODEGROUP2_CHAR1_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR2_UUID:
                {
                    char jsonBuf[128];
                    // 按照新配置：{\"name\":\"Mode Select\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"0~3\"}
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Mode Select\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"0~3\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        // 如果JSON太长，返回截断版本
                        *pLen = (maxLen < jsonLen) ? maxLen : jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    break;
                }

             case MODEGROUP2_CHAR3_UUID:
                if(maxLen > MODEGROUP2_CHAR3_LEN)
                {
                    *pLen = MODEGROUP2_CHAR3_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR4_UUID:
                {
                    char jsonBuf[128];
                    // 按照新配置：{\"name\":\"Light Direction\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"0~3\"}
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Light Direction\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"0~3\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        // 如果JSON太长，返回截断版本
                        *pLen = (maxLen < jsonLen) ? maxLen : jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR5_UUID:
                if(maxLen > MODEGROUP2_CHAR5_LEN)
                {
                    *pLen = MODEGROUP2_CHAR5_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR6_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Light Effect\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"7\",\"values\":\"0~7\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR6_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR6_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP2_CHAR7_UUID:
                {
                    char jsonBuf[64];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf), "{\"uuid\":\"0x1012\",\"value\":%d}", pAttr->pValue[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR7_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR7_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR8_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Color Pick\",\"format\":\"uint8[n]\",\"values\":\"ffffffaaaaaabbbbbb\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR8_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR8_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR9_UUID:
                {
                    char jsonBuf[64];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf), "{\"uuid\":\"0x1013\",\"value\":%d}", pAttr->pValue[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR9_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR9_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR10_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Auto Brightness Switch\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"1\",\"values\":\"0~1\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR10_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR10_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP2_CHAR11_UUID:
                {
                    char jsonBuf[64];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf), "{\"uuid\":\"0x1014\",\"value\":%d}", pAttr->pValue[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR11_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR11_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR12_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Brightness Pct\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"100\",\"step\":\"1\",\"unit\":\"%\",\"values\":100}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR12_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR12_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR13_UUID:
                {
                    char jsonBuf[64];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf), "{\"uuid\":\"0x1015\",\"value\":%d}", pAttr->pValue[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR13_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR13_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR14_UUID:
                {
                    char jsonBuf[128];
                    // 简化JSON格式，只保留name和values字段
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Touch Control\",\"values\":\"0~1\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        // 如果JSON太长，返回截断版本
                        *pLen = (maxLen < jsonLen) ? maxLen : jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    break;
                }

             case MODEGROUP2_CHAR15_UUID:
                if(maxLen > MODEGROUP2_CHAR15_LEN)
                {
                    *pLen = MODEGROUP2_CHAR15_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR16_UUID:
                {
                    char jsonBuf[128];
                    // 按照新配置：{\"name\":\"Touch Slide\",\"format\":\"array\",\"values\":\"0001-0106\"}
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Touch Slide\",\"format\":\"array\",\"values\":\"0001-0106\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        // 如果JSON太长，返回截断版本
                        *pLen = (maxLen < jsonLen) ? maxLen : jsonLen;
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
            case MODEGROUP2_CHAR1_UUID:
                if(maxLen > MODEGROUP2_CHAR1_LEN)
                {
                    *pLen = MODEGROUP2_CHAR1_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR2_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Mode Select\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"0~3\"}");
                    if(jsonLen > 0)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR2_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR2_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP2_CHAR3_UUID:
                if(maxLen > MODEGROUP2_CHAR3_LEN)
                {
                    *pLen = MODEGROUP2_CHAR3_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR4_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Light Direction\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"0~3\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR4_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR4_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR5_UUID:
                if(maxLen > MODEGROUP2_CHAR5_LEN)
                {
                    *pLen = MODEGROUP2_CHAR5_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR6_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Light Effect\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"7\",\"values\":\"0~7\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR6_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR6_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP2_CHAR7_UUID:
                if(maxLen > MODEGROUP2_CHAR7_LEN)
                {
                    *pLen = MODEGROUP2_CHAR7_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR8_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Color Pick\",\"format\":\"uint8[n]\",\"values\":\"ffffffaaaaaabbbbbb\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR8_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR8_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR9_UUID:
                if(maxLen > MODEGROUP2_CHAR9_LEN)
                {
                    *pLen = MODEGROUP2_CHAR9_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR10_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Auto Brightness Switch\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"1\",\"values\":\"0~1\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR10_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR10_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP2_CHAR11_UUID:
                if(maxLen > MODEGROUP2_CHAR11_LEN)
                {
                    *pLen = MODEGROUP2_CHAR11_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR12_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Brightness Pct\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"100\",\"step\":\"1\",\"unit\":\"%\",\"values\":100}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR12_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR12_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP2_CHAR13_UUID:
                if(maxLen > MODEGROUP2_CHAR13_LEN)
                {
                    *pLen = MODEGROUP2_CHAR13_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR14_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Touch Control\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"1\",\"values\":\"0~1\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP2_CHAR14_LEN)
                        {
                            *pLen = MODEGROUP2_CHAR14_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP2_CHAR15_UUID:
                if(maxLen > MODEGROUP2_CHAR15_LEN)
                {
                    *pLen = MODEGROUP2_CHAR15_LEN;
                }
                else
                {
                    *pLen = maxLen;
                }
                tmos_memcpy(pValue, pAttr->pValue, *pLen);
                break;

            case MODEGROUP2_CHAR16_UUID:
                {
                    char jsonBuf[128];
                    // 按照新配置：{\"name\":\"Touch Slide\",\"format\":\"array\",\"values\":\"0001-0106\"}
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Touch Slide\",\"format\":\"array\",\"values\":\"0001-0106\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        // 如果JSON太长，返回截断版本
                        *pLen = (maxLen < jsonLen) ? maxLen : jsonLen;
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
 * @fn      MODEGROUP2_WriteAttrCB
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
static bStatus_t MODEGROUP2_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method)
{
    bStatus_t status = SUCCESS;
    uint8_t   notifyApp = 0xFF;
    uint16_t dbg_uuid;

    if(pAttr->type.len == ATT_BT_UUID_SIZE)
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[0], pAttr->type.uuid[1]);
    else
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[12], pAttr->type.uuid[13]);
    PRINT("MODEGROUP2 WriteAttrCB: uuid=0x%04X len=%u off=%u method=%u\n",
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
            case MODEGROUP2_CHAR1_UUID:
                //Validate the value - 氛围灯模式选择 (0~3)
                // 0=常亮，1=呼吸，2=拾音/音乐(1)从底部到顶部渐显，3=速度预留
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR1_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                    else if(pValue[0] > 3)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR1_LEN);
                    notifyApp = MODEGROUP2_CHAR1;
                }
                break;

            case MODEGROUP2_CHAR3_UUID:
                //Validate the value - 光效方向 (0~3)
                // 0=底部到顶部，1=顶部到底部，2=中间到两边，3=两边到中间
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR3_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                    else if(pValue[0] > 3)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR3_LEN);
                    notifyApp = MODEGROUP2_CHAR3;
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
            case MODEGROUP2_CHAR1_UUID:
                //Validate the value - 氛围灯模式选择 (0~3)
                // 0=常亮，1=呼吸，2=拾音/音乐(1)从底部到顶部渐显，3=速度预留
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR1_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                    else if(pValue[0] > 3)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR1_LEN);
                    notifyApp = MODEGROUP2_CHAR1;
                }
                break;

            case MODEGROUP2_CHAR3_UUID:
                //Validate the value - 光效方向 (0~3)
                // 0=底部到顶部，1=顶部到底部，2=中间到两边，3=两边到中间
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR3_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                    else if(pValue[0] > 3)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR3_LEN);
                    notifyApp = MODEGROUP2_CHAR3;
                }
                break;

            case MODEGROUP2_CHAR5_UUID:
                //Validate the value - 拾音氛围灯灯效 (0~7)
                // 0=下一个灯效不参与轮询，1=运动，2=浪漫，3=冥想，4=森系，5=奇幻，6=单色，7=渐变色
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR5_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                    else if(pValue[0] > 7)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR5_LEN);
                    notifyApp = MODEGROUP2_CHAR5;
                }
                break;

            case MODEGROUP2_CHAR7_UUID:
                //Validate the value - 颜色调节——颜色选择 (9字节)
                // 前3字节单色值，后6字节分别为 Start color (3B) 和 End color (3B)
                // 格式如 0xFFFFFFAAAAAABBBBBB
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR7_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR7_LEN);
                    notifyApp = MODEGROUP2_CHAR7;
                }
                break;

            case MODEGROUP2_CHAR9_UUID:
                //Validate the value - 自动亮度/手动亮度切换 (0~1)
                // 0=手动亮度，1=自动亮度，默认自动
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR9_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR9_LEN);
                    notifyApp = MODEGROUP2_CHAR9;
                }
                break;

            case MODEGROUP2_CHAR13_UUID:
                //Validate the value - 触摸滑动条点击控制 (0~1)
                // 0=双击功能切换，1=长按打开智慧物联APP设置卡片
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR13_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR13_LEN);
                    notifyApp = MODEGROUP2_CHAR13;
                }
                break;

            case MODEGROUP2_CHAR15_UUID:
                //Validate the value - 触摸滑动条滑动控制 (TV格式)
                // T=00（下滑）V=01~06，T=01（上滑）V=01~06
                // 例如 0001（下滑1格）、0106（上滑6格）
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP2_CHAR15_LEN)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                    }
                    else if(len >= 2)
                    {
                        // 验证方向和格数
                        if(pValue[0] > 1 || pValue[1] < 1 || pValue[1] > 6)
                        {
                            status = ATT_ERR_INVALID_VALUE;
                        }
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                }

                //Write the value
                if(status == SUCCESS)
                {
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP2_CHAR15_LEN);
                    notifyApp = MODEGROUP2_CHAR15;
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
    if((notifyApp != 0xFF) && MODEGROUP2_AppCBs && MODEGROUP2_AppCBs->pfnMODEGROUP2Change)
    {
        MODEGROUP2_AppCBs->pfnMODEGROUP2Change(notifyApp, pValue, len);
    }

    return (status);
}

/*********************************************************************
 * @fn          MODEGROUP2_HandleConnStatusCB
 *
 * @brief       Simple Profile link status change handler function.
 *
 * @param       connHandle - connection handle
 * @param       changeType - type of change
 *
 * @return      none
 */
static void MODEGROUP2_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType)
{
    // Make sure this is not loopback connection
    if(connHandle != LOOPBACK_CONNHANDLE)
    {
        // Reset Client Char Config if connection has dropped
        if((changeType == LINKDB_STATUS_UPDATE_REMOVED) ||
           ((changeType == LINKDB_STATUS_UPDATE_STATEFLAGS) &&
            (!linkDB_Up(connHandle))))
        {
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char1Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char3Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char5Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char7Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char9Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char11Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char13Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char15Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP2Char16Config);
        }
    }
}

/*********************************************************************
*********************************************************************/