/********************************** (C) COPYRIGHT *******************************
 * File Name          : CONFIG.h
 * Author             : WCH
 * Version            : V1.2
 * Date               : 2022/01/18
 * Description        : 配置说明及默认值，建议在工程配置里的预处理中修改当前值
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
#ifndef __CONFIG_H
#define __CONFIG_H

#define CHIP_ID								ID_CH584

#ifdef CH58xBLE_ROM
#include "CH58xBLE_ROM.h"
#else
#include "CH58xBLE_LIB.h"
#endif

#include "CH58x_common.h"

#ifndef int8
typedef int8_t                  int8;
#endif
#ifndef int16
typedef int16_t                 int16;
#endif
#ifndef BOOL
typedef uint8_t                 BOOL;
#endif
#ifndef s8
typedef int8_t                  s8;
#endif
#ifndef s16
typedef int16_t                 s16;
#endif
#ifndef s32
typedef int32_t                 s32;
#endif
#ifndef u8
typedef uint8_t                 u8;
#endif
#ifndef u16
typedef uint16_t                u16;
#endif
#ifndef u32
typedef uint32_t                u32;
#endif
#ifndef u64
typedef uint64_t                u64;
#endif
#ifndef u8C
typedef const uint8_t           u8C;
#endif

#ifndef u8V
typedef uint8_t volatile        u8V;
#endif
#ifndef u32V
typedef uint32_t volatile       u32V;
#endif

#ifndef uint8
typedef uint8_t                 uint8;
#endif
#ifndef uint16
typedef uint16_t                uint16;
#endif
#ifndef uint32
typedef uint32_t                uint32;
#endif

#define _I2C_BUSY                       0
#define _I2C_OK                         1

#define _FAIL                           0
#define _SUCCESS                        1

typedef  enum{
	Power_On=0,
	Power_Off,
	Power_On_Pair,		
}Power_On_State;

typedef  enum{
	led_flash_500ms_Red=0,
	led_flash_250ms,
	led_flash_500ms_Green,
	led_Bat_Low_Red,	
	led_Bat_Full_Green,
	led_lighting_On,
	led_lighting_Off,	

}LED_DISPLAY_STATE;

//网头灯光亮起   呼吸渐变							红色常亮
//熄灭					 N/A
//呼吸灯渐变		 颜色循环渐变					红色-3s，粉色-3s，蓝色-3s，绿色-3s，黄色-3s，橘红-3s				
//单色跑马灯		 红色
//炫彩跑马灯		 颜色循环渐变					红色-0.5s，粉色-0.5s，蓝色-0.5s，绿色-0.5s，黄色-0.5s，橘红-0.5s				
//爆闪灯				 颜色双闪循环渐变			红色-0.2s(单次)，粉色-0.2s(单次)，蓝色-0.2s(单次)，绿色-0.2s(单次)，黄色-0.2s(单次)，橘红-0.2s(单次)				
typedef  enum{
	RGB_All_Off=0,	
	RGB_Breathe_Red_Display,
	RGB_Breathe_Cycle_Color,
	RGB_Cyclic_Red,	
	RGB_Cycle_All_Color,		
	RGB_Cycle_Fast_All_Color
}RGB_DISPLAY_STATE;

/*********************************************************************
 【MAC】
 BLE_MAC                                    - 是否自定义蓝牙Mac地址 ( 默认:FALSE - 使用芯片Mac地址 )，需要在main.c修改Mac地址定义

 【DCDC】
 DCDC_ENABLE                                - 是否使能DCDC ( 默认:FALSE )

 【SLEEP】
 HAL_SLEEP                                  - 是否开启睡眠功能 ( 默认:FALSE )
 SLEEP_RTC_MIN_TIME                         - 非空闲模式下睡眠的最小时间（单位：一个RTC周期）
 SLEEP_RTC_MAX_TIME                         - 非空闲模式下睡眠的最大时间（单位：一个RTC周期）
 WAKE_UP_RTC_MAX_TIME                       - 等待32M晶振稳定时间（单位：一个RTC周期）
                                                                                                                            根据不同睡眠类型取值可分为： 睡眠模式/下电模式  - 45 (默认)
                                                                                                                                                                                                  暂停模式    - 45
                                                                                                                                                                                                  空闲模式    - 5
 【TEMPERATION】
 TEM_SAMPLE                                 - 是否打开根据温度变化校准的功能，单次校准耗时小于10ms( 默认:TRUE )
 
 【CALIBRATION】
 BLE_CALIBRATION_ENABLE                     - 是否打开定时校准的功能，单次校准耗时小于10ms( 默认:TRUE )
 BLE_CALIBRATION_PERIOD                     - 定时校准的周期，单位ms( 默认:120000 )
 
 【SNV】
 BLE_SNV                                    - 是否开启SNV功能，用于储存绑定信息( 默认:TRUE )
 BLE_SNV_ADDR                               - SNV信息保存地址，使用data flash最后512字节( 默认:0x77E00 )
 BLE_SNV_BLOCK                              - SNV信息保存块大小( 默认:256 )
 BLE_SNV_NUM                                - SNV信息保存数量( 默认:1 )

 【RTC】
 CLK_OSC32K                                 - RTC时钟选择，如包含主机角色必须使用外部32K( 0 外部(32768Hz)，默认:1：内部(32000Hz)，2：内部(32768Hz) )

 【MEMORY】
 BLE_MEMHEAP_SIZE                           - 蓝牙协议栈使用的RAM大小，不小于6K ( 默认:(1024*6) )

 【DATA】
 BLE_BUFF_MAX_LEN                           - 单个连接最大包长度( 默认:27 (ATT_MTU=23)，取值范围[27~516] )
 BLE_BUFF_NUM                               - 控制器缓存的包数量( 默认:5 )
 BLE_TX_NUM_EVENT                           - 单个连接事件最多可以发多少个数据包( 默认:1 )
 BLE_TX_POWER                               - 发射功率( 默认:LL_TX_POWEER_0_DBM (0dBm) )
 
 【MULTICONN】
 PERIPHERAL_MAX_CONNECTION                  - 最多可同时做多少从机角色( 默认:1 )
 CENTRAL_MAX_CONNECTION                     - 最多可同时做多少主机角色( 默认:3 )

 **********************************************************************/

