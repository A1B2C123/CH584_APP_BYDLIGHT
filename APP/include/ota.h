/********************************** (C) COPYRIGHT *******************************
 * File Name          : ota.h
 * Author             : WCH
 * Version            : V1.10
 * Date               : 2018/12/14
 * Description        : oad??????????
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
#ifndef __OTA_H
#define __OTA_H

/* ------------------------------------------------------------------------------------------------
 *                                             OTA FLASH
 * ------------------------------------------------------------------------------------------------
 */

/* CH584 BYD layout:
 * IAP/Boot(16K) | imageA(APP,120K) | imageB(OTA,120K) | BLELIB/ROM(192K)
 */

/* FLASH???? */
#define FLASH_BLOCK_SIZE       EEPROM_BLOCK_SIZE
#define IMAGE_SIZE             (120 * 1024)

/* imageA???? */
#define IMAGE_A_FLAG           0x01
#define IMAGE_A_START_ADD      (16 * 1024)
#define IMAGE_A_SIZE           IMAGE_SIZE


/* imageB???? */
#define IMAGE_B_FLAG           0x02
#define IMAGE_B_START_ADD      (IMAGE_A_START_ADD + IMAGE_SIZE)
#define IMAGE_B_SIZE           IMAGE_SIZE

#define IMAGE_IAP_FLAG         0x03
#define IMAGE_IAP_START_ADD    (0 * 1024)
#define IMAGE_IAP_SIZE         (16 * 1024)

/* BLE库/ROM区（由图形化配置 LIB_FLASH_BASE_ADDRESSS 决定） */
#define IMAGE_ROM_START_ADD    LIB_FLASH_BASE_ADDRESSS
#define IMAGE_ROM_SIZE         (FLASH_ROM_MAX_SIZE - IMAGE_ROM_START_ADD)

/* IAP下载命令定义 */
/* ?????IAP?????????? */
#define CMD_IAP_PROM           0x80               // IAP???????
#define CMD_IAP_ERASE          0x81               // IAP????????
#define CMD_IAP_VERIFY         0x82               // IAP��??????
#define CMD_IAP_END            0x83               // IAP???????
#define CMD_IAP_INFO           0x84               // IAP????��???

/* ???????????? */
#define IAP_LEN                247

/* ?????DataFlash??????????????????��?? */
#define OTA_DATAFLASH_ADD      0x00076000 - FLASH_ROM_MAX_SIZE

/* Compile-time guards: keep OTA flag page isolated. */
#if (OTA_DATAFLASH_ADD == BLE_SNV_ADDR)
#error "OTA_DATAFLASH_ADD conflicts with BLE_SNV_ADDR page"
#endif
#ifdef BYD_STATE_STORE_ADDR
#if (OTA_DATAFLASH_ADD == BYD_STATE_STORE_ADDR)
#error "OTA_DATAFLASH_ADD conflicts with BYD_STATE_STORE_ADDR page"
#endif
#endif

/* �����DataFlash���OTA��Ϣ */
typedef struct
{
    unsigned char ImageFlag; //?????????image???
    unsigned char Revd[3];
} OTADataFlashInfo_t;

/* OTA IAP??��?�E?? */
/* ??????4????? */
typedef union
{
    struct
    {
        unsigned char cmd;          /* ?????? 0x81 */
        unsigned char len;          /* ??????????? */
        unsigned char addr[2];      /* ??????? */
        unsigned char block_num[2]; /* ???????? */

    } erase; /* ???????? */
    struct
    {
        unsigned char cmd;       /* ?????? 0x83 */
        unsigned char len;       /* ??????????? */
        unsigned char status[2]; /* ????????????? */
    } end;                       /* ???????? */
    struct
    {
        unsigned char cmd;              /* ?????? 0x82 */
        unsigned char len;              /* ??????????? */
        unsigned char addr[2];          /* ��???? */
        unsigned char buf[IAP_LEN - 4]; /* ��?????? */
    } verify;                           /* ��?????? */
    struct
    {
        unsigned char cmd;              /* ?????? 0x80 */
        unsigned char len;              /* ??????????? */
        unsigned char addr[2];          /* ??? */
        unsigned char buf[IAP_LEN - 4]; /* ???????? */
    } program;                          /* ??????? */
    struct
    {
        unsigned char cmd;              /* ?????? 0x84 */
        unsigned char len;              /* ??????????? */
        unsigned char buf[IAP_LEN - 2]; /* ???????? */
    } info;                             /* ??????? */
    struct
    {
        unsigned char buf[IAP_LEN]; /* ?????????*/
    } other;
} OTA_IAP_CMD_t;

/* ????????Image */
extern unsigned char CurrImageFlag;

#endif
