/********************************** (C) COPYRIGHT *******************************
 * File Name          : CONFIG.h
 * Author             : WCH
 * Hook test line
 * Version            : V1.2
 * Date               : 2022/01/18
 * Description        : BYD 氛围灯配置文件（BLE参数、RGB时序、加密协议、触摸、音频、温度保护）
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
#ifndef __CONFIG_H
#define __CONFIG_H



#define CHIP_ID								ID_CH584  /* 目标芯片型号，与CH585SFR.h寄存器定义兼容 */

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
#define BLE_MEMHEAP_SIZE                    (1024*15)
#endif
#ifndef BLE_BUFF_MAX_LEN
#define BLE_BUFF_MAX_LEN                    512
#endif
#ifndef BLE_BUFF_NUM
#define BLE_BUFF_NUM                        16
#endif
#ifndef BLE_TX_NUM_EVENT
#define BLE_TX_NUM_EVENT                    10
#endif
#ifndef BLE_TX_POWER
#define BLE_TX_POWER                        LL_TX_POWEER_4_DBM
#endif
#ifndef PERIPHERAL_MAX_CONNECTION
#define PERIPHERAL_MAX_CONNECTION           1
#endif
#ifndef CENTRAL_MAX_CONNECTION
#define CENTRAL_MAX_CONNECTION              3
#endif



/* 固件版本号（唯一修改点，BLE Device Info + OTA 均从此处读取） */
#ifndef BYD_FIRMWARE_VERSION
#define BYD_FIRMWARE_VERSION                "1.8.1.20260729"
#endif

/* BYD pickup ambient light side (broadcast Model ID + Device Information):
 * 0 = left:  Model ID 0x780B73, manufacturer UTF-8 "左拾音氛围灯"
 * 1 = right: Model ID 0x167501, manufacturer UTF-8 "右拾音氛围灯"
 */
#ifndef BYD_AMBIENT_RIGHT_SIDE
#define BYD_AMBIENT_RIGHT_SIDE              1
#endif

/* 单色循环测试模式（测试用）：
 * 1 = 开启，上电后锁定在 7 色循环（红→绿→蓝→黄→青→紫→白），每秒切换
 * 0 = 关闭（默认）
 */
#ifndef BYD_TEST_COLOR_CYCLE_ENABLE
#define BYD_TEST_COLOR_CYCLE_ENABLE             0
#endif

/* SN 持久化存储：DataFlash 存储设备 SN，支持 BLE 三命令写入/锁定/查询。
 * 1 = 启用（生产固件），0 = 禁用（使用编译宏 BYD_TOUCH_DEV_SN 作为 SN）。
 * 禁用时 Event Service CHAR5 仍存在但只读，不影响 GATT handle 布局。 */
#ifndef BYD_SN_STORE_ENABLE
#define BYD_SN_STORE_ENABLE                 1
#endif


/* DUT/DTM 模式：RF Direct Test Mode 入口控制
 * 上电时检测 PB12(RXD1) 是否被治具短接到 GND。
 * 1 = 启用 DUT 检测（量产/认证固件）
 * 0 = 禁用（普通测试固件，跳过 PB12 检测直接启动 APP） */
#ifndef BYD_DUT_MODE_ENABLE
#define BYD_DUT_MODE_ENABLE                 1
#endif
#ifndef BYD_DUT_ENTER_PIN
#define BYD_DUT_ENTER_PIN                   GPIO_Pin_12
#endif
#ifndef BYD_DUT_ENTER_PORT_READ
#define BYD_DUT_ENTER_PORT_READ             GPIOB_ReadPortPin
#endif
#ifndef BYD_DUT_ENTER_SAMPLE_CNT
#define BYD_DUT_ENTER_SAMPLE_CNT            10u
#endif
#ifndef BYD_DUT_ENTER_SAMPLE_MS
#define BYD_DUT_ENTER_SAMPLE_MS             5u
#endif
#ifndef BYD_DUT_ENTER_BOOT_DELAY_MS
#define BYD_DUT_ENTER_BOOT_DELAY_MS         30u
#endif

/* DUT 模式 RGB 阶段提示。仅在 PB12 触发的 DUT 模式运行，
 * 不向 UART/HCI 通道输出任何额外数据。 */
#ifndef BYD_DUT_RGB_HINT_ENABLE
#define BYD_DUT_RGB_HINT_ENABLE             1
#endif
#ifndef BYD_DUT_RGB_BLINK_INTERVAL_MS
#define BYD_DUT_RGB_BLINK_INTERVAL_MS       500u
#endif