/*********************************************************************
 * 默认配置值
 */
#ifndef BLE_MAC
#define BLE_MAC                             FALSE
#endif
#ifndef DCDC_ENABLE
#define DCDC_ENABLE                         FALSE
#endif
#ifndef HAL_SLEEP
#define HAL_SLEEP                           FALSE
#endif
#ifndef SLEEP_RTC_MIN_TIME                   
#define SLEEP_RTC_MIN_TIME                  US_TO_RTC(1000)
#endif
#ifndef SLEEP_RTC_MAX_TIME                   
#define SLEEP_RTC_MAX_TIME                  (RTC_MAX_COUNT - 1000 * 1000 * 30)
#endif
#ifndef WAKE_UP_RTC_MAX_TIME
#define WAKE_UP_RTC_MAX_TIME                US_TO_RTC(1600)
#endif
#ifndef HAL_KEY
#define HAL_KEY                             BYD_FEATURE_TOUCH_BAR_ENABLE
#endif
#ifndef HAL_LED
#define HAL_LED                             BYD_FEATURE_RGB_ENABLE
#endif
#ifndef TEM_SAMPLE
#define TEM_SAMPLE                          TRUE
#endif
#ifndef BLE_CALIBRATION_ENABLE
#define BLE_CALIBRATION_ENABLE              TRUE
#endif
#ifndef BLE_CALIBRATION_PERIOD
#define BLE_CALIBRATION_PERIOD              120000
#endif
#ifndef BLE_SNV
#define BLE_SNV                             TRUE
#endif
#ifndef BLE_SNV_ADDR
#define BLE_SNV_ADDR                        0x77000-FLASH_ROM_MAX_SIZE
#endif
#ifndef BLE_SNV_BLOCK
#define BLE_SNV_BLOCK                       256
#endif
#ifndef BLE_SNV_NUM
#define BLE_SNV_NUM                         1
#endif
#ifndef CLK_OSC32K
#define CLK_OSC32K                          1   // 该项请勿在此修改，必须在工程配置里的预处理中修改，如包含主机角色必须使用外部32K
#endif
#ifndef BLE_MEMHEAP_SIZE
#define BLE_MEMHEAP_SIZE                    (1024*6)
#endif
#ifndef BLE_BUFF_MAX_LEN
#define BLE_BUFF_MAX_LEN                    512
#endif
#ifndef BLE_BUFF_NUM
#define BLE_BUFF_NUM                        5
#endif
#ifndef BLE_TX_NUM_EVENT
#define BLE_TX_NUM_EVENT                    1
#endif
#ifndef BLE_TX_POWER
#define BLE_TX_POWER                        LL_TX_POWEER_0_DBM
#endif
#ifndef PERIPHERAL_MAX_CONNECTION
#define PERIPHERAL_MAX_CONNECTION           1
#endif
#ifndef CENTRAL_MAX_CONNECTION
#define CENTRAL_MAX_CONNECTION              3
#endif

