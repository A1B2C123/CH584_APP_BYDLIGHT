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
#include "modegroup1_service.h"
#include "mode_control.h"
#include <stdio.h>

/*********************************************************************
 * MACROS
 */

/*********************************************************************
 * CONSTANTS
 */

// Position of MODEGROUP1char1 value in attribute array
#define MODEGROUP1_CHAR1_VALUE_POS    2
#define MODEGROUP1_CHAR5_VALUE_POS    11
#define MODEGROUP1_CHAR7_VALUE_POS    16
#define MODEGROUP1_CHAR9_VALUE_POS    21
#define MODEGROUP1_CHAR11_VALUE_POS    26
#define MODEGROUP1_CHAR13_VALUE_POS    31
#define MODEGROUP1_CHAR15_VALUE_POS   36
#define MODEGROUP1_CHAR17_VALUE_POS   41
#define MODEGROUP1_CHAR19_VALUE_POS   46
#define MODEGROUP1_CHAR20_VALUE_POS   49

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */
// Simple GATT Profile Service UUID: 0x3008
const uint8_t MODEGROUP1ServUUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x08,0x30,0x00,0x00 };

// Characteristic 1 UUID: 0x000D
const uint8_t MODEGROUP1char1UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0D,0x00,0x00,0x00 };

// Characteristic 2 UUID: 0x100D
const uint8_t MODEGROUP1char2UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0d,0x10,0x00,0x00 };

// Characteristic 3 UUID: 0x000E
const uint8_t MODEGROUP1char3UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0E,0x00,0x00,0x00 };

// Characteristic 4 UUID: 0x100E
const uint8_t MODEGROUP1char4UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0E,0x10,0x00,0x00 };

// // Simple GATT Profile Service UUID: 0xFFF0
// const uint8_t MODEGROUP1ServUUID[ATT_UUID_SIZE] = {
//       0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x09,0x30,0x00,0x00 };

// Characteristic 5 UUID: 0x000F
const uint8_t MODEGROUP1char5UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0F,0x00,0x00,0x00 };

// Characteristic 6 UUID: 0x100F
const uint8_t MODEGROUP1char6UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x0F,0x10,0x00,0x00 };

// Characteristic 7 UUID: 0x0010
const uint8_t MODEGROUP1char7UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x10,0x00,0x00,0x00 };

// Characteristic 8 UUID: 0x1010
const uint8_t MODEGROUP1char8UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x10,0x10,0x00,0x00 };

// Characteristic 9 UUID: 0x0011
const uint8_t MODEGROUP1char9UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x11,0x00,0x00,0x00 };

// Characteristic 10 UUID: 0x1011
const uint8_t MODEGROUP1char10UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x11,0x10,0x00,0x00 };

// Characteristic 11 UUID: 0x0012
const uint8_t MODEGROUP1char11UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x12,0x00,0x00,0x00 };

// Characteristic 12 UUID: 0x1012
const uint8_t MODEGROUP1char12UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x12,0x10,0x00,0x00 };

// Characteristic 13 UUID: 0x0013
const uint8_t MODEGROUP1char13UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x13,0x00,0x00,0x00 };

// Characteristic 14 UUID: 0x1013
const uint8_t MODEGROUP1char14UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x13,0x10,0x00,0x00 };

// Characteristic 15 UUID: 0x0014
const uint8_t MODEGROUP1char15UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x14,0x00,0x00,0x00 };

// Characteristic 16 UUID: 0x1014
const uint8_t MODEGROUP1char16UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x14,0x10,0x00,0x00 };

// Characteristic 17 UUID: 0x0015
const uint8_t MODEGROUP1char17UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x15,0x00,0x00,0x00 };

// Characteristic 18 UUID: 0x1015
const uint8_t MODEGROUP1char18UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x15,0x10,0x00,0x00 };

// Characteristic 19 UUID: 0x0016
const uint8_t MODEGROUP1char19UUID[ATT_UUID_SIZE] = {
      0x06,0x1C,0x38,0xFA,0xC1,0x7D,0x74,0x69,0x7D,0xEE,0x7D,0x42,0x16,0x00,0x00,0x00 };