/* OTA 回滚测试开关（默认关闭，不影响正式功能）
 * OTA_ROLLBACK_TEST_ENABLE:
 *   0 = 关闭
 *   1 = 开启；仅在 bootable=1 且 successful=0 的试运行窗口内生效
 * OTA_ROLLBACK_TEST_TARGET:
 *   0 = 当前试运行分区都可触发
 *   1 = 仅 A 分区触发
 *   2 = 仅 B 分区触发
 * OTA_ROLLBACK_TEST_DELAY_MS:
 *   触发强制复位前的延时，必须小于 5000ms 健康确认窗口
 */
#ifndef OTA_ROLLBACK_TEST_ENABLE
#define OTA_ROLLBACK_TEST_ENABLE              0
#endif
#ifndef OTA_ROLLBACK_TEST_TARGET
#define OTA_ROLLBACK_TEST_TARGET              0
#endif
#ifndef OTA_ROLLBACK_TEST_DELAY_MS
#define OTA_ROLLBACK_TEST_DELAY_MS            1200
#endif


#ifndef BYD_TEMP_PROTECT_SHUTDOWN_ENABLE
#define BYD_TEMP_PROTECT_SHUTDOWN_ENABLE    1     //1关闭       是否开启温度保护
#endif



/* 温度 ADC 值 BLE Notify 上报（测试用，恒温箱调试时打开）
 * 通过 ModeGroup1 CHAR20 (UUID: 0x1016) notify 上报 ADC 原始值（2字节小端）
 * 车机模拟器需订阅 0x1016 的 CCCD 才能收到 */
#ifndef BYD_TEMP_ADC_NOTIFY_ENABLE
#define BYD_TEMP_ADC_NOTIFY_ENABLE          0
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

/* RGB LED 灯珠数量选择
 *
 * 支持的灯珠数量：
 *   25 = 原始25灯珠配置（默认，单中心点）
 *   24 = 新版24灯珠配置（双中心点：11和12）
 *
 * 切换方法：修改下面这行的数字即可！
 */
#ifndef BYD_RGB_LED_COUNT
#define BYD_RGB_LED_COUNT                   24    /* ★ 改这里切换灯珠数量 ★ */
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

/*===========================================================================
 * 竞速模式灯效参数 (MODE_SPEED) — 中心扩散脉冲
 * 效果：紫色从中间向两边扩散 → 满后蓝色反向扩散 → 循环
 * flicker_freq=0~3 对应 4 档速率
 * 实际步进时间 = tick × HAL_LED_POLLING_VALUE (ms)
 *===========================================================================*/
#ifndef SPEED_PULSE_TICK_F0
#define SPEED_PULSE_TICK_F0             4u    /* flicker_freq=0: 最慢档 */
#endif
#ifndef SPEED_PULSE_TICK_F1
#define SPEED_PULSE_TICK_F1             3u    /* flicker_freq=1 */
#endif
#ifndef SPEED_PULSE_TICK_F2
#define SPEED_PULSE_TICK_F2             2u    /* flicker_freq=2 */
#endif
#ifndef SPEED_PULSE_TICK_F3
#define SPEED_PULSE_TICK_F3             1u    /* flicker_freq=3: 最快档 */
#endif
#ifndef SPEED_PULSE_BG_R
#define SPEED_PULSE_BG_R                0x24u /* 底色 R（蓝色 #2473D7） */
#endif
#ifndef SPEED_PULSE_BG_G
#define SPEED_PULSE_BG_G                0x73u /* 底色 G */
#endif
#ifndef SPEED_PULSE_BG_B
#define SPEED_PULSE_BG_B                0xD7u /* 底色 B */
#endif
#ifndef SPEED_PULSE_R
#define SPEED_PULSE_R                   0x7Cu /* 脉冲色 R（紫色 #7C18D9） */
#endif
#ifndef SPEED_PULSE_G
#define SPEED_PULSE_G                   0x18u /* 脉冲色 G */
#endif
#ifndef SPEED_PULSE_B
#define SPEED_PULSE_B                   0xD9u /* 脉冲色 B */
#endif
#ifndef SPEED_PULSE_TRANS_LEN
#define SPEED_PULSE_TRANS_LEN           3u    /* 紫蓝交界过渡区长度（灯珠数），越大边界越柔和 */
#endif
#ifndef SPEED_PULSE_SUBPIXEL_SHIFT
#define SPEED_PULSE_SUBPIXEL_SHIFT      7     /* 亚像素精度位数：4=16级(丝滑), 3=8级(流畅), 2=4级(略卡), 1=2级(卡顿) */
#endif