/* ============================
 * External peripheral switches
 * ============================
 * 0 = disable (safe for blank board)
 * 1 = enable
 */
#ifndef BYD_FEATURE_RGB_ENABLE
#define BYD_FEATURE_RGB_ENABLE              1
#endif

/* RGB LED封装类型选择（单线串行协议）
 * 
 * ⚠️ 重要：以下参数基于规格书实测验证！
 * 
 * 支持的LED类型：
 *   0 = 5050封装四脚幻彩RGB（当前默认，已验证可点亮 ✓）
 *   1 = 4020B封装四脚幻彩RGB（基于5050基准按比例计算 ★新★）
 *
 * 切换方法：修改下面这行的数字即可！
 */
#ifndef BYD_RGB_LED_TYPE
#define BYD_RGB_LED_TYPE                   0    /* ★ 改这里切换RGB封装 ★ */
#endif

/* ============================================================
 * ★★★ 基于规格书的精确时序参数 ★★★
 * 
 * 计算方法：
 *   1. 以5050封装的实测nop数为基准（已验证可点亮）
 *   2. 根据两份规格书的Typical时间按比例推算4020B的nop数
 *   3. 公式: 4020_nop = round(4020时间/5050时间 × 5050_nop)
 * 
 * 5050四脚幻彩RGB规格书 (单位: ns):
 *   T0H=295, T0L=595, T1H=595, T1L=295, Reset≥80μs
 * 
 * 4020B规格书 (单位: μs):
 *   T0H=0.3, T0L=0.9, T1H=0.9, T1L=0.3, Reset=200μs
 * ============================================================ */

#if (BYD_RGB_LED_TYPE == 0)        /* ★ 5050封装四脚幻彩RGB - 已验证 ★ */
 /* 规格: T0H=295ns, T0L=595ns, T1H=595ns, T1L=295ns */
 #define RGB_T1H_NOPS                 28u   /* 595ns ÷ 21.25ns/nop ≈ 28 */
 #define RGB_T1L_NOPS                 16u   /* 295ns ÷ 18.44ns/nop ≈ 16 */
 #define RGB_T0H_NOPS                 10u   /* 295ns ÷ 29.50ns/nop ≈ 10 */
 #define RGB_T0L_NOPS                 18u   /* 595ns ÷ 33.06ns/nop ≈ 18 */
 #define RGB_RESET_US                  80u  /* 规格≥80μs */
 #define RGB_LED_NAME                 "5050-RGB"