// Characteristic 20 UUID: 0x1016
const uint8_t MODEGROUP1char20UUID[ATT_UUID_SIZE] = {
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

static MODEGROUP1CBs_t *MODEGROUP1_AppCBs = NULL;

/*********************************************************************
 * Profile Attributes - variables
 */

// Simple Profile Service attribute
static const gattAttrType_t MODEGROUP1Service = {ATT_UUID_SIZE, MODEGROUP1ServUUID};

// Simple Profile Characteristic 1 Properties
static uint8_t MODEGROUP1Char1Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char1Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 1 Value - 车机自定义名称 (特性000D)
#if (BYD_AMBIENT_RIGHT_SIDE)
static uint8_t MODEGROUP1Char1[MODEGROUP1_CHAR1_LEN] = "\xe5\x8f\xb3\xe8\xbd\xa6\xe8\xbd\xbd\xe6\xb0\x9b\xe5\x9b\xb4\xe7\x81\xaf"; /* 右车载氛围灯 */
#else
static uint8_t MODEGROUP1Char1[MODEGROUP1_CHAR1_LEN] = "\xe5\xb7\xa6\xe8\xbd\xa6\xe8\xbd\xbd\xe6\xb0\x9b\xe5\x9b\xb4\xe7\x81\xaf"; /* 左车载氛围灯 */
#endif



// Simple Profile Characteristic 2 Properties
static uint8_t MODEGROUP1Char2Props = GATT_PROP_READ;

// Characteristic 2 Value
static uint8_t MODEGROUP1Char2[MODEGROUP1_CHAR2_LEN] = {0};



// Simple Profile Characteristic 3 Properties
static uint8_t MODEGROUP1Char3Props = GATT_PROP_READ;

// Characteristic 3 Value
static uint8_t MODEGROUP1Char3[MODEGROUP1_CHAR3_LEN] = "KLADNI(BLE)";



// Simple Profile Characteristic 4 Properties
static uint8_t MODEGROUP1Char4Props = GATT_PROP_READ;

// Characteristic 4 Value
static uint8_t MODEGROUP1Char4[MODEGROUP1_CHAR4_LEN] = {0};



// Simple Profile Characteristic 5 Properties
static uint8_t MODEGROUP1Char5Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char5Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 5 Value
uint8_t MODEGROUP1Char5[MODEGROUP1_CHAR5_LEN] = {0};

// Simple Profile Characteristic 6 Properties
static uint8_t MODEGROUP1Char6Props = GATT_PROP_READ;

// Characteristic 6 Value
static uint8_t MODEGROUP1Char6[MODEGROUP1_CHAR6_LEN] = {0};



// Simple Profile Characteristic 7 Properties
static uint8_t MODEGROUP1Char7Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char7Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 7 Value
uint8_t MODEGROUP1Char7[MODEGROUP1_CHAR7_LEN] = {0};



// Simple Profile Characteristic 8 Properties
static uint8_t MODEGROUP1Char8Props = GATT_PROP_READ;

// Characteristic 8 Value
static uint8_t MODEGROUP1Char8[MODEGROUP1_CHAR8_LEN] = {0};



// Simple Profile Characteristic 9 Properties
static uint8_t MODEGROUP1Char9Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char9Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 9 Value
uint8_t MODEGROUP1Char9[MODEGROUP1_CHAR9_LEN] = {0};



// Simple Profile Characteristic 10 Properties
static uint8_t MODEGROUP1Char10Props = GATT_PROP_READ;

// Characteristic 10 Value
static uint8_t MODEGROUP1Char10[MODEGROUP1_CHAR10_LEN] = {0};



// Simple Profile Characteristic 11 Properties
static uint8_t MODEGROUP1Char11Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char11Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 11 Value
uint8_t MODEGROUP1Char11[MODEGROUP1_CHAR11_LEN] = "ffffff0000ffffff00";



// Simple Profile Characteristic 12 Properties
static uint8_t MODEGROUP1Char12Props = GATT_PROP_READ;

// Characteristic 12 Value
static uint8_t MODEGROUP1Char12[MODEGROUP1_CHAR12_LEN] = {0};



// Simple Profile Characteristic 13 Properties
static uint8_t MODEGROUP1Char13Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char13Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 13 Value
uint8_t MODEGROUP1Char13[MODEGROUP1_CHAR13_LEN] = {0};



// Simple Profile Characteristic 14 Properties
static uint8_t MODEGROUP1Char14Props = GATT_PROP_READ;

// Characteristic 14 Value
static uint8_t MODEGROUP1Char14[MODEGROUP1_CHAR14_LEN] = {0};



// Simple Profile Characteristic 15 Properties
static uint8_t MODEGROUP1Char15Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char15Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 15 Value
uint8_t MODEGROUP1Char15[MODEGROUP1_CHAR15_LEN] = {65};



// Simple Profile Characteristic 16 Properties
static uint8_t MODEGROUP1Char16Props = GATT_PROP_READ;

// Characteristic 16 Value
static uint8_t MODEGROUP1Char16[MODEGROUP1_CHAR16_LEN] = {0};


// Simple Profile Characteristic 17 Properties
static uint8_t MODEGROUP1Char17Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char17Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 17 Value
uint8_t MODEGROUP1Char17[MODEGROUP1_CHAR17_LEN] = {0};



// Simple Profile Characteristic 18 Properties
static uint8_t MODEGROUP1Char18Props = GATT_PROP_READ;

// Characteristic 18 Value
static uint8_t MODEGROUP1Char18[MODEGROUP1_CHAR18_LEN] = {0};



// Simple Profile Characteristic 19 Properties
static uint8_t MODEGROUP1Char19Props = GATT_PROP_WRITE | GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char19Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 19 Value
uint8_t MODEGROUP1Char19[MODEGROUP1_CHAR19_LEN] = {0};



// Simple Profile Characteristic 20 Properties
static uint8_t MODEGROUP1Char20Props = GATT_PROP_READ | GATT_PROP_NOTIFY;

static gattCharCfg_t MODEGROUP1Char20Config[PERIPHERAL_MAX_CONNECTION];

// Characteristic 4 Value
static uint8_t MODEGROUP1Char20[MODEGROUP1_CHAR20_LEN] = {0};






/*********************************************************************
 * Profile Attributes - Table
 */

static gattAttribute_t MODEGROUP1AttrTbl[] = {
    // Simple Profile Service
    {
        {ATT_BT_UUID_SIZE, primaryServiceUUID}, /* type */
        GATT_PERMIT_READ,                       /* permissions */
        0,                                      /* handle */
        (uint8_t *)&MODEGROUP1Service           /* pValue */
    },

    // Characteristic 1 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char1Props},

    // Characteristic Value 1
    {
        {ATT_UUID_SIZE, MODEGROUP1char1UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP1Char1},

    // Characteristic 1 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char1Config},

    // // Characteristic 1 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char1UserDesp},

    // Characteristic 2 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char2Props},

    // Characteristic Value 2
    {
        {ATT_UUID_SIZE, MODEGROUP1char2UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char2},

    // // Characteristic 2 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char2UserDesp},

    // Characteristic 3 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char3Props},

    // Characteristic Value 3
    {
        {ATT_UUID_SIZE, MODEGROUP1char3UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char3},

    // // Characteristic 3 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char3UserDesp},

    // Characteristic 4 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char4Props},

    // Characteristic Value 4
    {
        {ATT_UUID_SIZE, MODEGROUP1char4UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char4},


    // // Characteristic 4 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char4UserDesp},

    // Characteristic 5 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char5Props},

    // Characteristic Value 5
    {
        {ATT_UUID_SIZE, MODEGROUP1char5UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP1Char5},

    // Characteristic 5 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char5Config},

    // // Characteristic 1 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char1UserDesp},

    // Characteristic 6 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char6Props},

    // Characteristic Value 6
    {
        {ATT_UUID_SIZE, MODEGROUP1char6UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char6},

    // // Characteristic 2 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char2UserDesp},

    // Characteristic 7 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char7Props},

    // Characteristic Value 3
    {
        {ATT_UUID_SIZE, MODEGROUP1char7UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP1Char7},

    // Characteristic 7 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char7Config},

    // // Characteristic 3 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char3UserDesp},

    // Characteristic 8 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char8Props},

    // Characteristic Value 8
    {
        {ATT_UUID_SIZE, MODEGROUP1char8UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char8},


    // // Characteristic 4 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char4UserDesp},

    // Characteristic 9 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char9Props},

    // Characteristic Value 9
    {
        {ATT_UUID_SIZE, MODEGROUP1char9UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP1Char9},

    // Characteristic 9 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char9Config},

    // // Characteristic 5 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char5UserDesp},

    // Characteristic 10 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char10Props},

    // Characteristic Value 10
    {
        {ATT_UUID_SIZE, MODEGROUP1char10UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char10},

    // // Characteristic 6 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char6UserDesp},

    // Characteristic 11 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char11Props},

    // Characteristic Value 11
    {
        {ATT_UUID_SIZE, MODEGROUP1char11UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP1Char11},

    // Characteristic 11 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char11Config},

    // // Characteristic 7 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char7UserDesp},

    // Characteristic 12 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char12Props},

    // Characteristic Value 12
    {
        {ATT_UUID_SIZE, MODEGROUP1char12UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char12},


    // // Characteristic 8 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char8UserDesp},

    // Characteristic 13 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char13Props},

    // Characteristic Value 13
    {
        {ATT_UUID_SIZE, MODEGROUP1char13UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP1Char13},

    // Characteristic 13 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char13Config},

    // // Characteristic 9 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char9UserDesp},

    // Characteristic 14 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char14Props},

    // Characteristic Value 14
    {
        {ATT_UUID_SIZE, MODEGROUP1char14UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char14},

    // // Characteristic 10 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char10UserDesp},

    // Characteristic 15 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char15Props},

    // Characteristic Value 15
    {
        {ATT_UUID_SIZE, MODEGROUP1char15UUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        MODEGROUP1Char15},

    // Characteristic 15 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char15Config},

    // // Characteristic 11 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char11UserDesp},

    // Characteristic 16 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char16Props},

    // Characteristic Value 16
    {
        {ATT_UUID_SIZE, MODEGROUP1char16UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char16},


    // // Characteristic 12 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char12UserDesp},

    // Characteristic 17 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char17Props},

    // Characteristic Value 17
    {
        {ATT_UUID_SIZE, MODEGROUP1char17UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP1Char17},

    // Characteristic 17 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char17Config},

    // // Characteristic 13 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char9UserDesp},

    // Characteristic 18 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char18Props},

    // Characteristic Value 18
    {
        {ATT_UUID_SIZE, MODEGROUP1char18UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char18},

    // // Characteristic 14 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char14UserDesp},

    // Characteristic 19 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char19Props},

    // Characteristic Value 19
    {
        {ATT_UUID_SIZE, MODEGROUP1char19UUID},
        GATT_PERMIT_WRITE | GATT_PERMIT_READ,
        0,
        MODEGROUP1Char19},

    // Characteristic 19 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char19Config},

    // // Characteristic 15 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char15UserDesp},

    // Characteristic 20 Declaration
    {
        {ATT_BT_UUID_SIZE, characterUUID},
        GATT_PERMIT_READ,
        0,
        &MODEGROUP1Char20Props},

    // Characteristic Value 20
    {
        {ATT_UUID_SIZE, MODEGROUP1char20UUID},
        GATT_PERMIT_READ,
        0,
        MODEGROUP1Char20},

    // Characteristic 20 configuration
    {
        {ATT_BT_UUID_SIZE, clientCharCfgUUID},
        GATT_PERMIT_READ | GATT_PERMIT_WRITE,
        0,
        (uint8_t *)MODEGROUP1Char20Config},


    // // Characteristic 16 User Description
    // {
    //     {ATT_BT_UUID_SIZE, charUserDescUUID},
    //     GATT_PERMIT_READ,
    //     0,
    //     MODEGROUP1Char16UserDesp},
};

/*********************************************************************
 * LOCAL FUNCTIONS
 */
static bStatus_t MODEGROUP1_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                          uint8_t *pValue, uint16_t *pLen, uint16_t offset, uint16_t maxLen, uint8_t method);
static bStatus_t MODEGROUP1_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method);

static void MODEGROUP1_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType);

/*********************************************************************
 * PROFILE CALLBACKS
 */
// Simple Profile Service Callbacks
gattServiceCBs_t MODEGROUP1CBs = {
    MODEGROUP1_ReadAttrCB,  // Read callback function pointer
    MODEGROUP1_WriteAttrCB, // Write callback function pointer
    NULL                       // Authorization callback function pointer
};

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      MODEGROUP1_AddService
 *
 * @brief   Initializes the Simple Profile service by registering
 *          GATT attributes with the GATT server.
 *
 * @param   services - services to add. This is a bit map and can
 *                     contain more than one service.
 *
 * @return  Success or Failure
 */
bStatus_t MODEGROUP1_AddService(uint32_t services)
{
    uint8_t status = SUCCESS;

    // Initialize Client Characteristic Configuration attributes

    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char1Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char5Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char7Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char9Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char11Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char13Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char15Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char17Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char19Config);
    GATTServApp_InitCharCfg(INVALID_CONNHANDLE, MODEGROUP1Char20Config);


    // Register with Link DB to receive link status change callback
    linkDB_Register(MODEGROUP1_HandleConnStatusCB);

    if(services & MODEGROUP1_SERVICE)
    {
        // Register GATT attribute list and CBs with GATT Server App
        status = GATTServApp_RegisterService(MODEGROUP1AttrTbl,
                                             GATT_NUM_ATTRS(MODEGROUP1AttrTbl),
                                             GATT_MAX_ENCRYPT_KEY_SIZE,
                                             &MODEGROUP1CBs);
    }

    return (status);
}

/*********************************************************************
 * @fn      MODEGROUP1_RegisterAppCBs
 *
 * @brief   Registers the application callback function. Only call
 *          this function once.
 *
 * @param   callbacks - pointer to application callbacks.
 *
 * @return  SUCCESS or bleAlreadyInRequestedMode
 */
bStatus_t MODEGROUP1_RegisterAppCBs(MODEGROUP1CBs_t *appCallbacks)
{
    if(appCallbacks)
    {
        MODEGROUP1_AppCBs = appCallbacks;

        return (SUCCESS);
    }
    else
    {
        return (bleAlreadyInRequestedMode);
    }
}

/*********************************************************************
 * @fn      MODEGROUP1_SetParameter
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
bStatus_t MODEGROUP1_SetParameter(uint8_t param, uint8_t len, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case MODEGROUP1_CHAR1:
            if(len <= MODEGROUP1_CHAR1_LEN)
            {
                tmos_memset(MODEGROUP1Char1, 0, MODEGROUP1_CHAR1_LEN);
                tmos_memcpy(MODEGROUP1Char1, value, len);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP1_CHAR2:
            if(len == MODEGROUP1_CHAR2_LEN)
            {
                tmos_memcpy(MODEGROUP1Char2, value, MODEGROUP1_CHAR2_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP1_CHAR3:
            if(len == MODEGROUP1_CHAR3_LEN)
            {
                tmos_memcpy(MODEGROUP1Char3, value, MODEGROUP1_CHAR3_LEN);
            }
            else
            {
                ret = bleInvalidRange;
            }
            break;

        case MODEGROUP1_CHAR4:
            if(len == MODEGROUP1_CHAR4_LEN)
            {
                tmos_memcpy(MODEGROUP1Char4, value, MODEGROUP1_CHAR4_LEN);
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
 * @fn      MODEGROUP1_GetParameter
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
bStatus_t MODEGROUP1_GetParameter(uint8_t param, void *value)
{
    bStatus_t ret = SUCCESS;
    switch(param)
    {
        case MODEGROUP1_CHAR1:
            {
                uint16_t strLen = strlen((char *)MODEGROUP1Char1);
                tmos_memcpy(value, MODEGROUP1Char1, strLen);
                break;
            }

        case MODEGROUP1_CHAR2:
            tmos_memcpy(value, MODEGROUP1Char2, MODEGROUP1_CHAR2_LEN);
            break;

        case MODEGROUP1_CHAR3:
            tmos_memcpy(value, MODEGROUP1Char3, MODEGROUP1_CHAR3_LEN);
            break;

        case MODEGROUP1_CHAR4:
            tmos_memcpy(value, MODEGROUP1Char4, MODEGROUP1_CHAR4_LEN);
            break;

        default:
            ret = INVALIDPARAMETER;
            break;
    }

    return (ret);
}

/*********************************************************************
 * @fn          MODEGROUP1_Notify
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
 * @fn          MODEGROUP1_Notify
 *
 * @brief       Send a notification containing a heart rate
 *              measurement.
 *
 * @param       connHandle - connection handle
 * @param       pNoti - pointer to notification structure
 *
 * @return      Success or Failure
 */
bStatus_t MODEGROUP1_Notify_CHAR1(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char1Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR1_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR5(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char5Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR5_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR7(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char5Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR7_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR9(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char9Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR9_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR11(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char11Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR11_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR13(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char13Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR13_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR15(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char15Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR15_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR17(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char17Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR17_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR19(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char19Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR19_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

bStatus_t MODEGROUP1_Notify_CHAR20(uint16_t connHandle, attHandleValueNoti_t *pNoti)
{
    uint16_t value = GATTServApp_ReadCharCfg(connHandle, MODEGROUP1Char20Config);

    // If notifications enabled
    if(value & GATT_CLIENT_CFG_NOTIFY)
    {
        // Set the handle
        pNoti->handle = MODEGROUP1AttrTbl[MODEGROUP1_CHAR20_VALUE_POS].handle;

        // Send the notification
        return GATT_Notification(connHandle, pNoti, FALSE);
    }
    return bleIncorrectMode;
}

/*********************************************************************
 * @fn          MODEGROUP1_ReadAttrCB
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
static bStatus_t MODEGROUP1_ReadAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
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
            case MODEGROUP1_CHAR1_UUID:
                {
                    uint16_t strLen = strlen((char *)pAttr->pValue);
                    if(strLen > maxLen)
                    {
                        strLen = maxLen;
                    }
                    *pLen = strLen;
                    tmos_memcpy(pValue, pAttr->pValue, strLen);
                    break;
                }

            case MODEGROUP1_CHAR2_UUID:
                {
                    char jsonBuf[128];
                    // 简化JSON格式，只保留name和values字段
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"New Name Mode\",\"values\":{\"key\":\"255\"}}");
                    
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

             case MODEGROUP1_CHAR3_UUID:
                {
                     uint16_t strLen = strlen((char *)pAttr->pValue);
                    if(strLen > maxLen)
                    {
                        strLen = maxLen;
                    }
                    *pLen = strLen;
                    tmos_memcpy(pValue, pAttr->pValue, strLen);
                    break;
                }

            case MODEGROUP1_CHAR4_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Default Name Mode\",\"format\":\"string\",\"values\":\"BYD车载氛围灯\"}");
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        // 如果JSON格式化失败，返回截断的JSON而不是原始数据
                        *pLen = (maxLen < sizeof(jsonBuf)) ? maxLen : sizeof(jsonBuf);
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
            case MODEGROUP1_CHAR1_UUID:
                {
                    uint16_t strLen = strlen((char *)pAttr->pValue);
                    if(strLen > maxLen)
                    {
                        strLen = maxLen;
                    }
                    *pLen = strLen;
                    tmos_memcpy(pValue, pAttr->pValue, strLen);
                    break;
                }

            case MODEGROUP1_CHAR2_UUID:
                {
                    char jsonBuf[128];
                    // 按照新配置：{"name":"New Name Mode","format":"string","values":"XXXXXXX"}
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"New Name Mode\",\"format\":\"string\",\"values\":\"%s\"}", MODEGROUP1Char1);
                    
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

             case MODEGROUP1_CHAR3_UUID:
                {
                     uint16_t strLen = strlen((char *)pAttr->pValue);
                    if(strLen > maxLen)
                    {
                        strLen = maxLen;
                    }
                    *pLen = strLen;
                    tmos_memcpy(pValue, pAttr->pValue, strLen);
                    break;
                }

            case MODEGROUP1_CHAR4_UUID:
                {
                    char jsonBuf[128];
                    // 按照新配置：{\"name\":\"Default Name Mode\",\"format\":\"string\",\"values\":\"BYD车载氛围灯\"}
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Default Name Mode\",\"format\":\"string\",\"values\":\"%s\"}",
                        MODEGROUP1Char3);
                       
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

                case MODEGROUP1_CHAR5_UUID:
                {
                    uint16_t expectedLen = 1;
                    uint16_t actualLen = MIN(expectedLen, maxLen);
                    *pLen = actualLen;
                    tmos_memcpy(pValue, pAttr->pValue, actualLen);
                    PRINT("MODEGROUP1 Read CHAR5 len=%u val=0x%02X\n",
                          (unsigned)actualLen, (unsigned)pAttr->pValue[0]);
                    break;
                }

            case MODEGROUP1_CHAR6_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Mode Select\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"%d\"}",MODEGROUP1Char5[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP1_CHAR6_LEN)
                        {
                            *pLen = MODEGROUP1_CHAR6_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP1_CHAR7_UUID:
                {
                    uint16_t expectedLen = 1;
                    uint16_t actualLen = MIN(expectedLen, maxLen);
                    *pLen = actualLen;
                    tmos_memcpy(pValue, pAttr->pValue, actualLen);
                    PRINT("MODEGROUP1 Read CHAR7 len=%u val=0x%02X\n",
                          (unsigned)actualLen, (unsigned)pAttr->pValue[0]);
                    break;
                }

            case MODEGROUP1_CHAR8_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Light Direction\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"3\",\"values\":\"%d\"}",MODEGROUP1Char7[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP1_CHAR8_LEN)
                        {
                            *pLen = MODEGROUP1_CHAR8_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP1_CHAR9_UUID:
            {
                    uint16_t expectedLen = 1;
                    uint16_t actualLen = MIN(expectedLen, maxLen);
                    *pLen = actualLen;
                    tmos_memcpy(pValue, pAttr->pValue, actualLen);
                    PRINT("MODEGROUP1 Read CHAR9 len=%u val=0x%02X\n",
                          (unsigned)actualLen, (unsigned)pAttr->pValue[0]);
                    break;
                
            }
            case MODEGROUP1_CHAR10_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Light Effect\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"7\",\"values\":\"%u\"}",
                        (unsigned)MODEGROUP1Char9[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP1_CHAR10_LEN)
                        {
                            *pLen = MODEGROUP1_CHAR10_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP1_CHAR11_UUID:
             {
                 // Color Pick uses UTF-8/ASCII hex text: RRGGBB + START + END (18 bytes).
                 uint16_t expectedLen = 18;
                 uint16_t actualLen = MIN(expectedLen, maxLen);
                 *pLen = actualLen;
                 tmos_memcpy(pValue, pAttr->pValue, actualLen);
                 PRINT("MODEGROUP1 Read CHAR11 len=%u\n", (unsigned)actualLen);
                 break;
             }

            case MODEGROUP1_CHAR12_UUID:
                {
                    char jsonBuf[128];
                    char colorHex[19];
                    uint16_t n;
                    uint16_t colorLen;

                    /* MODEGROUP1Char11 stores current Color Pick as UTF-8/ASCII hex (18 bytes). */
                    colorLen = 0;
                    for(n = 0; n < 18u && n < MODEGROUP1_CHAR11_LEN; n++)
                    {
                        uint8_t c = MODEGROUP1Char11[n];
                        if(c == 0)
                            break;
                        colorHex[colorLen++] = (char)c;
                    }
                    colorHex[colorLen] = '\0';

                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Color Pick\",\"format\":\"string\",\"values\":\"%s\"}", colorHex);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP1_CHAR12_LEN)
                        {
                            *pLen = MODEGROUP1_CHAR12_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP1_CHAR13_UUID:
                {
                    uint16_t expectedLen = 1;
                    uint16_t actualLen = MIN(expectedLen, maxLen);
                    *pLen = actualLen;
                    tmos_memcpy(pValue, pAttr->pValue, actualLen);
                    PRINT("MODEGROUP1 Read CHAR13 len=%u val=0x%02X\n",
                          (unsigned)actualLen, (unsigned)pAttr->pValue[0]);
                    break;
                }

            case MODEGROUP1_CHAR14_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Auto Brightness Switch\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"1\",\"values\":\"%u\"}",
                        (unsigned)MODEGROUP1Char13[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP1_CHAR14_LEN)
                        {
                            *pLen = MODEGROUP1_CHAR14_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP1_CHAR15_UUID:
                {
                    uint16_t expectedLen = 1;
                    uint16_t actualLen = MIN(expectedLen, maxLen);
                    *pLen = actualLen;
                    tmos_memcpy(pValue, pAttr->pValue, actualLen);
                    PRINT("MODEGROUP1 Read CHAR15 len=%u val=0x%02X\n",
                          (unsigned)actualLen, (unsigned)pAttr->pValue[0]);
                    break;
                }

            case MODEGROUP1_CHAR16_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Brightness Pct\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"100\",\"step\":\"1\",\"unit\":\"%\",\"values\":\"%d\"}",MODEGROUP1Char15[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP1_CHAR16_LEN)
                        {
                            *pLen = MODEGROUP1_CHAR16_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

            case MODEGROUP1_CHAR17_UUID:
                {
                 uint16_t expectedLen = 1;
                 uint16_t actualLen = MIN(expectedLen, maxLen);
                 *pLen = actualLen;
                 tmos_memcpy(pValue, pAttr->pValue, actualLen);
                 break;
                }

            case MODEGROUP1_CHAR18_UUID:
                {
                    char jsonBuf[128];
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Touch Control\",\"format\":\"uint8\",\"min\":\"0\",\"max\":\"1\",\"values\":\"%u\"}",
                        (unsigned)MODEGROUP1Char17[0]);
                    if(jsonLen > 0 && jsonLen <= maxLen)
                    {
                        *pLen = jsonLen;
                        tmos_memcpy(pValue, jsonBuf, *pLen);
                    }
                    else
                    {
                        if(maxLen > MODEGROUP1_CHAR18_LEN)
                        {
                            *pLen = MODEGROUP1_CHAR18_LEN;
                        }
                        else
                        {
                            *pLen = maxLen;
                        }
                        tmos_memcpy(pValue, pAttr->pValue, *pLen);
                    }
                    break;
                }

             case MODEGROUP1_CHAR19_UUID:
                 {
                // TV format (2 bytes): T + V
                uint16_t expectedLen = 2;
                 uint16_t actualLen = MIN(expectedLen, maxLen);
                 *pLen = actualLen;
                 tmos_memcpy(pValue, pAttr->pValue, actualLen);
                 break;
                }

            case MODEGROUP1_CHAR20_UUID:
                {
                    char jsonBuf[128];
                    char slideTv[5];
                    /* Current TV value in fixed 4-hex format, e.g. 0001 / 0106 */
                    (void)snprintf(slideTv, sizeof(slideTv), "%02x%02x",
                                   (unsigned)MODEGROUP1Char19[0],
                                   (unsigned)MODEGROUP1Char19[1]);
                    int jsonLen = snprintf(jsonBuf, sizeof(jsonBuf),
                        "{\"name\":\"Touch Slide\",\"format\":\"array\",\"values\":\"%s\"}",
                        slideTv);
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
 * @fn      MODEGROUP1_WriteAttrCB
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
static bStatus_t MODEGROUP1_WriteAttrCB(uint16_t connHandle, gattAttribute_t *pAttr,
                                           uint8_t *pValue, uint16_t len, uint16_t offset, uint8_t method)
{
    bStatus_t status = SUCCESS;
    uint8_t   notifyApp = 0xFF;
    uint16_t dbg_uuid = 0;
    uint16_t dbg_i;
    const char *cccd_owner = "unknown";

    if(pAttr->type.len == ATT_BT_UUID_SIZE)
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[0], pAttr->type.uuid[1]);
    else
        dbg_uuid = BUILD_UINT16(pAttr->type.uuid[12], pAttr->type.uuid[13]);

    PRINT("MODEGROUP1 WriteAttrCB: conn=0x%04X uuid=0x%04X len=%u off=%u method=%u data:",
          (unsigned)connHandle, (unsigned)dbg_uuid, (unsigned)len, (unsigned)offset, (unsigned)method);
    for(dbg_i = 0; dbg_i < len && dbg_i < 16u; dbg_i++)
        PRINT(" %02X", pValue[dbg_i]);
    PRINT("\n");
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
            case MODEGROUP1_CHAR1_UUID:
                //Validate the value - UTF-8编码字符串，最长72字节
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR1_LEN)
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
                    // 清空原有数据
                    tmos_memset(pAttr->pValue, 0, MODEGROUP1_CHAR1_LEN);
                    // 复制新数据
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    // 修改后须同步广播名称
                    notifyApp = MODEGROUP1_CHAR1;
                }
                break;

            case MODEGROUP1_CHAR3_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR3_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP1_CHAR3_LEN);
                    notifyApp = MODEGROUP1_CHAR3;
                }
                break;

            case GATT_CLIENT_CHAR_CFG_UUID:
                if(pAttr->pValue == (uint8_t *)MODEGROUP1Char1Config) cccd_owner = "CHAR1(000D)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char5Config) cccd_owner = "CHAR5(000F)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char7Config) cccd_owner = "CHAR7(0010)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char9Config) cccd_owner = "CHAR9(0011)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char11Config) cccd_owner = "CHAR11(0012)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char13Config) cccd_owner = "CHAR13(0013)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char15Config) cccd_owner = "CHAR15(0014)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char17Config) cccd_owner = "CHAR17(0015)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char19Config) cccd_owner = "CHAR19(0016)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char20Config) cccd_owner = "CHAR20(1016)";
                status = GATTServApp_ProcessCCCWriteReq(connHandle, pAttr, pValue, len,
                                                        offset, GATT_CLIENT_CFG_NOTIFY);
                PRINT("MODEGROUP1 CCCD write: owner=%s val=%02X %02X status=0x%02X (16bit)\n",
                      cccd_owner,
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
            case MODEGROUP1_CHAR1_UUID:
                //Validate the value - UTF-8编码字符串，最长72字节
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR1_LEN)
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
                    // 清空原有数据
                    tmos_memset(pAttr->pValue, 0, MODEGROUP1_CHAR1_LEN);
                    // 复制新数据
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    // 修改后须同步广播名称
                    notifyApp = MODEGROUP1_CHAR1;
                }
                break;

            case MODEGROUP1_CHAR3_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR3_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP1_CHAR3_LEN);
                    notifyApp = MODEGROUP1_CHAR3;
                }
                break;

            case MODEGROUP1_CHAR5_UUID:
                //Validate the value - UTF-8编码字符串，最长72字节
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR5_LEN)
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
                    // 清空原有数据
                    tmos_memset(pAttr->pValue, 0, MODEGROUP1_CHAR5_LEN);
                    // 复制新数据
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    // 修改后须同步广播名称
                    notifyApp = MODEGROUP1_CHAR5;
                }
                break;

            case MODEGROUP1_CHAR7_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR7_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP1_CHAR7_LEN);
                    notifyApp = MODEGROUP1_CHAR7;
                }
                break;

               case MODEGROUP1_CHAR9_UUID:
                //Validate the value - UTF-8编码字符串，最长72字节
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR9_LEN)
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
                    // 清空原有数据
                    tmos_memset(pAttr->pValue, 0, MODEGROUP1_CHAR9_LEN);
                    // 复制新数据
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    // 修改后须同步广播名称
                    notifyApp = MODEGROUP1_CHAR9;
                }
                break;

            case MODEGROUP1_CHAR11_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR11_LEN)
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
                    tmos_memset(pAttr->pValue, 0, MODEGROUP1_CHAR11_LEN);
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    notifyApp = MODEGROUP1_CHAR11;
                }
                break;

                    case MODEGROUP1_CHAR13_UUID:
                //Validate the value - UTF-8编码字符串，最长72字节
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR13_LEN)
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
                    // 清空原有数据
                    tmos_memset(pAttr->pValue, 0, MODEGROUP1_CHAR13_LEN);
                    // 复制新数据
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    // 修改后须同步广播名称
                    notifyApp = MODEGROUP1_CHAR13;
                }
                break;

            case MODEGROUP1_CHAR15_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len < 1 || len > 3)
                    {
                        status = ATT_ERR_INVALID_VALUE_SIZE;
                        PRINT("MODEGROUP1 Write CHAR15 reject len=%u (expect 1~3)\n", (unsigned)len);
                    }
                }
                else
                {
                    status = ATT_ERR_ATTR_NOT_LONG;
                    PRINT("MODEGROUP1 Write CHAR15 reject offset=%u\n", (unsigned)offset);
                }

                //Write the value
                if(status == SUCCESS)
                {
                    uint8_t brightness = 0;

                    if(len == 1)
                    {
                        brightness = pValue[0];
                    }
                    else
                    {
                        uint16_t i;
                        uint16_t dec = 0;

                        for(i = 0; i < len; i++)
                        {
                            if(pValue[i] < '0' || pValue[i] > '9')
                            {
                                status = ATT_ERR_INVALID_VALUE;
                                PRINT("MODEGROUP1 Write CHAR15 reject non-digit idx=%u val=0x%02X\n",
                                      (unsigned)i, (unsigned)pValue[i]);
                                break;
                            }
                            dec = (uint16_t)(dec * 10u + (uint16_t)(pValue[i] - '0'));
                        }
                        if(status == SUCCESS)
                            brightness = (dec > 255u) ? 255u : (uint8_t)dec;
                    }

                    if(status == SUCCESS)
                    {
                        tmos_memset(pAttr->pValue, 0, MODEGROUP1_CHAR15_LEN);
                        pAttr->pValue[0] = brightness;
                        PRINT("MODEGROUP1 Write CHAR15 ok rawLen=%u stored=0x%02X(%u)\n",
                              (unsigned)len, (unsigned)brightness, (unsigned)brightness);
                        notifyApp = MODEGROUP1_CHAR15;
                    }
                }
                break;

            case MODEGROUP1_CHAR17_UUID:
                //Validate the value - UTF-8编码字符串，最长72字节
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR17_LEN)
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
                    // 清空原有数据
                    tmos_memset(pAttr->pValue, 0, MODEGROUP1_CHAR17_LEN);
                    // 复制新数据
                    tmos_memcpy(pAttr->pValue, pValue, len);
                    // 修改后须同步广播名称
                    notifyApp = MODEGROUP1_CHAR17;
                }
                break;

            case MODEGROUP1_CHAR19_UUID:
                //Validate the value
                // Make sure it's not a blob oper
                if(offset == 0)
                {
                    if(len > MODEGROUP1_CHAR19_LEN)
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
                    tmos_memcpy(pAttr->pValue, pValue, MODEGROUP1_CHAR19_LEN);
                    notifyApp = MODEGROUP1_CHAR19;
                }
                break;


            case GATT_CLIENT_CHAR_CFG_UUID:
                if(pAttr->pValue == (uint8_t *)MODEGROUP1Char1Config) cccd_owner = "CHAR1(000D)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char5Config) cccd_owner = "CHAR5(000F)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char7Config) cccd_owner = "CHAR7(0010)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char9Config) cccd_owner = "CHAR9(0011)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char11Config) cccd_owner = "CHAR11(0012)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char13Config) cccd_owner = "CHAR13(0013)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char15Config) cccd_owner = "CHAR15(0014)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char17Config) cccd_owner = "CHAR17(0015)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char19Config) cccd_owner = "CHAR19(0016)";
                else if(pAttr->pValue == (uint8_t *)MODEGROUP1Char20Config) cccd_owner = "CHAR20(1016)";
                status = GATTServApp_ProcessCCCWriteReq(connHandle, pAttr, pValue, len,
                                                        offset, GATT_CLIENT_CFG_NOTIFY);
                PRINT("MODEGROUP1 CCCD write: owner=%s val=%02X %02X status=0x%02X (128bit)\n",
                      cccd_owner,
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
    PRINT("MODEGROUP1 WriteAttrCB done: uuid=0x%04X status=0x%02X notifyApp=0x%02X\n",
          (unsigned)dbg_uuid, (unsigned)status, (unsigned)notifyApp);
    if((notifyApp != 0xFF) && MODEGROUP1_AppCBs && MODEGROUP1_AppCBs->pfnMODEGROUP1Change)
    {
        MODEGROUP1_AppCBs->pfnMODEGROUP1Change(notifyApp, pValue, len);
    }

    return (status);
}

/*********************************************************************
 * @fn          MODEGROUP1_HandleConnStatusCB
 *
 * @brief       Simple Profile link status change handler function.
 *
 * @param       connHandle - connection handle
 * @param       changeType - type of change
 *
 * @return      none
 */
static void MODEGROUP1_HandleConnStatusCB(uint16_t connHandle, uint8_t changeType)
{
    // Make sure this is not loopback connection
    if(connHandle != LOOPBACK_CONNHANDLE)
    {
        // Reset Client Char Config if connection has dropped
        if((changeType == LINKDB_STATUS_UPDATE_REMOVED) ||
           ((changeType == LINKDB_STATUS_UPDATE_STATEFLAGS) &&
            (!linkDB_Up(connHandle))))
        {

            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char1Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char5Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char7Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char9Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char11Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char13Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char15Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char17Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char19Config);
            GATTServApp_InitCharCfg(connHandle, MODEGROUP1Char20Config);
        }
    }
}

/*********************************************************************
*********************************************************************/