#ifndef BYD_FEATURE_TOUCH_BAR_ENABLE
#define BYD_FEATURE_TOUCH_BAR_ENABLE        1
#endif

/* 使能麦克风拾音功能：1=开启拾音模式 0=关闭 */
#ifndef BYD_FEATURE_MIC_ENABLE
#define BYD_FEATURE_MIC_ENABLE              1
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
 * 0 = 禁用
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


/* 触摸事件上报加密（Event Response1 / 0x00000022） */
#ifndef BYD_TOUCH_EVENT_ENCRYPT_ENABLE
#define BYD_TOUCH_EVENT_ENCRYPT_ENABLE      1
#endif

/* AES-256-GCM 加密（协议规范要求，认证加密，12B IV + 16B TAG）
 * 已强制启用，#undef 覆盖 MRS 预处理宏，不可关闭。 */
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

/* Event security capability suite (fixed by protocol examples). */
#ifndef BYD_TOUCH_CRYPTO_SUITE
#define BYD_TOUCH_CRYPTO_SUITE              0x01u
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

/* 【已废弃】Device long-term identity private key (P-256)。
 *
 * 当前协议 v1.0 已确认：
 *   - 签名使用临时私钥 (dev_eph_priv)，不使用长期私钥
 *   - PUB_DEV (长期公钥) 已废弃不发送，车机侧不校验
 *   - 本宏及 g_touchDevLtskD 仅用于启动时公钥推导（冗余），不影响握手安全性
 *
 * 保留此定义仅为向后兼容，后续版本可安全移除。
 */
#ifndef BYD_TOUCH_DEV_LTSK_D
#define BYD_TOUCH_DEV_LTSK_D                \
{                                           \
    0xC4,0x9F,0x53,0x96,0x0F,0x52,0xD0,0xC2,\
    0xB8,0xE9,0x29,0xA8,0xD4,0xF7,0xF5,0x4E,\
    0x9F,0x95,0xD7,0x9A,0x0A,0xFE,0xB3,0x4E,\
    0x82,0xBF,0x27,0xB0,0xF8,0xE6,0xEB,0x99 \
}
#endif

/* 麦克风拾音灵敏度（软件增益）：
 * average = baseline + (average - baseline) * gain
 * 默认 100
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
#define BYD_MIC_ATTACK_STEP                 14
#endif
#ifndef BYD_MIC_RELEASE_STEP
#define BYD_MIC_RELEASE_STEP                7
#endif

/* 拾音节拍检测参数（基于 FastLED BeatDetector 算法） */
#ifndef BYD_MIC_BEAT_EMA_ALPHA_PCT
#define BYD_MIC_BEAT_EMA_ALPHA_PCT          6     /* 慢速 EMA alpha（%），越小越稳定 */
#endif
#ifndef BYD_MIC_BEAT_THRESHOLD_RATIO
#define BYD_MIC_BEAT_THRESHOLD_RATIO        150   /* 节拍阈值 = 背景 × ratio / 100（150 = 1.5x） */
#endif
#ifndef BYD_MIC_BEAT_COOLDOWN_FRAMES
#define BYD_MIC_BEAT_COOLDOWN_FRAMES        5     /* 节拍冷却帧数（×60ms = 300ms） */
#endif
#ifndef BYD_MIC_BEAT_DECAY_STEP
#define BYD_MIC_BEAT_DECAY_STEP             30    /* 闪烁衰减步进（255/30 ≈ 8帧 ≈ 480ms） */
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

/* 拾音底噪保护带（自适应阈值）：
 * 底噪估计器在 raw < noise_floor + GUARD_BAND 时缓慢上升，
 * 防止音乐信号污染底噪估计。
 * 建议范围：20~100
 */
#ifndef BYD_MIC_NOISE_GUARD_BAND
#define BYD_MIC_NOISE_GUARD_BAND            50u
#endif

/* 拾音最小动态范围（自适应阈值）：
 * dynamic_max = ADC_MAX - noise_floor，若小于该值则钳位，
 * 防止底噪估计过高时归一化除零或过度放大。
 * 建议范围：200~800
 */
#ifndef BYD_MIC_MIN_DYNAMIC_RANGE
#define BYD_MIC_MIN_DYNAMIC_RANGE           500u
#endif