#elif (BYD_RGB_LED_TYPE == 1)      /* ★ 4020B封装四脚幻彩RGB - 基于比例计算 ★ */
 /* 规格: T0H=300ns, T0L=900ns, T1H=900ns, T1L=300ns, Reset=200μs */
 /* 
  * 计算过程:
  *   T1H: 900ns ÷ (595ns/28) = 900 ÷ 21.25 = 42.35 → 43 nop
  *   T1L: 300ns ÷ (295ns/16) = 300 ÷ 18.44 = 16.27 → 16 nop
  *   T0H: 300ns ÷ (295ns/10) = 300 ÷ 29.50 = 10.17 → 10 nop
  *   T0L: 900ns ÷ (595ns/18) = 900 ÷ 33.06 = 27.22 → 27 nop
  */
 #define RGB_T1H_NOPS                 43u   /* 高电平1 ~900ns (比5050长51%) */
 #define RGB_T1L_NOPS                 16u   /* 低电平1 ~300ns (基本相同) */
 #define RGB_T0H_NOPS                 10u   /* 高电平0 ~300ns (基本相同) */
 #define RGB_T0L_NOPS                 27u   /* 低电平0 ~900ns (比5050长50%) */
 #define RGB_RESET_US                 200u  /* 复位200μs (比5050长150%!) */
 #define RGB_LED_NAME                 "4020B-RGB"

#else                            /* 默认回退到5050 */
 #define RGB_T1H_NOPS                 28u
 #define RGB_T1L_NOPS                 16u
 #define RGB_T0H_NOPS                 10u
 #define RGB_T0L_NOPS                 18u
 #define RGB_RESET_US                  80u
 #define RGB_LED_NAME                 "5050-RGB(Default)"
#endif

#ifndef BYD_FEATURE_TOUCH_BAR_ENABLE
#define BYD_FEATURE_TOUCH_BAR_ENABLE        1
#endif

#ifndef BYD_FEATURE_MIC_ENABLE
#define BYD_FEATURE_MIC_ENABLE              1
#endif

#ifndef BYD_FEATURE_TEMP_DETECT_ENABLE
#define BYD_FEATURE_TEMP_DETECT_ENABLE      1
#endif

/* BYD pickup ambient light side (broadcast Model ID + Device Information):
 * 0 = left:  Model ID 0x780B73, manufacturer UTF-8 "左拾音氛围灯"
 * 1 = right: Model ID 0x167501, manufacturer UTF-8 "右拾音氛围灯"
 */
#ifndef BYD_AMBIENT_RIGHT_SIDE
#define BYD_AMBIENT_RIGHT_SIDE              0
#endif

/* State2(0x0018) 同步通知开关：
 * 1: 开启连接后(flag=0x00)与参数变化(flag=0x01)主动全量同步通知
 * 0: 关闭主动通知，仅保留写入同步后的响应(flag=0x02)
 */
#ifndef BYD_STATE2_SYNC_NOTIFY_ENABLE
#define BYD_STATE2_SYNC_NOTIFY_ENABLE       1
#endif

/* ============================
 * Port validation test switches
 * ============================
 * Used to gate Step-3 verification logs and optional self-check behaviors.
 * Keep them off in release builds.
 */
#ifndef BYD_TEST_ENABLE
#define BYD_TEST_ENABLE                      0
#endif

/* 触摸事件本地直接控制灯光（测试用）：
 * 1 = 单击切换模式 / 双击切换灯效 / 滑动改亮度 / 长按切换拾音方向
 * 0 = 关闭，触摸事件仅上报车机，不本地控制灯光
 */
#ifndef BYD_TEST_TOUCH_LOCAL_CONTROL
#define BYD_TEST_TOUCH_LOCAL_CONTROL            0
#endif

/* 连接/同步链路（0x0018）详细日志 */
#ifndef BYD_TEST_LOG_STATE2
#define BYD_TEST_LOG_STATE2                  0
#endif

/* GATT 写入/读回相关日志（modegroup1/modestate1/event） */
#ifndef BYD_TEST_LOG_GATT
#define BYD_TEST_LOG_GATT                    0
#endif

/* 触摸事件上报链路日志（event tv / frame） */
#ifndef BYD_TEST_LOG_TOUCH
#define BYD_TEST_LOG_TOUCH                   0
#endif

/* 断电记忆存储读写日志 */
#ifndef BYD_TEST_LOG_PERSIST
#define BYD_TEST_LOG_PERSIST                 0
#endif

/* 宏工具：统一可控打印（不影响正式 PRINT 的其它用途） */
#if (BYD_TEST_ENABLE)
  #define BYD_TLOG_STATE2(...)   do{ if(BYD_TEST_LOG_STATE2)  PRINT(__VA_ARGS__); }while(0)
  #define BYD_TLOG_GATT(...)     do{ if(BYD_TEST_LOG_GATT)    PRINT(__VA_ARGS__); }while(0)
  #define BYD_TLOG_TOUCH(...)    do{ if(BYD_TEST_LOG_TOUCH)   PRINT(__VA_ARGS__); }while(0)
  #define BYD_TLOG_PERSIST(...)  do{ if(BYD_TEST_LOG_PERSIST) PRINT(__VA_ARGS__); }while(0)
#else
  #define BYD_TLOG_STATE2(...)   do{}while(0)
  #define BYD_TLOG_GATT(...)     do{}while(0)
  #define BYD_TLOG_TOUCH(...)    do{}while(0)
  #define BYD_TLOG_PERSIST(...)  do{}while(0)
#endif

/* 触摸安全协议总开关：
 * 0 = 完全禁用加密握手和加密通信，所有帧走明文路径
 * 1 = 启用完整 ECDH/ECDSA/HKDF 握手 + AES-GCM 加密通信
 */
#ifndef BYD_TOUCH_CRYPTO_ENABLE
#define BYD_TOUCH_CRYPTO_ENABLE             1/* 启用完整加密握手 */
#endif

/* 原厂加密库（WCH TinyCrypt + P256_ECDH_RISCV）：
 * 1 = 使用原厂提供的加密库（Enc目录下的TinyCrypt + P256优化实现）
 * 0 = 禁用（保留mbedtls兼容路径）
 */
#ifndef BYD_TOUCH_WCH_CRYPTO_ENABLE
#define BYD_TOUCH_WCH_CRYPTO_ENABLE         1
#endif

/* ECDSA 签名格式选择（协议手册要求 ASN.1 DER 编码）：
 *
 * ⚠️⚠️⚠️ 重要：必须与网关 SDK 的验证逻辑一致！⚠️⚠️⚠️
 *
 * 协议规范 (ble+通用加密部分协议++ v1.0, 第5/22页) 明确要求:
 *   "算法：ASN.1 DER编码"
 *
 * Java 标准 Signature API (SHA256withECDSA) 默认输出 DER 格式。
 * 如果网关使用 Java/C# 标准库验证签名，必须设为 1 (DER)。
 *
 * TinyCrypt uECC_sign() 原始输出 RAW 格式 (64B: R[32] || S[32])。
 * 如果网关也使用 TinyCrypt 或兼容 RAW 的库，可以设为 0。
 *
 * 格式对比:
 *   DER (~70-72B): 30 [len] 02 [R_len] [R] 02 [S_len] [S]
 *   RAW (64B):     R[32 bytes] || S[32 bytes]
 */
#ifndef BYD_TOUCH_ECDSA_DER_FORMAT
#define BYD_TOUCH_ECDSA_DER_FORMAT          1  /* ★ 生产固件必须为 1 (DER) ★ */
#endif

/* mbedTLS-based handshake and key derivation (已废弃，将被移除)：
 * 0 = 禁用mbedtls，使用原厂加密库
 * 1 = enable mbedTLS ECDH/ECDSA/HKDF flow for Event security protocol
 */
#ifndef BYD_TOUCH_MBEDTLS_ENABLE
#define BYD_TOUCH_MBEDTLS_ENABLE            0
#endif

/* 触摸事件上报加密（Event Response1 / 0x00000022） */
#ifndef BYD_TOUCH_EVENT_ENCRYPT_ENABLE
#define BYD_TOUCH_EVENT_ENCRYPT_ENABLE      1
#endif