/* DET 温度保护（依据原理图标注点）：
 * 电路：VCC(3V) → R_pullup(51K) → ADC(PA4) → NTC(10K@25°C, B3950) → GND
 * ADC 阈值直接判断（方案①）— 零除法、零浮点
 * 公式：ADC = 4095 × R_ntc / (R_pullup + R_ntc)
 *   75°C:  R_ntc=1.459KΩ → ADC=114
 *   73°C:  R_ntc≈1.604KΩ → ADC=125  (2°C余量)
 *   -30°C: R_ntc=175.8KΩ → ADC=3174
 *   -28°C: R_ntc≈152.6KΩ → ADC=3069  (2°C余量)
 * NTC特性：温度↑ → 阻值↓ → ADC↓
 *   过热判断：adc ≤ 阈值（阻值小）
 *   过冷判断：adc ≥ 阈值（阻值大）
 */
#ifndef BYD_TEMP_PROTECT_ENABLE
#define BYD_TEMP_PROTECT_ENABLE             1
#endif


#ifndef NTC_HOT_ADC_THRESHOLD
#define NTC_HOT_ADC_THRESHOLD               55u//500//55u    /* ≤此值=过热 */
#endif
#ifndef NTC_HOT_ADC_RECOVER
#define NTC_HOT_ADC_RECOVER                 60u//520//60u    /* ≥此值=过热恢复(滞回，比触发高) 70度*/   
#endif
#ifndef NTC_COLD_ADC_THRESHOLD
#define NTC_COLD_ADC_THRESHOLD              1450u   /* ≥此值=过冷(≤-30°C) */
#endif
#ifndef NTC_COLD_ADC_RECOVER
#define NTC_COLD_ADC_RECOVER                1229u   /* ≤此值=过冷恢复(滞回，比触发低20)   -25度*/
#endif
/* 10ms LED轮询下，10=100ms检测一次 */
#ifndef BYD_TEMP_PROTECT_SAMPLE_DIV
#define BYD_TEMP_PROTECT_SAMPLE_DIV         10u
#endif
#ifndef BYD_TEMP_PROTECT_DEBOUNCE_CNT
#define BYD_TEMP_PROTECT_DEBOUNCE_CNT       3u
#endif
#ifndef BYD_TEMP_PROTECT_LOG_ENABLE
#define BYD_TEMP_PROTECT_LOG_ENABLE         1
#endif

/* 温度采样次数（丢弃首次 + 多次采样取平均，参考官方例程）
 * 建议范围：3~10，越大越稳定但耗时越长 */
#ifndef BYD_TEMP_PROTECT_SAMPLE_COUNT
#define BYD_TEMP_PROTECT_SAMPLE_COUNT       5u
#endif



/* 亮度映射范围（百分比）
 * 最低亮度：避免灯完全熄灭，竞速模式用 RACE 值，其他模式用 NORMAL 值
 * 最大亮度：限制最大电流，降低白色灯功耗
 * 映射公式：实际亮度 = 最低亮度 + (车机值 * (最大亮度 - 最低亮度) / 100) */
#ifndef BYD_BRIGHT_MIN_NORMAL
#define BYD_BRIGHT_MIN_NORMAL               30u     /* 其他模式最低亮度（提高呼吸分辨率） */
#endif
#ifndef BYD_BRIGHT_MIN_RACE
#define BYD_BRIGHT_MIN_RACE                 23u     /* 竞速模式最低亮度 */
#endif
#ifndef BYD_BRIGHT_MAX
#define BYD_BRIGHT_MAX                      100u     /* 最大亮度（降低白色灯电流） */
#endif

/* 呼吸模式亮度增强系数（百分比）：
 * 100 = 不增强（按基础亮度）
 * 120 = 提亮 20%
 * 建议范围：100~160
 */
#ifndef BYD_BREATH_BRIGHTNESS_BOOST_PCT
#define BYD_BREATH_BRIGHTNESS_BOOST_PCT     120
#endif

/* 呼吸灯步进量：每次 Effect_Breath 调用时 breath_val 增减的值
 * 全周期 = 510 / BREATH_STEP × HAL_LED_POLLING_VALUE (ms)
 * 例: STEP=7, POLLING=70ms → 510/7×70 ≈ 5.1s
 * 建议范围：1~10，越大呼吸越快 */
#ifndef BYD_BREATH_STEP
#define BYD_BREATH_STEP                     7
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