/* AES加密算法选择：
 * 1 = AES-256-GCM（协议规范要求，认证加密，12B IV + 16B TAG）
 * 0 = AES-128-ECB（旧版，仅调试兼容用）
 */
/* 强制启用 AES-256-GCM（覆盖 MRS 预处理宏） */
#undef  BYD_TOUCH_AES_GCM_ENABLE
#define BYD_TOUCH_AES_GCM_ENABLE            1

/* 握手完成后自动触发3次滑动加密事件，用于验证GCM加密链路。测试完改回0 */
#ifndef BYD_TOUCH_GCM_TEST_TRIGGER
#define BYD_TOUCH_GCM_TEST_TRIGGER          0
#endif

/* 明文上报模式：1=裸TV字节直发（无帧头/CRC/尾），0=标准A9CE31帧封装 */
#ifndef BYD_TOUCH_PLAINTEXT_RAW
#define BYD_TOUCH_PLAINTEXT_RAW             0
#endif

/* 握手完成前是否强制明文上报：
 * 1: 只有收到 AUTH_RESULT 成功后才加密
 * 0: 只要加密开关打开就直接加密
 */
#ifndef BYD_TOUCH_EVENT_REQUIRE_AUTH
#define BYD_TOUCH_EVENT_REQUIRE_AUTH        1
#endif

/* OTA升级完成后的重启模式：
 * 0 = 旧模式: verify OK后等2s自动重启(车机可能收不到REPORT导致补发失败)
 * 1 = 新模式: verify OK后等待车机发0x13 REPORT命令才重启(不回复REPORT)
 *            等待期间仍可正常回复0x12 DATA重传帧的ACK
 */
#ifndef BYD_OTA_REPORT_TRIGGER_REBOOT
#define BYD_OTA_REPORT_TRIGGER_REBOOT       1
#endif

/* 调试会话密钥（32B，AES-256-GCM）。
 *
 * ⚠️⚠️⚠️ 生产环境安全警告 ⚠️⚠️⚠️
 *
 * 【生产模式】（当前配置 - 安全）
 *   此值必须为全零 (0x00*32)。
 *   实际加密密钥 k_enc 由 ECDH+HKDF 握手动态派生，
 *   在握手成功后写入 g_touchEncKey[]。
 *
 * 【开发/测试模式】（不安全，仅限调试）
 *   如需使用固定测试密钥，请取消下方注释并修改值。
 *   警告：使用硬编码密钥会导致所有设备共享同一密钥！
 */
#ifndef BYD_TOUCH_EVENT_AES256_KEY
#define BYD_TOUCH_EVENT_AES256_KEY          \
{                                           \
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,\
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,\
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,\
    0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00 \
}
/* [开发用] 测试密钥（取消注释以启用，生产固件严禁使用！）:
#define BYD_TOUCH_EVENT_AES256_KEY          \
{                                           \
    0x00,0x11,0x22,0x33,0x44,0x55,0x66,0x77,\
    0x88,0x99,0xAA,0xBB,0xCC,0xDD,0xEE,0xFF,\
    0x10,0x21,0x32,0x43,0x54,0x65,0x76,0x87,\
    0x98,0xA9,0xBA,0xCB,0xDC,0xED,0xFE,0x0F \
}
*/
#endif

/* 生产固件密钥存在模式：
 *
 * ⚠️⚠️⚠️ 生产环境必须设为 0 ⚠️⚠️⚠️
 *
 * 0 = 【生产模式】密钥在首次握手时由 ECDH+HKDF 动态派生（安全）
 *     - 每次连接生成唯一会话密钥
 *     - 具备前向安全性(PFS)
 *     - 所有设备不共享相同密钥
 *
 * 1 = 【测试模式】使用编译时硬编码密钥 BYD_TOUCH_EVENT_AES256_KEY（不安全）
 *     - 所有设备共享同一固定密钥
 *     - 无前向安全性
 *     - 仅限开发调试使用！
 */
#ifndef BYD_TOUCH_CRYPTO_USE_HARDCODED_KEY
#define BYD_TOUCH_CRYPTO_USE_HARDCODED_KEY   0  /* ★ 生产固件必须为 0 ★ */
#endif

/* Event security capability suite (fixed by protocol examples). */
#ifndef BYD_TOUCH_CRYPTO_SUITE
#define BYD_TOUCH_CRYPTO_SUITE              0x01u
#endif

/* [已废弃] 自动触发加密握手测试（无车机环境用手机App测试）
 * 原功能: 连接建立后自动触发一次测试握手
 * 当前状态: 此宏已不再使用，相关逻辑已移除
 * 保留此定义仅为向后兼容，实际无效
 * 如需测试握手，请使用 touch_trigger_test_handshake() 手动触发 */
#ifndef BYD_TOUCH_CRYPTO_TEST_AUTO_TRIGGER
#define BYD_TOUCH_CRYPTO_TEST_AUTO_TRIGGER   0  /* 已禁用 - 功能已移除 */
#endif

/* 开机加密自测（AES-256-GCM + ECDSA sign+verify）：
 * 1 = 开机时运行自测，验证加密库功能正常
 * 0 = 跳过自测（节省 ~32 秒启动时间）
 * 注意：关闭后无法在启动日志中确认加密库是否正常工作 */
#ifndef BYD_TOUCH_CRYPTO_SELFTEST_ENABLE
#define BYD_TOUCH_CRYPTO_SELFTEST_ENABLE     0
#endif

/* Device identity fields used in DEV_AUTH_RESP (0x2002).
 * 生产要求：SN 应为设备唯一标识，建议使用芯片序列号或 BLE MAC 地址。
 * 当前为测试用固定 SN，正式生产必须替换为运行时唯一值。 */
#ifndef BYD_TOUCH_DEV_SN
#define BYD_TOUCH_DEV_SN                    "CH584-DEV-0001"
#endif

/* Device long-term identity private key (P-256) for DEV_AUTH_RESP signature.
 *
 * ⚠️⚠️⚠️ 致命安全警告 ⚠️⚠️⚠️
 *
 * 【当前值】NIST P-256 标准测试向量（公开已知，仅用于开发验证）
 *   d = C49F53960F52D0C2B8E929A8D4F7F54E9F95D79A0AFEB34E82BF27B0F8E6EB9
 *
 * ⚠️ 此密钥已在公开文档中发布，任何人都可推导对应公钥并伪造签名！
 *
 * 【生产环境要求】
 *   ✅ 必须使用安全烧录方式注入唯一私钥：
 *     - 方案A: JTAG-lock + eFuse/OTP 一次性编程
 *     - 方案B: 安全启动 + 加密Flash分区
 *     - 方案C: 生产线烧录工具动态写入（不编译进固件）
 *
 *   ❌ 绝对禁止：
 *     - 将真实私钥硬编码在源码中
 *     - 在版本控制系统中提交私钥
 *     - 多个设备共享同一私钥
 *
 *   ✅ 出厂前必须完成：
 *     - 将对应公钥(PUB_DEV)注册到网关后端系统
 *     - 建立设备SN与公钥的绑定关系
 *     - 测试签名验证流程
 */
#ifndef BYD_TOUCH_DEV_LTSK_D
#define BYD_TOUCH_DEV_LTSK_D                \
{                                           \
    0xC4,0x9F,0x53,0x96,0x0F,0x52,0xD0,0xC2,\
    0xB8,0xE9,0x29,0xA8,0xD4,0xF7,0xF5,0x4E,\
    0x9F,0x95,0xD7,0x9A,0x0A,0xFE,0xB3,0x4E,\
    0x82,0xBF,0x27,0xB0,0xF8,0xE6,0xEB,0x99 \
}
/* ★★★ 生产固件部署前必须替换为真实设备唯一私钥！★★★ */
#endif

/* 麦克风拾音灵敏度（软件增益）：
 * average = baseline + (average - baseline) * gain
 * 默认 30
 * 建议范围：1~100
 */
#ifndef BYD_MIC_EFFECT_GAIN
#define BYD_MIC_EFFECT_GAIN                 100
#endif

/* 拾音平滑系数（EMA，百分比）：
 * smooth = smooth*(100-alpha) + raw*alpha
 * 默认 25：响应和稳定性平衡；越大越跟手，越小越平稳
 */
#ifndef BYD_MIC_SMOOTH_ALPHA_PCT
#define BYD_MIC_SMOOTH_ALPHA_PCT            60
#endif

/* 拾音攻击/释放步进（档位 0..36）：
 * 攻击（上升）建议大于释放（下降），获得“上升快，回落慢”的观感
 */
#ifndef BYD_MIC_ATTACK_STEP
#define BYD_MIC_ATTACK_STEP                 4
#endif
#ifndef BYD_MIC_RELEASE_STEP
#define BYD_MIC_RELEASE_STEP                1
#endif

/* 拾音调试日志开关：
 * 1 = 打印 raw/smooth/target/index
 * 0 = 关闭
 */
#ifndef BYD_MIC_DEBUG_LOG_ENABLE
#define BYD_MIC_DEBUG_LOG_ENABLE            0
#endif
#ifndef BYD_MIC_DEBUG_LOG_DIV
#define BYD_MIC_DEBUG_LOG_DIV               20
#endif

/* DET 温度保护（依据原理图标注点）：
 * 参考值：75C -> 1.47K, -30C -> 175.8K
 * 当温度高于上限或低于下限时触发关机动作。
 */
#ifndef BYD_TEMP_PROTECT_ENABLE
#define BYD_TEMP_PROTECT_ENABLE             BYD_FEATURE_TEMP_DETECT_ENABLE
#endif
#ifndef BYD_TEMP_PROTECT_SHUTDOWN_ENABLE
#define BYD_TEMP_PROTECT_SHUTDOWN_ENABLE    1
#endif
#ifndef BYD_TEMP_PULLUP_RES_OHM
#define BYD_TEMP_PULLUP_RES_OHM             51000u
#endif
#ifndef BYD_TEMP_HOT_RES_OHM
#define BYD_TEMP_HOT_RES_OHM                1470u
#endif
#ifndef BYD_TEMP_COLD_RES_OHM
#define BYD_TEMP_COLD_RES_OHM               175800u
#endif
/* 10ms LED轮询下，10=100ms检测一次 */
#ifndef BYD_TEMP_PROTECT_SAMPLE_DIV
#define BYD_TEMP_PROTECT_SAMPLE_DIV         10u
#endif
#ifndef BYD_TEMP_PROTECT_DEBOUNCE_CNT
#define BYD_TEMP_PROTECT_DEBOUNCE_CNT       3u
#endif
#ifndef BYD_TEMP_PROTECT_LOG_ENABLE
#define BYD_TEMP_PROTECT_LOG_ENABLE         0
#endif

/* 呼吸模式亮度增强系数（百分比）：
 * 100 = 不增强（按基础亮度）
 * 120 = 提亮 20%
 * 建议范围：100~160
 */
#ifndef BYD_BREATH_BRIGHTNESS_BOOST_PCT
#define BYD_BREATH_BRIGHTNESS_BOOST_PCT     120
#endif

/* 氛围灯状态断电记忆：
 * 1 = 开启（参数变更后写入 DataFlash，上电恢复）
 * 0 = 关闭
 */
#ifndef BYD_STATE_PERSIST_ENABLE
#define BYD_STATE_PERSIST_ENABLE             1
#endif

/* 氛围灯状态保存地址（DataFlash页地址，需4K对齐且避开其它存储区） */
#ifndef BYD_STATE_STORE_ADDR
#define BYD_STATE_STORE_ADDR                 (BLE_SNV_ADDR - EEPROM_PAGE_SIZE)
#endif

extern uint32_t MEM_BUF[BLE_MEMHEAP_SIZE / 4];
extern const uint8_t MacAddr[6];

#endif

