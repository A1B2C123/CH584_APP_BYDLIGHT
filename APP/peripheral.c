/********************************** (C) COPYRIGHT *******************************
 * File Name          : Peripheral.C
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
#include "touch_utils.h"
#include "touch_proto.h"
#if (BYD_TOUCH_CRYPTO_ENABLE)
#include "touch_security_proto.h"
#include "touch_crypto.h"
#endif
#include "CH58x_common.h"
#include "CH585SFR.h"
#include "devinfoservice.h"
#include "gattprofile.h"
#include "peripheral.h"
#include "OTA.h"
#include "OTAprofile.h"
#include "HAL.h"
#include "access.h"
#include <string.h>

#include "devinfo_service.h"
#include "ota_service.h"
#include "event_service.h"
#include "sn_store.h"
#include "modegroup1_service.h"
#include "modestate1_service.h"
#include "mode_control.h"
#include "byd_ota.h"

extern uint16_t crc16_calc(const uint8_t *data, uint16_t len);

#if (BYD_TOUCH_CRYPTO_ENABLE) && !(BYD_TOUCH_AES_GCM_ENABLE)
typedef struct {
    uint32_t rk[4 * (10 + 1)];
} AES128_CTX;
extern void aes128_init(AES128_CTX *ctx, const uint8_t *key);
extern void aes128_encrypt_block(AES128_CTX *ctx, const uint8_t in[16], uint8_t out[16]);
extern uint32_t aes128_ecb_encrypt(AES128_CTX *ctx, const uint8_t *in, uint32_t in_len, uint8_t *out);
extern uint32_t aes128_ecb_decrypt(AES128_CTX *ctx, const uint8_t *in, uint32_t in_len, uint8_t *out);
#endif

#if (BYD_TOUCH_CRYPTO_ENABLE) && (BYD_TOUCH_AES_GCM_ENABLE)
#include "aes256.h"
#endif

#if (BYD_TOUCH_CRYPTO_ENABLE) && (BYD_TOUCH_WCH_CRYPTO_ENABLE)
/* Only used by touch_crypto_selftest() here. Core handshake lives in touch_crypto.c. */
#include "ecc.h"
#include "ecc_dsa.h"
#include "sha256.h"
#endif

/*********************************************************************
 * MACROS
 */

/* Watchdog/Battery interrupt handler.
 * If watchdog interrupt is enabled elsewhere, leaving it unhandled can cause trap/reset.
 */
void WDOG_BAT_IRQHandler(void)
{
    uint8_t ctrl = R8_RST_WDOG_CTRL;
    PRINT("IRQ: WDOG_BAT ctrl=0x%02X reset_status=0x%02X\n", (unsigned)ctrl, (unsigned)R8_RESET_STATUS);
    if((ctrl & RB_WDOG_INT_FLAG) != 0u)
        R8_RST_WDOG_CTRL = RB_WDOG_INT_FLAG; /* RW1C */
}

/*********************************************************************
 * CONSTANTS
 */

/* State2 fanout 扇出通知时序参数 */
#define MODEGROUP1_FANOUT_NOTIFY_GAP_MS      8u   /* 扇出通知间隔：6 个参数 notify 之间的发送间隔 */
#define MODEGROUP1_FANOUT_RETRY_MS           15u  /* 扇出重试间隔：blePending 时的重试等待时间 */
#define MODEGROUP1_FANOUT_RETRY_MAX          12u  /* 扇出最大重试次数：超过则丢弃该 notify */
#define MODEGROUP1_FANOUT_START_DELAY_MS     20u  /* 扇出启动延迟：State2 发送后多久开始扇出 6 参数 */
#define BYD_STATE2_CONNECT_SYNC_DELAY_MS     1200u /* 连接同步延迟：连接建立后多久开始轮询 CCCD 发送 State2 */
#define BYD_STATE2_CONNECT_SYNC_CHECK_DELAY_MS 300u /* CCCD 轮询间隔：CCCD 未就绪时的重试间隔 */
#define STATE2_DEFERRED_SYNC_DELAY_MS        0u  /* State2 合并窗口：50ms 内的连续 CHAR 写入合并为一次 State2 */
#define STATE2_MIN_INTERVAL_MS               0u /* State2 最小发送间隔：防止 notify 洪泛 */
#define STATE_SAVE_DEFERRED_DELAY_MS        300u  /* DataFlash 保存延迟：4KB 擦除阻塞 CPU ~271ms，推离用户交互时刻 */
#define SAVE_MIN_INTERVAL_MS                 1000u /* DataFlash 最小保存间隔：快速写入合并为一次擦写 */


/* 广播间隔（单位 625us，160 = 100ms） */

static uint8_t Peripheral_TaskID = 0xff; // Task ID for internal task/event processing

static uint8_t ota_rollback_test_target_match(uint8_t active_flag)
{
#if (OTA_ROLLBACK_TEST_ENABLE)
    if(OTA_ROLLBACK_TEST_TARGET == 0)
        return 1u;
    if(OTA_ROLLBACK_TEST_TARGET == 1)
        return (active_flag == PART_FLAG_A) ? 1u : 0u;
    if(OTA_ROLLBACK_TEST_TARGET == 2)
        return (active_flag == PART_FLAG_B) ? 1u : 0u;
#endif
    (void)active_flag;
    return 0u;
}

static void ota_rollback_test_schedule_if_needed(uint8_t active_flag,
                                                 uint8_t cur_bootable,
                                                 uint8_t cur_successful)
{
#if (OTA_ROLLBACK_TEST_ENABLE)
    if(cur_bootable && !cur_successful && ota_rollback_test_target_match(active_flag))
    {
        PRINT("OTA ROLLBACK TEST: schedule forced reset in %u ms (Active=0x%02X)\n",
              (unsigned)OTA_ROLLBACK_TEST_DELAY_MS, (unsigned)active_flag);
        tmos_start_task(Peripheral_TaskID, OTA_ROLLBACK_TEST_EVT, OTA_ROLLBACK_TEST_DELAY_MS);
    }
#else
    (void)active_flag;
    (void)cur_bootable;
    (void)cur_successful;
#endif
}

#define DEFAULT_ADVERTISING_INTERVAL         160

/* 广播模式：
 * GAP_ADTYPE_FLAGS_LIMITED — 有限可发现模式，30.72s 后停止广播
 * GAP_ADTYPE_FLAGS_GENERAL — 通用可发现模式，持续广播 */
#define DEFAULT_DISCOVERABLE_MODE            GAP_ADTYPE_FLAGS_GENERAL

/* 期望的最小连接间隔（单位 1.25ms，6 = 7.5ms）
 * 注：实际值由主机协商决定，此处仅为请求值 */
#define DEFAULT_DESIRED_MIN_CONN_INTERVAL    6

/* 期望的最大连接间隔（单位 1.25ms，12 = 15ms） */
#define DEFAULT_DESIRED_MAX_CONN_INTERVAL    12

/* 期望的从机延迟（跳过的连接事件数，0 = 不跳过） */
#define DEFAULT_DESIRED_SLAVE_LATENCY        0

/* 期望的监督超时（单位 10ms，5000 = 50s）
 * 注：实际值由主机协商决定，车机通常分配 5s（500ms）。
 * 连接参数更新请求已禁用（见 GAPROLE_CONNECTED 处理），
 * 无法主动协商更长的超时。 */
#define DEFAULT_DESIRED_CONN_TIMEOUT         5000

/* 连接后是否自动发送连接参数更新请求
 * 注：当前代码已禁用参数更新请求（车机拒绝且阻塞 BLE 栈），
 * 此宏定义仅用于初始化结构体，实际不生效。 */
#define DEFAULT_ENABLE_UPDATE_REQUEST        TRUE

/* 连接暂停从机时间（单位 秒）：从机无数据发送时，等待多久后进入低占空比模式 */
#define DEFAULT_CONN_PAUSE_PERIPHERAL        6

/* 芯片厂商标识：WCH (南京沁恒) */
#define WCH_COMPANY_ID                       0x07D7

/* 无效连接句柄 */
#define INVALID_CONNHANDLE                   0xFFFF

/* 蓝牙地址字符串长度（"XX:XX:XX:XX:XX:XX" = 17 字符 + null，实际 15 字节 hex） */
#define B_ADDR_STR_LEN                       15

/*********************************************************************
 * TYPEDEFS
 */

/*********************************************************************
 * GLOBAL VARIABLES
 */
extern LightFrame_t volatile frame;
extern TouchFrame_t Tframe;
/*********************************************************************
 * EXTERNAL VARIABLES
 */

/*********************************************************************
 * EXTERNAL FUNCTIONS
 */

/*********************************************************************
 * LOCAL VARIABLES
 */
extern uint8_t MODEGROUP1Char7[MODEGROUP1_CHAR7_LEN];
 extern uint8_t MODEGROUP1Char5[MODEGROUP1_CHAR5_LEN];
 extern uint8_t MODEGROUP1Char9[MODEGROUP1_CHAR9_LEN];
 extern uint8_t MODEGROUP1Char11[MODEGROUP1_CHAR11_LEN];
 extern uint8_t MODEGROUP1Char13[MODEGROUP1_CHAR13_LEN];
 extern uint8_t MODEGROUP1Char15[MODEGROUP1_CHAR15_LEN];
 extern uint8_t MODEGROUP1Char17[MODEGROUP1_CHAR17_LEN];   
  extern uint8_t MODEGROUP1Char19[MODEGROUP1_CHAR19_LEN];    
// 全局变量用于上报状态
static uint8_t g_otaStatus = 0; // 0=Not in ota, 1=In ota
static uint8_t g_brightness = 65; // 亮度百分比 0~100
static uint8_t g_touchSlideDirection = 0; // 0=下滑, 1=上滑
static uint8_t g_touchSlideSteps = 0; // 1~6
static uint8_t g_state2SyncSeq = 0; // State2 同步序号
static uint8_t g_touchFrameSeq = 0; // 触摸事件帧序号
#if (BYD_TOUCH_CRYPTO_ENABLE)
static uint8_t g_touchEvent = 0; // 触摸事件类型
static uint8_t g_touchEventValue = 0; // 触摸事件值
#endif
#if (BYD_TOUCH_CRYPTO_ENABLE)
static uint8_t g_touchSecureReady = 0; // 收到 AUTH_RESULT 成功后置 1
static uint8_t g_touchAesInited = 0;
#if (BYD_TOUCH_AES_GCM_ENABLE)
static AES256_CTX g_touchAesCtx;
static uint8_t g_touchEncKey[32] = {0};
#else
static AES128_CTX g_touchAesCtx;
static uint8_t g_touchEncKey[16] = {0};
#endif
#if (BYD_TOUCH_GCM_TEST_TRIGGER)
static uint8_t g_gcmTestCount = 0;  /* 剩余测试事件数 */
#endif
static uint8_t g_touchDevLtskD[32] = BYD_TOUCH_DEV_LTSK_D;  /* 【已废弃】PUB_DEV 不再发送，仅启动时冗余推导 */
static uint8_t g_touchNonceGw[16];
static uint8_t g_touchNonceDev[16];
static uint8_t g_touchPubGwEph[65];
static uint8_t g_touchPubGwEphLen = 0;
static uint8_t g_touchPubDevEph[65];
static uint8_t g_touchPubDevId[33];
static uint8_t g_touchSigDev[80];
static uint8_t g_touchSigDevLen = 0;
static uint8_t g_touchHandshakeDone = 0;

static touch_crypto_session_t g_touchCrypto = {0};

static uint8_t  g_handshakePending = 0;
static uint8_t  g_handshakeSeq = 0;
static uint8_t  g_handshakePayload[128];
static uint16_t g_handshakePayloadLen = 0;
static uint8_t  g_ephemeralPrecomputed = 0;

/* AUTH_RESP 超时重发 */
#define AUTH_RESP_RETRY_MAX       1000      /* 最大重试次数（总计 3 次发送） */
#define AUTH_RESP_RETRY_TIMEOUT   500u    /* 超时时间 ms：车机正常 ~200ms 回复，500ms 未收到即重发 */
static uint8_t  g_authRespRetryBuf[256];  /* 缓存 AUTH_RESP 帧 */
static uint16_t g_authRespRetryLen = 0;   /* 缓存帧长度 */
static uint8_t  g_authRespRetryCount = 0; /* 已重试次数 */
#endif

/* touch security protocol constants are provided by touch_security_proto.h */
typedef struct
{
    uint8_t which;
    uint8_t len;
    uint8_t retry;
    uint8_t data[18];
} modegroup1_fanout_item_t;
static modegroup1_fanout_item_t g_modegroup1FanoutQ[6];
static uint8_t g_modegroup1FanoutCount = 0;
static uint8_t g_modegroup1FanoutIndex = 0;
static uint8_t g_modegroup1FanoutActive = 0;
static uint8_t g_modegroup1FanoutDirty = 0;
static uint8_t g_connectSyncSent = 0;
static uint8_t g_connectChar1SyncSent = 0;
static uint16_t g_connectSyncCheckCnt = 0;
static volatile uint8_t g_state2DeferredPending = 0; /* Written in GATT callback, read in TMOS event handler - MUST be volatile */
static volatile uint8_t g_state2Coalesced = 0;       /* State2 coalesced during cooling - re-send when cooling expires */
static uint32_t g_state2LastSendTick = 0;            /* TMOS tick of last State2 send; cooling = (now - last) < MIN_INTERVAL */
static volatile uint8_t g_stateSaveDeferredPending = 0; /* Written in GATT callback, read in TMOS event handler - MUST be volatile */
static volatile uint8_t g_saveCoalesced = 0;             /* Save coalesced during cooling - re-save when cooling expires */
static uint8_t g_saveCoolingActive = 0;                  /* 1=in minimum interval cooling, don't save until expiry */
/* Deferred CHAR echo: unified mechanism for all characteristics.
 * Data copied synchronously in GATT callback, sent asynchronously from TMOS event handler.
 * Avoids blePending by deferring notify out of GATT callback context.
 * Queue depth 2: race_mode + run_mode echoes can coexist without overwrite. */
#define CHAR_ECHO_MAX_LEN          32u   /* Covers MODEGROUP1_CHAR11 (18B), MODESTATE1_CHAR1 (20B), MODESTATE1_CHAR3 (30B frame) */
#define CHAR_ECHO_QUEUE_SIZE       2u
#define ECHO_MODESTATE1_FLAG       0x80  /* OR'd into which to distinguish ModeState1 from ModeGroup1 echoes */
static volatile struct {
    uint8_t pending;                     /* 1 = echo scheduled but not yet sent */
    uint8_t which;                       /* Characteristic ID: MODEGROUP1_CHARx or MODESTATE1_CHAR1 */
    uint8_t data[CHAR_ECHO_MAX_LEN];     /* Copy of payload to send */
    uint8_t len;
} g_charEchoQueue[CHAR_ECHO_QUEUE_SIZE];
// GAP - SCAN RSP data (max size = 31 bytes)
static uint8_t scanRspData[31] = {
    // complete name
#if (BYD_AMBIENT_RIGHT_SIDE)
    // "右车载氛围灯" (6 chars, 18 bytes UTF-8)
    19, // length of this data
    GAP_ADTYPE_LOCAL_NAME_COMPLETE,
    0xE5, 0x8F, 0xB3, // 右
    0xE8, 0xBD, 0xA6, // 车
    0xE8, 0xBD, 0xBD, // 载
    0xE6, 0xB0, 0x9B, // 氛
    0xE5, 0x9B, 0xB4, // 围 (简体)
    0xE7, 0x81, 0xAF, // 灯
#else
    // "左车载氛围灯" (6 chars, 18 bytes UTF-8)
    19, // length of this data
    GAP_ADTYPE_LOCAL_NAME_COMPLETE,
    0xE5, 0xB7, 0xA6, // 左
    0xE8, 0xBD, 0xA6, // 车
    0xE8, 0xBD, 0xBD, // 载
    0xE6, 0xB0, 0x9B, // 氛
    0xE5, 0x9B, 0xB4, // 围 (简体)
    0xE7, 0x81, 0xAF, // 灯
#endif
    // Tx power level
    0x02, // length of this data
    GAP_ADTYPE_POWER_LEVEL,
    4 // 0dBm
};

// GAP - Advertisement data (max size = 31 bytes, though this is
// best kept short to conserve power while advertisting)
static uint8_t advertData[] = {
    // Flags; this sets the device to use limited discoverable
    // mode (advertises for 30 seconds at a time) instead of general
    // discoverable mode (advertises indefinitely)
    0x02, // length of this data
    GAP_ADTYPE_FLAGS,
    DEFAULT_DISCOVERABLE_MODE | GAP_ADTYPE_FLAGS_BREDR_NOT_SUPPORTED,

    // service UUID, to notify central devices what services are included
    // in this peripheral
    0x03,                  // length of this data
    GAP_ADTYPE_16BIT_MORE, // some of the UUID's, but not all
    LO_UINT16(SIMPLEPROFILE_SERV_UUID),
    HI_UINT16(SIMPLEPROFILE_SERV_UUID),

    0x0c,
    0xff,
    0x34,
    0x0c,
    0x01,
    0x01,
    0x02,
    0x03,
    0x15,
    0x03,
#if (BYD_AMBIENT_RIGHT_SIDE)
    0x16, /* Model ID: right 0x167501 */
    0x75,
    0x01,
#else
    0x78, /* Model ID: left 0x780B73 */
    0x0b,
    0x73,
#endif
};

// GAP GATT Attributes
#if (BYD_AMBIENT_RIGHT_SIDE)
static uint8_t attDeviceName[GAP_DEVICE_NAME_LEN] = "\xe5\x8f\xb3\xe8\xbd\xa6\xe8\xbd\xbd\xe6\xb0\x9b\xe5\x9b\xb4\xe7\x81\xaf"; /* 右车载氛围灯 */
#else
static uint8_t attDeviceName[GAP_DEVICE_NAME_LEN] = "\xe5\xb7\xa6\xe8\xbd\xa6\xe8\xbd\xbd\xe6\xb0\x9b\xe5\x9b\xb4\xe7\x81\xaf"; /* 左车载氛围灯 */
#endif

// OTA IAP VARIABLES（以下变量仅供WCH原厂IAP使用，BYD OTA路径不依赖）
/* OTA 通信接收帧数据 */
OTA_IAP_CMD_t iap_rec_data;

/* OTA 操作参数 */
uint32_t OpParaDataLen = 0;
uint32_t OpAdd = 0;

/* Flash 操作临时缓冲区 */
__attribute__((aligned(8))) uint8_t block_buf[16];

/* Image 跳转函数指针 */
typedef int (*pImageTaskFn)(void);
pImageTaskFn user_image_tasks;

/* Flash 擦除参数 */
uint32_t EraseAdd = 0;      // 擦除起始地址
uint32_t EraseBlockNum = 0; // 需要擦除的块数
uint32_t EraseBlockCnt = 0; // 已擦除的块计数

/* FLASH 校验状态 */
uint8_t VerifyStatus = 0;

// Connection item list
static peripheralConnItem_t peripheralConnList;

static uint16_t peripheralMTU = ATT_MTU_SIZE;
/*********************************************************************
 * LOCAL FUNCTIONS
 */
static void Peripheral_ProcessTMOSMsg(tmos_event_hdr_t *pMsg);
void Peripheral_ReportTouchEvent(uint8_t eventType, uint8_t eventValue);
void Peripheral_SetTouchSlideData(uint8_t direction, uint8_t steps);
void Peripheral_SetOTAStatus(uint8_t status);
static void peripheralStateNotificationCB(gapRole_States_t newState, gapRoleEvent_t *pEvent);
void        OTA_IAPReadDataComplete(unsigned char index);
void        OTA_IAPWriteData(unsigned char index, unsigned char *p_data, unsigned char w_len);
void        Rec_OTA_IAP_DataDeal(void);
void        OTA_IAP_SendCMDDealSta(uint8_t deal_status);

static void OTAChangeCB(uint8_t paramID, uint8_t *pValue, uint16_t len);
static void EVENTChangeCB(uint8_t paramID, uint8_t *pValue, uint16_t len);
static void MODEGROUP1ChangeCB(uint8_t paramID, uint8_t *pValue, uint16_t len);
static void MODESTATE1ChangeCB(uint8_t paramID, uint8_t *pValue, uint16_t len);
static void OTA_Char2Notify(uint8_t *pValue, uint16_t len);
static void OTA_Char3Notify(uint8_t *pValue, uint16_t len);
static void EVENT_Char3Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char1Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char5Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char7Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char9Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char11Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char13Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char15Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char17Notify(uint8_t *pValue, uint16_t len);
static void MODEGROUP1_Char19Notify(uint8_t *pValue, uint16_t len);
static void MODESTATE1_Char1Notify(uint8_t *pValue, uint16_t len);
static void MODESTATE1_Char3Notify(uint8_t *pValue, uint16_t len);
static void MODESTATE1_Char5Notify(uint8_t *pValue, uint16_t len);
static void MODESTATE1_Char6Notify(uint8_t *pValue, uint16_t len);
static void fill_state2_payload_from_runtime(uint8_t out18[18]);
static void notify_state2_sync_snapshot(uint8_t flag);
static void refresh_state2_read_cache(uint8_t flag);
static void notify_modegroup1_sync_params_all(void);
static void modegroup1_fanout_notify_step(void);
static void schedule_deferred_save(void);
static void schedule_char_echo(uint8_t which, const uint8_t *data, uint8_t len);
static bStatus_t modegroup1_notify_by_which(uint8_t which, uint8_t *pValue, uint16_t len);
/* touch_parse_frame_header is provided by touch_proto.c */
/* touch_find_tlv is provided by touch_utils.c */
/* touch_build_frame is provided by touch_proto.c */
#if (BYD_TOUCH_CRYPTO_ENABLE)
static void touch_send_crypto_error(uint8_t seq, uint8_t err_code);
static void touch_send_dev_cap_resp(uint8_t seq);
static void touch_send_dev_auth_resp(uint8_t seq);
static uint8_t touch_handle_gw_init(const uint8_t *payload, uint16_t payload_len, uint8_t seq);
static uint8_t touch_decrypt_event_payload(const uint8_t *payload, uint16_t payload_len, uint8_t *plain, uint16_t *plain_len);
static uint8_t touch_crypto_generate_auth_material_local(void);
static void touch_crypto_selftest(void);
#endif
#if (BYD_TOUCH_CRYPTO_ENABLE)
/* Keepalive: keep BLE link alive during long crypto ops (~3.6s handshake).
 *
 * Strategy: Pure TMOS event flushing only.
 *
 * WHY NOT send Notify packets?
 * - CH584 GATT notification buffer pool is limited (~3 slots).
 * - Each Notify allocates a buffer via GATT_bm_alloc().
 * - Buffers are released only after the peer ACKs them.
 * - During crypto operations, multiple keepalive calls can exhaust
 *   the pool before previous Notifies are ACKed.
 * - This causes DEV_AUTH_RESP (202B) to fail allocation -> handshake fails!
 *
 * TMOS_SystemProcess() is sufficient to:
 * 1. Process queued BLE stack events (connection events, etc.)
 * 2. Reset the link-layer supervision timer indirectly
 * 3. Maintain connection without consuming GATT buffers */
#endif

/*===========================================================================
 * 加密握手 (ECDH/ECDSA/HKDF/AES-GCM)
 *===========================================================================*/

/*********************************************************************
 * PROFILE CALLBACKS
 */

static void touch_fill_pid(uint8_t pid[3])
{
#if (BYD_AMBIENT_RIGHT_SIDE)
    pid[0] = 0x16u;
    pid[1] = 0x75u;
    pid[2] = 0x01u;
#else
    pid[0] = 0x78u;
    pid[1] = 0x0Bu;
    pid[2] = 0x73u;
#endif
}

#if (BYD_TOUCH_CRYPTO_ENABLE)
static void touch_reset_handshake_state(void)
{
    g_touchSecureReady = 0u;
    g_touchHandshakeDone = 0u;
    g_handshakePending = 0u;
    g_handshakeSeq = 0u;
    g_handshakePayloadLen = 0u;
    tmos_memset(g_touchNonceGw, 0, sizeof(g_touchNonceGw));
    tmos_memset(g_touchNonceDev, 0, sizeof(g_touchNonceDev));
    tmos_memset(g_touchPubGwEph, 0, sizeof(g_touchPubGwEph));
    g_touchPubGwEphLen = 0u;
    tmos_memset(g_touchPubDevEph, 0, sizeof(g_touchPubDevEph));
    tmos_memset(g_touchEncKey, 0, sizeof(g_touchEncKey));
    g_touchAesInited = 0u;
}

static void touch_send_crypto_error(uint8_t seq, uint8_t err_code)
{
    uint8_t out[32];
    uint16_t n = touch_sec_build_error_frame(out, sizeof(out), seq, err_code);
    if(n > 0u)
        EVENT_Char3Notify(out, n);
}

static void touch_send_dev_cap_resp(uint8_t seq)
{
    uint8_t out[32];
    uint16_t n = touch_sec_build_dev_cap_resp_frame(out, sizeof(out), seq, BYD_TOUCH_CRYPTO_SUITE);
    if(n > 0u)
        EVENT_Char3Notify(out, n);
}

/* 伪随机数填充（LCG，非密码学安全，仅用于 Nonce 等非密钥场景） */
static void touch_rng_fill(uint8_t *buf, uint16_t len)
{
    uint32_t x = TMOS_GetSystemClock() ^ (uint32_t)R16_TMR3_COUNT;
    uint16_t i;
    for(i = 0u; i < len; i++)
    {
        x = x * 1664525u + 1013904223u;
        buf[i] = (uint8_t)(x >> 24);
    }
}

static uint8_t touch_crypto_generate_auth_material_local(void)
{
#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)
    uint8_t pid[3];
    const char *sn_ptr = SnStore_GetSn();
    uint16_t sn_len = SnStore_GetSnLen();
    uint8_t sig_len = 0u;
    uint8_t k_enc[32];
    touch_fill_pid(pid);
    PRINT("TOUCH AUTH LOCAL: start sn_len=%u pubGw[0]=0x%02X len=%u\n",
          (unsigned)sn_len, (unsigned)g_touchPubGwEph[0], (unsigned)g_touchPubGwEphLen);
    if(touch_crypto_generate_auth_material(&g_touchCrypto,
                                          g_touchDevLtskD,
                                          g_touchNonceGw,
                                          g_touchPubGwEph, g_touchPubGwEphLen,
                                          sn_ptr, sn_len,
                                          pid,
                                          g_touchNonceDev,
                                          g_touchPubDevId,
                                          g_touchPubDevEph,
                                          g_touchSigDev, (uint8_t)sizeof(g_touchSigDev),
                                          &sig_len,
                                          k_enc) == 0u)
    {
        PRINT("TOUCH AUTH LOCAL: generate_auth_material failed\n");
        return 0u;
    }
    #if (BYD_TOUCH_AES_GCM_ENABLE)
    tmos_memcpy(g_touchEncKey, k_enc, 32u);
#else
    tmos_memcpy(g_touchEncKey, k_enc, 16u);
#endif
    g_touchAesInited = 0u;
    g_touchSigDevLen = sig_len;
    PRINT("TOUCH AUTH LOCAL: success sig_len=%u\n", (unsigned)sig_len);
    return sig_len;
#else
    touch_rng_fill(g_touchNonceDev, sizeof(g_touchNonceDev));
    touch_fill_pid(g_touchPubDevId);
    touch_rng_fill(g_touchPubDevEph, sizeof(g_touchPubDevEph));
    g_touchPubDevEph[0] = 0x02u;
    g_touchPubDevId[0] = 0x02u;
    g_touchSigDevLen = 2u;
    g_touchSigDev[0] = 0x30u;
    g_touchSigDev[1] = 0x00u;
    return g_touchSigDevLen;
#endif
}

static void touch_send_dev_auth_resp(uint8_t seq)
{
    uint8_t pid[3];
    const char *sn_ptr = SnStore_GetSn();
    uint16_t sn_len = SnStore_GetSnLen();
    uint8_t sig_len;
    uint8_t out[260];
    uint16_t n;

    sig_len = touch_crypto_generate_auth_material_local();

    touch_fill_pid(pid);
    if(sig_len == 0u)
    {
        PRINT("TOUCH AUTH RESP: build failed, sig_len=0 seq=%u\n", (unsigned)seq);
        touch_send_crypto_error(seq, TOUCH_CRYPTO_ERR_UNKNOWN);
        return;
    }

    n = touch_sec_build_dev_auth_resp_frame(out, sizeof(out), seq,
                                           g_touchNonceDev,
                                           sn_ptr, sn_len,
                                           pid,
                                           g_touchPubDevId,
                                           g_touchPubDevEph,
                                           g_touchSigDev, sig_len);
    if(n > 0u)
    {
        uint16_t i;
        uint16_t dump_len = (n > 96u) ? 96u : n;
        uint16_t cccd = EVENT_GetChar3NotifyCfg(peripheralConnList.connHandle);

        PRINT("TOUCH AUTH RESP: Event Char3 CCCD=0x%04X notify_en=%u\n",
              (unsigned)cccd, (unsigned)((cccd & GATT_CLIENT_CFG_NOTIFY) ? 1u : 0u));
        PRINT("TOUCH AUTH RESP: seq=%u sn_len=%u sig_len=%u frame_len=%u\n",
              (unsigned)seq, (unsigned)sn_len, (unsigned)sig_len, (unsigned)n);
        PRINT("TOUCH AUTH RESP HEX:");
        for(i = 0u; i < dump_len; i++)
            PRINT(" %02X", out[i]);
        if(n > dump_len)
            PRINT(" ..(%u)", (unsigned)(n - dump_len));
        PRINT("\n");
        EVENT_Char3Notify(out, n);
        PRINT("HANDSHAKE COMPLETE: DEV_AUTH_RESP sent via Char3 (%u bytes)\n", (unsigned)n);

        /* 缓存 AUTH_RESP 帧，启动超时重发定时器 */
        if(n <= sizeof(g_authRespRetryBuf))
        {
            tmos_memcpy(g_authRespRetryBuf, out, n);
            g_authRespRetryLen = n;
            g_authRespRetryCount = 0;
            uint8_t ret = tmos_start_task(Peripheral_TaskID, AUTH_RESP_RETRY_EVT, AUTH_RESP_RETRY_TIMEOUT);
            PRINT("AUTH RESP RETRY: cached (len=%u), timer started (%ums), ret=%u\n",
                  (unsigned)n, (unsigned)AUTH_RESP_RETRY_TIMEOUT, (unsigned)ret);
        }
    }
    else
    {
        PRINT("TOUCH AUTH RESP: frame build returned 0, seq=%u sig_len=%u\n",
              (unsigned)seq, (unsigned)sig_len);
    }
}
#endif /* BYD_TOUCH_CRYPTO_ENABLE - handshake/auth functions */

#if (BYD_TOUCH_CRYPTO_ENABLE)
static uint8_t touch_handle_gw_init(const uint8_t *payload, uint16_t payload_len, uint8_t seq)
{
    /* Debug: dump first 32 bytes of raw payload so we can see what device actually received */
    PRINT("GW_INIT payload dump (first %u bytes):\n", (unsigned)(payload_len < 32u ? payload_len : 32u));
    for(unsigned i = 0; i < (payload_len < 32u ? payload_len : 32u); i++) {
        if(i % 16 == 0) PRINT("  [%02X]", i);
        PRINT(" %02X", payload[i]);
        if(i % 16 == 15 || i == payload_len - 1u) {
            PRINT("\n");
            if(i == payload_len - 1u && (i % 16) != 15) PRINT("\n");
        }
    }

    /* Protocol spec: request MTU, if ≤23 disconnect and reconnect.
     * Reject handshake if MTU is too small — DEV_AUTH_RESP (198B) won't fit. */
    {
        uint16_t curMtu = ATT_MTU_SIZE;
        if(peripheralConnList.connHandle != GAP_CONNHANDLE_INIT &&
           peripheralConnList.connHandle != INVALID_CONNHANDLE)
        {
            uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
            if(m >= ATT_MTU_SIZE)
                curMtu = m;
        }
        if(curMtu <= 23u)
        {
            PRINT("TOUCH GW_INIT: REJECTED, MTU=%u too small (need >23)\n", (unsigned)curMtu);
            //touch_send_crypto_error(seq, TOUCH_CRYPTO_ERR_UNKNOWN);      //拒绝握手
            //return 0u;
        }
    }

    uint8_t suite_present = 0u;
    uint8_t suite = 0u;
    uint8_t nonce_tmp[16];
    uint8_t pub_tmp[65];
    uint8_t pub_len_tmp = 0u;
    uint8_t r = touch_sec_parse_gw_init_payload(payload, payload_len, BYD_TOUCH_CRYPTO_SUITE,
                                                nonce_tmp, pub_tmp, &pub_len_tmp,
                                                &suite_present, &suite);
    PRINT("TOUCH GW_INIT: seq=%u payload_len=%u parse_ret=%u suite_present=%u suite=0x%02X\n",
          (unsigned)seq, (unsigned)payload_len, (unsigned)r,
          (unsigned)suite_present, (unsigned)suite);
    if(r == 0u)
    {
        touch_send_crypto_error(seq, TOUCH_CRYPTO_ERR_PUBKEY_FORMAT_ERROR);
        return 0u;
    }
    if(r == 2u)
    {
        touch_send_crypto_error(seq, TOUCH_CRYPTO_ERR_SUITE_NOT_SUPPORTED);
        return 0u;
    }
    touch_reset_handshake_state();
    tmos_memcpy(g_touchNonceGw, nonce_tmp, 16u);
    tmos_memcpy(g_touchPubGwEph, pub_tmp, 65u);
    g_touchPubGwEphLen = pub_len_tmp;

#if (BYD_TOUCH_CRYPTO_ENABLE)
    g_handshakePending = 1u;
    g_handshakeSeq = (uint8_t)(seq + 1u);
    if(payload_len > sizeof(g_handshakePayload))
        payload_len = (uint16_t)sizeof(g_handshakePayload);
    tmos_memcpy(g_handshakePayload, payload, payload_len);
    g_handshakePayloadLen = payload_len;

    {
        bStatus_t rs = tmos_set_event(Peripheral_TaskID, TOUCH_CRYPTO_HANDSHAKE_EVT);
        PRINT("TOUCH GW_INIT: post handshake evt rs=%u task=0x%02X seq=%u len=%u\n",
              (unsigned)rs, (unsigned)Peripheral_TaskID, (unsigned)g_handshakeSeq, (unsigned)g_handshakePayloadLen);
        if(rs != SUCCESS)
        {
            (void)tmos_start_task(Peripheral_TaskID, TOUCH_CRYPTO_HANDSHAKE_EVT, 1);
            PRINT("TOUCH GW_INIT: fallback start_task handshake evt\n");
        }
    }
#else
    touch_send_crypto_error(seq, TOUCH_CRYPTO_ERR_UNKNOWN);
#endif
    return 1u;
}
#endif /* BYD_TOUCH_CRYPTO_ENABLE - touch_handle_gw_init */

#if (BYD_TOUCH_CRYPTO_ENABLE) && (BYD_TOUCH_AES_GCM_ENABLE)
/* ========== AES-256-GCM encrypt/decrypt ========== */

extern void touch_rng_bytes(uint8_t *out, uint16_t len);

__attribute__((section(".highcode")))
static uint16_t touch_event_encrypt_gcm(const uint8_t *plain, uint16_t plain_len,
                                         uint8_t *iv_out, uint8_t *tag_out,
                                         uint8_t *cipher)
{
    if(!g_touchAesInited)
    {
        aes256_init(&g_touchAesCtx, g_touchEncKey);
        g_touchAesInited = 1;
    }
    touch_rng_bytes(iv_out, 12u);
    aes256_gcm_encrypt(&g_touchAesCtx, iv_out, NULL, 0u,
                        plain, (uint32_t)plain_len, cipher, tag_out);
    return plain_len;
}

__attribute__((section(".highcode")))
static uint16_t touch_event_decrypt_gcm(const uint8_t *iv, const uint8_t *tag,
                                         const uint8_t *cipher, uint16_t cipher_len,
                                         uint8_t *plain)
{
    if(!g_touchAesInited)
    {
        aes256_init(&g_touchAesCtx, g_touchEncKey);
        g_touchAesInited = 1;
    }
    if(aes256_gcm_decrypt(&g_touchAesCtx, iv, NULL, 0u,
                           cipher, (uint32_t)cipher_len, plain, tag) != 0)
        return 0u;
    return cipher_len;
}

static uint8_t touch_decrypt_event_payload(const uint8_t *payload, uint16_t payload_len, uint8_t *plain, uint16_t *plain_len)
{
    uint16_t iv_len = 0u, tag_len = 0u, c_len = 0u;
    const uint8_t *p_iv   = touch_find_tlv(payload, payload_len, TOUCH_TLV_IV,   &iv_len);
    const uint8_t *p_tag  = touch_find_tlv(payload, payload_len, TOUCH_TLV_TAG,  &tag_len);
    const uint8_t *p_c    = touch_find_tlv(payload, payload_len, TOUCH_TLV_CIPHER, &c_len);
    if(!p_iv || iv_len != 12u || !p_tag || tag_len != 16u || !p_c || c_len == 0u || c_len > 200u)
        return 0u;
    if(!g_touchSecureReady)
        return 0u;
    *plain_len = touch_event_decrypt_gcm(p_iv, p_tag, p_c, c_len, plain);
    if(*plain_len == 0u)
        return 0u;
    return 1u;
}
#endif /* BYD_TOUCH_CRYPTO_ENABLE && BYD_TOUCH_AES_GCM_ENABLE - AES-256-GCM functions */

#if (BYD_TOUCH_CRYPTO_ENABLE) && !(BYD_TOUCH_AES_GCM_ENABLE)
/* ========== AES-128-ECB encrypt/decrypt (legacy) ========== */

__attribute__((section(".highcode")))
static uint16_t touch_event_encrypt_ecb(const uint8_t *plain, uint16_t plain_len,
                                         uint8_t *cipher)
{
    uint16_t ct_len;
    if(!g_touchAesInited)
    {
        aes128_init(&g_touchAesCtx, g_touchEncKey);
        g_touchAesInited = 1;
    }
    ct_len = (uint16_t)aes128_ecb_encrypt(&g_touchAesCtx, plain, plain_len, cipher);
    {
        uint16_t _i;
        PRINT("ECB ENCRYPT: key=");
        for(_i=0;_i<16;_i++) PRINT("%02X",g_touchEncKey[_i]);
        PRINT(" plain_len=%u plain=",(unsigned)plain_len);
        for(_i=0;_i<plain_len;_i++) PRINT("%02X",plain[_i]);
        PRINT(" ct_len=%u ct=",(unsigned)ct_len);
        for(_i=0;_i<ct_len;_i++) PRINT("%02X",cipher[_i]);
        PRINT("\n");
    }
    return ct_len;
}

__attribute__((section(".highcode")))
static uint16_t touch_event_decrypt_ecb(const uint8_t *cipher, uint16_t cipher_len,
                                         uint8_t *plain)
{
    if(!g_touchAesInited)
    {
        aes128_init(&g_touchAesCtx, g_touchEncKey);
        g_touchAesInited = 1;
    }
    return (uint16_t)aes128_ecb_decrypt(&g_touchAesCtx, cipher, cipher_len, plain);
}

static uint8_t touch_decrypt_event_payload(const uint8_t *payload, uint16_t payload_len, uint8_t *plain, uint16_t *plain_len)
{
    uint16_t c_len = 0u;
    const uint8_t *p_c = touch_find_tlv(payload, payload_len, TOUCH_TLV_CIPHER, &c_len);
    if(!p_c || c_len == 0u || c_len > 200u)
        return 0u;
    if(!g_touchSecureReady)
        return 0u;
    *plain_len = touch_event_decrypt_ecb(p_c, c_len, plain);
    if(*plain_len == 0u)
        return 0u;
    return 1u;
}
#endif /* BYD_TOUCH_CRYPTO_ENABLE && !BYD_TOUCH_AES_GCM_ENABLE - AES-128-ECB functions */

#if (BYD_TOUCH_CRYPTO_ENABLE)
#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)
static void touch_crypto_selftest(void)
{
    static uint8_t ran = 0u;
    if(ran)
        return;
    ran = 1u;

    /* AES-256-GCM selftest */
#if (BYD_TOUCH_AES_GCM_ENABLE)
    {
        static const uint8_t key[32] = {
            0xFE,0xFF,0xE9,0x92,0x86,0x65,0x73,0x1C,
            0x6D,0x6A,0x8F,0x94,0x67,0x30,0x83,0x08,
            0xFE,0xFF,0xE9,0x92,0x86,0x65,0x73,0x1C,
            0x6D,0x6A,0x8F,0x94,0x67,0x30,0x83,0x08
        };
        static const uint8_t pt[64] = {
            0xD9,0x31,0x32,0x25,0xF8,0x84,0x06,0xE5,
            0xA5,0x59,0x09,0xC5,0xAF,0xF5,0x26,0x9A,
            0x86,0xA7,0xA9,0x53,0x15,0x34,0xF7,0xDA,
            0x2E,0x4C,0x30,0x3D,0x8A,0x31,0x8A,0x72,
            0x1C,0x3C,0x0C,0x95,0x95,0x68,0x09,0x53,
            0x2F,0xCF,0x0E,0x24,0x49,0xA6,0xB5,0x25,
            0xB1,0x6A,0xED,0xF5,0xAA,0x0D,0xE6,0x57,
            0xBA,0x63,0x7B,0x39,0x1A,0xAF,0xD2,0x55
        };
        static const uint8_t iv[12] = {
            0xCA,0xFE,0xBA,0xBE,0xFA,0xCE,0xDB,0xAD,
            0xDE,0xCA,0xF8,0x88
        };
        static const uint8_t aad[20] = {
            0xFE,0xED,0xFA,0xCE,0xDE,0xAD,0xBE,0xEF,
            0xFE,0xED,0xFA,0xCE,0xDE,0xAD,0xBE,0xEF,
            0xAB,0xAD,0xDA,0xD2
        };
        /* AES-256-GCM with 64-byte plaintext, 96-bit IV, 20-byte AAD
         * Verified via Python cryptography library (AESGCM) */
        static const uint8_t ct_ref[64] = {
            0x52,0x2D,0xC1,0xF0,0x99,0x56,0x7D,0x07,
            0xF4,0x7F,0x37,0xA3,0x2A,0x84,0x42,0x7D,
            0x64,0x3A,0x8C,0xDC,0xBF,0xE5,0xC0,0xC9,
            0x75,0x98,0xA2,0xBD,0x25,0x55,0xD1,0xAA,
            0x8C,0xB0,0x8E,0x48,0x59,0x0D,0xBB,0x3D,
            0xA7,0xB0,0x8B,0x10,0x56,0x82,0x88,0x38,
            0xC5,0xF6,0x1E,0x63,0x93,0xBA,0x7A,0x0A,
            0xBC,0xC9,0xF6,0x62,0x89,0x80,0x15,0xAD
        };
        static const uint8_t tag_ref[16] = {
            0x2D,0xF7,0xCD,0x67,0x5B,0x4F,0x09,0x16,
            0x3B,0x41,0xEB,0xF9,0x80,0xA7,0xF6,0x38
        };
        uint8_t ct_out[64], pt_out[64], tag_out[16];
        uint16_t i;
        uint8_t ok;

        /* Encrypt test */
        tmos_memcpy(g_touchEncKey, key, 32);
        g_touchAesInited = 0u;
        aes256_init(&g_touchAesCtx, g_touchEncKey);
        g_touchAesInited = 1;
        aes256_gcm_encrypt(&g_touchAesCtx, iv, aad, 20u, pt, 64u, ct_out, tag_out);

        ok = 1u;
        for(i = 0u; i < 64u; i++) {
            if(ct_out[i] != ct_ref[i]) ok = 0u;
        }
        for(i = 0u; i < 16u; i++) {
            if(tag_out[i] != tag_ref[i]) ok = 0u;
        }

        /* Decrypt + verify test */
        if(ok) {
            g_touchAesInited = 0u;
            aes256_init(&g_touchAesCtx, g_touchEncKey);
            g_touchAesInited = 1;
            if(aes256_gcm_decrypt(&g_touchAesCtx, iv, aad, 20u, ct_ref, 64u, pt_out, tag_ref) != 0)
                ok = 0u;
            for(i = 0u; i < 64u; i++) {
                if(pt_out[i] != pt[i]) ok = 0u;
            }
        }

        PRINT("TOUCH CRYPTO SELFTEST: AES-256-GCM ok=%u\n",
              (unsigned)ok);
    }
#endif /* BYD_TOUCH_AES_GCM_ENABLE */

    /* AES-128-ECB selftest (legacy, only when GCM disabled) */
#if !(BYD_TOUCH_AES_GCM_ENABLE)
    {
        static const uint8_t key[16] = {
            0x2B,0x7E,0x15,0x16,0x28,0xAE,0xD2,0xA6,
            0xAB,0xF7,0x15,0x88,0x09,0xCF,0x4F,0x3C
        };
        static const uint8_t pt_ref[16] = {
            0x6B,0xC1,0xBE,0xE2,0x2E,0x40,0x9F,0x96,
            0xE9,0x3D,0x7E,0x11,0x73,0x93,0x17,0x2A
        };
        static const uint8_t ct_ref[16] = {
            0x3A,0xD7,0x7B,0xB4,0x0D,0x7A,0x36,0x60,
            0xA8,0x9E,0xCA,0xF3,0x24,0x66,0xEF,0x97
        };
        uint8_t ct[32], pt2[16], block_out[16];
        uint16_t ct_len, pt_len;
        uint16_t i;
        uint8_t ok;

        tmos_memcpy(g_touchEncKey, key, 16);
        g_touchAesInited = 0u;

        aes128_init(&g_touchAesCtx, g_touchEncKey);
        g_touchAesInited = 1;
        aes128_encrypt_block(&g_touchAesCtx, pt_ref, block_out);
        ok = 1u;
        for(i = 0u; i < 16u; i++) {
            if(block_out[i] != ct_ref[i]) ok = 0u;
        }

        ct_len = touch_event_encrypt_ecb(pt_ref, 16u, ct);
        pt_len = touch_event_decrypt_ecb(ct, ct_len, pt2);
        if(ct_len != 32u) ok = 0u;
        if(pt_len != 16u) ok = 0u;
        for(i = 0u; i < 16u; i++) {
            if(pt2[i] != pt_ref[i]) ok = 0u;
        }

        PRINT("TOUCH CRYPTO SELFTEST: AES-128-ECB ok=%u (NIST_block + PKCS7_roundtrip)\n",
              (unsigned)ok);
    }
#endif /* !BYD_TOUCH_AES_GCM_ENABLE */

    /* ECDSA sign+verify sanity test - WCH TinyCrypt version
     * ⚠️ 安全改进：使用临时生成的测试密钥对，而非真实设备长期私钥(g_touchDevLtskD)
     * 原因：避免在启动时暴露真实私钥的使用模式，同时验证ECDSA库功能正常 */
    {
        int ret;
        uint8_t hash[32];
        uint8_t sig[80];
        uint8_t test_priv[32];  /* 临时测试私钥 */
        uint8_t test_pub[64];   /* 临时测试公钥（未压缩） */
        const uint8_t msg[] = { 'B','Y','D','_','T','O','U','C','H' };

        (void)touch_crypto_prepare_session(&g_touchCrypto);

        /* Compute SHA-256 hash using TinyCrypt */
        {
            struct tc_sha256_state_struct sha_ctx;
            tc_sha256_init(&sha_ctx);
            tc_sha256_update(&sha_ctx, msg, sizeof(msg));
            tc_sha256_final(hash, &sha_ctx);
        }

        /* 生成临时测试密钥对（不使用真实设备长期私钥） */
        if(!uECC_make_key(test_pub, test_priv, uECC_secp256r1()))
        {
            PRINT("TOUCH CRYPTO SELFTEST: ECDSA keygen FAIL\n");
        }
        else
        {
            /* ECDSA sign using temporary test private key */
            ret = (int)uECC_sign(test_priv, hash, 32, sig, uECC_secp256r1());

            if(ret != 0)
            {
                /* ECDSA verify using the corresponding public key */
                ret = (int)uECC_verify(test_pub, hash, 32, sig, uECC_secp256r1());
            }

            PRINT("TOUCH CRYPTO SELFTEST: ECDSA sign+verify ret=%d (using temp key)\n", ret);

            /* 清理临时测试密钥 */
            tmos_memset(test_priv, 0, sizeof(test_priv));
        }
    }
}
#else
static void touch_crypto_selftest(void) { }
#endif
#endif

/*===========================================================================
 * 触摸事件上报 (按键/滑动/双击/长按)
 *===========================================================================*/

void Peripheral_ReportTouchEvent(uint8_t eventType, uint8_t eventValue)
{
    uint8_t tv[2];
    uint8_t frameBuf[64];
    uint8_t cipher[32];
    uint8_t use_encrypt = 0;
    uint16_t outLen;
    uint16_t cipherLen;
    uint16_t payloadLen;
    uint16_t crc;
    uint16_t frameLen;
    uint16_t i;
    uint8_t seq;

#if (BYD_TOUCH_CRYPTO_ENABLE)
    g_touchEvent = eventType;
    g_touchEventValue = eventValue;
#endif

    if(peripheralConnList.connHandle == INVALID_CONNHANDLE)
        return;

    if(eventType == TOUCH_EVENT_SLIDE_UP || eventType == TOUCH_EVENT_SLIDE_DOWN)
    {
        /* 文档 5.3：滑动采用 TV（大端），按字节顺序发送 [T,V] */
        tv[0] = eventType;
        tv[1] = eventValue;
        outLen = 2;
        PRINT("EVENT TV notify: T=0x%02X V=%u\n", (unsigned)tv[0], (unsigned)tv[1]);
    }
    else
    {
        /* 文档 5.3：单击/双击/长按只发送 [T] */
        tv[0] = eventType;
        outLen = 1;
        PRINT("EVENT TV notify: T=0x%02X\n", (unsigned)tv[0]);
    }

#if (BYD_TOUCH_PLAINTEXT_RAW)
    /* Plaintext raw mode: send TV bytes only, no frame header/CRC/tail */
    PRINT("EVENT raw notify: len=%u\n", (unsigned)outLen);
    EVENT_Char3Notify(tv, outLen);
    return;
#endif

#if (BYD_TOUCH_EVENT_ENCRYPT_ENABLE)
  #if (BYD_TOUCH_CRYPTO_ENABLE)
    #if (BYD_TOUCH_EVENT_REQUIRE_AUTH)
    use_encrypt = g_touchSecureReady ? 1u : 0u;
    #else
    use_encrypt = 1u;
    #endif
  #else
  use_encrypt = 0u;
  #endif
#endif

    seq = g_touchFrameSeq++;

    frameBuf[0] = 0xA9u;
    frameBuf[1] = 0xCEu;
    frameBuf[2] = 0x31u;
    frameBuf[3] = 0x10u;                 /* Ver v1.0 */
    frameBuf[4] = 0x02u;                 /* BizID */
    frameBuf[5] = use_encrypt ? 0xC0u : 0x80u; /* ACK_Req + ENC */
    frameBuf[6] = seq;
    frameBuf[7] = 0x20u;                 /* Opcode 0x2010 (BE) */
    frameBuf[8] = 0x10u;

    if(use_encrypt)
    {
#if (BYD_TOUCH_CRYPTO_ENABLE)
    #if (BYD_TOUCH_AES_GCM_ENABLE)
        /* AES-256-GCM: IV(0x23)|12B + TAG(0x24)|16B + CIPHER(0x25)|N */
        {
            uint8_t gcm_iv[12], gcm_tag[16];
            uint8_t gcm_cipher[32];
            uint16_t tlv_off = 11u;

            cipherLen = touch_event_encrypt_gcm(tv, outLen, gcm_iv, gcm_tag, gcm_cipher);

            /* IV TLV */
            frameBuf[tlv_off] = TOUCH_TLV_IV;
            touch_write_be16(&frameBuf[tlv_off + 1], 12u);
            tmos_memcpy(&frameBuf[tlv_off + 3], gcm_iv, 12u);
            tlv_off += 15u;

            /* TAG TLV */
            frameBuf[tlv_off] = TOUCH_TLV_TAG;
            touch_write_be16(&frameBuf[tlv_off + 1], 16u);
            tmos_memcpy(&frameBuf[tlv_off + 3], gcm_tag, 16u);
            tlv_off += 19u;

            /* CIPHER TLV */
            frameBuf[tlv_off] = TOUCH_TLV_CIPHER;
            touch_write_be16(&frameBuf[tlv_off + 1], cipherLen);
            tmos_memcpy(&frameBuf[tlv_off + 3], gcm_cipher, cipherLen);
            tlv_off += 3u + cipherLen;

            payloadLen = (uint16_t)(tlv_off - 11u + 2u); /* all TLVs + CRC(2) */
            touch_write_be16(&frameBuf[9], payloadLen);
            crc = touch_crc16_modbus(&frameBuf[11], (uint16_t)(tlv_off - 11u));
            touch_write_be16(&frameBuf[tlv_off], crc);
            frameLen = (uint16_t)(tlv_off + 3u); /* +3 for tail: CRC(2) + 0x4E(1) */
        }
    #else
        /* AES-128-ECB: CIPHER(0x25) only */
        cipherLen = touch_event_encrypt_ecb(tv, outLen, cipher);

        frameBuf[11] = 0x25u;
        touch_write_be16(&frameBuf[12], cipherLen);
        tmos_memcpy(&frameBuf[14], cipher, cipherLen);

        payloadLen = (uint16_t)(3u + cipherLen + 2u); /* TLV(3) + cipher + CRC(2) */
        touch_write_be16(&frameBuf[9], payloadLen);
        crc = touch_crc16_modbus(&frameBuf[11], (uint16_t)(3u + cipherLen));
        touch_write_be16(&frameBuf[14 + cipherLen], crc);
        frameLen = (uint16_t)(17u + cipherLen);
    #endif
#endif
    }
    else
    {
        payloadLen = (uint16_t)(outLen + 2u); /* TV + CRC */
        touch_write_be16(&frameBuf[9], payloadLen);
        for(i = 0; i < outLen; i++)
            frameBuf[11 + i] = tv[i];
        crc = touch_crc16_modbus(&frameBuf[11], outLen);
        touch_write_be16(&frameBuf[11 + outLen], crc);
        frameLen = (uint16_t)(14u + outLen);
    }
    frameBuf[frameLen - 1u] = 0x4Eu;

    PRINT("EVENT frame notify: seq=%u len=%u tv_len=%u enc=%u crc=0x%04X\n",
          (unsigned)seq, (unsigned)frameLen, (unsigned)outLen, (unsigned)use_encrypt, (unsigned)crc);
    { uint16_t _i; PRINT("EVENT frame hex: "); for(_i=0;_i<frameLen;_i++) PRINT("%02X",frameBuf[_i]); PRINT("\n"); }
    EVENT_Char3Notify(frameBuf, frameLen);
}

void Peripheral_SetTouchSlideData(uint8_t direction, uint8_t steps)
{
    g_touchSlideDirection = direction;
    if(steps < 1u)
        steps = 1u;
    else if(steps > 5u)
        steps = 5u;
    g_touchSlideSteps = steps;
}

/*===========================================================================
 * BLE 框架 / TMOS 事件处理 / GAP 连接管理
 *===========================================================================*/

// GAP Role Callbacks
static gapRolesCBs_t Peripheral_PeripheralCBs = {
    peripheralStateNotificationCB, // Profile State Change Callbacks
    NULL,                          // When a valid RSSI is read from controller (not used by application)
    NULL};

// GAP Bond Manager Callbacks
static gapBondCBs_t Peripheral_BondMgrCBs = {
    NULL, // Passcode callback (not used by application)
    NULL  // Pairing / Bonding state Callback (not used by application)
};

// Simple GATT Profile Callbacks
static OTAProfileCBs_t Peripheral_OTA_IAPProfileCBs = {
    OTA_IAPReadDataComplete, // Charactersitic value change callback
    OTA_IAPWriteData
};

// Callback when the connection parameteres are updated.
void PeripheralParamUpdate(uint16_t connInterval, uint16_t connSlaveLatency, uint16_t connTimeout);

gapRolesParamUpdateCB_t PeripheralParamUpdate_t = NULL;


// Simple GATT Profile Callbacks
static OTACBs_t Peripheral_OTACBs = {
       OTAChangeCB // Characteristic value change callback
};

static EVENTCBs_t Peripheral_EVENTCBs = {
       EVENTChangeCB // Characteristic value change callback
};

static MODEGROUP1CBs_t Peripheral_MODEGROUP1CBs = {
       MODEGROUP1ChangeCB // Characteristic value change callback
};

static MODESTATE1CBs_t Peripheral_MODESTATE1CBs = {
       MODESTATE1ChangeCB // Characteristic value change callback
};
/*********************************************************************
 * PUBLIC FUNCTIONS
 */

/*********************************************************************
 * @fn      Peripheral_Init
 *
 * @brief   Initialization function for the Peripheral App Task.
 *          This is called during initialization and should contain
 *          any application specific initialization (ie. hardware
 *          initialization/setup, table initialization, power up
 *          notificaiton ... ).
 *
 * @param   task_id - the ID assigned by TMOS.  This ID should be
 *                    used to send messages and set timers.
 *
 * @return  none
 */
void Peripheral_Init()
{
    Peripheral_TaskID = TMOS_ProcessEventRegister(Peripheral_ProcessEvent);

    /* Early boot diagnostics: reset reason / watchdog control / current image flag */
    PRINT("APP BOOT: reset_status=0x%02X reset_flag=%u wdog_ctrl=0x%02X curr_image=%u\n",
          (unsigned)R8_RESET_STATUS,
          (unsigned)(R8_RESET_STATUS & RB_RESET_FLAG),
          (unsigned)R8_RST_WDOG_CTRL,
          (unsigned)CurrImageFlag);

#if (BYD_TOUCH_CRYPTO_ENABLE)
#if (BYD_TOUCH_CRYPTO_SELFTEST_ENABLE)
    touch_crypto_selftest();
#endif
#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)
    if(touch_crypto_precompute_ephemeral(&g_touchCrypto))
    {
        PRINT("TOUCH CRYPTO: ephemeral keypair pre-generated at boot\n");
        g_ephemeralPrecomputed = 1u;
    }
    else
        PRINT("TOUCH CRYPTO: pre-generate failed at boot\n");

    if(touch_crypto_cache_ltsk_pubkey(&g_touchCrypto, g_touchDevLtskD))
        PRINT("TOUCH CRYPTO: LTSK pubkey pre-cached at boot\n");
    else
        PRINT("TOUCH CRYPTO: LTSK cache failed at boot\n");

    PRINT("TOUCH CRYPTO: starting k*G pre-compute...\n");
    if(ecc_precompute_kG())
        PRINT("TOUCH CRYPTO: k*G pre-computed at boot (fast ECDSA ready)\n");
    else
        PRINT("TOUCH CRYPTO: k*G pre-compute failed at boot\n");

    /* 启动 CRC 周期性检测（每秒检查一次缓存完整性） */
    tmos_start_task(Peripheral_TaskID, ECC_CRC_CHECK_EVT, 1000u);
#endif
#endif

    // Setup the GAP Peripheral Role Profile
    {
        // For other hardware platforms, device starts advertising upon initialization
        uint8_t initial_advertising_enable = TRUE;

        // Set the GAP Role Parameters
        GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(uint8_t), &initial_advertising_enable);
        GAPRole_SetParameter(GAPROLE_SCAN_RSP_DATA, sizeof(scanRspData), scanRspData);
        GAPRole_SetParameter(GAPROLE_ADVERT_DATA, sizeof(advertData), advertData);
    }

    // Set advertising interval
    {
        uint16_t advInt = DEFAULT_ADVERTISING_INTERVAL;

        GAP_SetParamValue(TGAP_DISC_ADV_INT_MIN, advInt);
        GAP_SetParamValue(TGAP_DISC_ADV_INT_MAX, advInt);
    }

    // Setup the GAP Bond Manager
  {
      uint32_t passkey = 0; // passkey "000000"
        uint8_t pairMode = GAPBOND_PAIRING_MODE_WAIT_FOR_REQ; // helan GAPBOND_PAIRING_MODE_WAIT_FOR_REQ;
      uint8_t  mitm = FALSE;
      uint8_t  bonding = FALSE;
      uint8_t  ioCap = GAPBOND_IO_CAP_NO_INPUT_NO_OUTPUT;//GAPBOND_IO_CAP_DISPLAY_ONLY;
      
        GAPBondMgr_SetParameter(GAPBOND_PERI_DEFAULT_PASSCODE, sizeof(uint32_t), &passkey);
        GAPBondMgr_SetParameter(GAPBOND_PERI_PAIRING_MODE, sizeof(uint8_t), &pairMode);
        GAPBondMgr_SetParameter(GAPBOND_PERI_MITM_PROTECTION, sizeof(uint8_t), &mitm);
        GAPBondMgr_SetParameter(GAPBOND_PERI_IO_CAPABILITIES, sizeof(uint8_t), &ioCap);
        GAPBondMgr_SetParameter(GAPBOND_PERI_BONDING_ENABLED, sizeof(uint8_t), &bonding);
    }


    DevInfo_AddService();
    DevInfoService_InitSerialNumber();  // Initialize Serial Number with BLE MAC address
    OTA_AddService(GATT_ALL_SERVICES);
    EVENT_AddService(GATT_ALL_SERVICES);
    MODEGROUP1_AddService(GATT_ALL_SERVICES);
    MODESTATE1_AddService(GATT_ALL_SERVICES);
    OTAProfile_AddService(GATT_ALL_SERVICES);

    // Set the GAP Characteristics
    GGS_SetParameter(GGS_DEVICE_NAME_ATT, GAP_DEVICE_NAME_LEN, attDeviceName);

    // 初始化特性000D（车机自定义名称）为设备名称
    uint8_t customName[MODEGROUP1_CHAR1_LEN];
    MODEGROUP1_GetParameter(MODEGROUP1_CHAR1, customName);

    // 如果特性000D为空，则设置为默认设备名称
    if(customName[0] == 0)
    {
        MODEGROUP1_SetParameter(MODEGROUP1_CHAR1, strlen((char *)attDeviceName), attDeviceName);
    }

    // 同步特性000D到设备名称
    MODEGROUP1_GetParameter(MODEGROUP1_CHAR1, customName);
    GGS_SetParameter(GGS_DEVICE_NAME_ATT, strlen((char *)customName), customName);

//////////////////////////////////////////////////////////////////////
    ModeControl_Init();
    /* BYD OTA: init protocol state, bind task for ERASE/PARSE events, register CHAR2 notify */
    BYD_OTA_Init();
    BYD_OTA_SetTaskId(Peripheral_TaskID);

    /* 从 DataFlash 恢复自定义名称（ModeControl_Init 内部已调用 LoadState） */
    {
        uint8_t flashName[MODEGROUP1_CHAR1_LEN];
        uint8_t nameLen = 0;
        ModeControl_GetCustomName(flashName, &nameLen);
        if(nameLen > 0u)
        {
            MODEGROUP1_SetParameter(MODEGROUP1_CHAR1, nameLen, flashName);
            GGS_SetParameter(GGS_DEVICE_NAME_ATT, nameLen, flashName);
            /* 更新扫描响应 */
            if(nameLen > 26u)
            {
                nameLen = 26u;
                while(nameLen > 0u && (flashName[nameLen - 1u] & 0xC0u) == 0x80u)
                    nameLen--;
            }
            scanRspData[0] = nameLen + 1u;
            tmos_memcpy(&scanRspData[2], flashName, nameLen);
            scanRspData[nameLen + 2u] = 0x02;
            scanRspData[nameLen + 3u] = GAP_ADTYPE_POWER_LEVEL;
            scanRspData[nameLen + 4u] = 4;
            GAPRole_SetParameter(GAPROLE_SCAN_RSP_DATA, sizeof(scanRspData), scanRspData);
            PRINT("Custom name restored from flash: %s\n", flashName);
        }
    }

//////////////////////////////////////////////////////////////////////
    OTA_RegisterAppCBs(&Peripheral_OTACBs);
    BYD_OTA_RegisterNotify(OTA_Char2Notify);
    EVENT_RegisterAppCBs(&Peripheral_EVENTCBs);
    MODEGROUP1_RegisterAppCBs(&Peripheral_MODEGROUP1CBs);
    MODESTATE1_RegisterAppCBs(&Peripheral_MODESTATE1CBs);
    //  Register callback with OTAGATTprofile
    OTAProfile_RegisterAppCBs(&Peripheral_OTA_IAPProfileCBs);

    // Setup a delayed profile startup
    tmos_set_event(Peripheral_TaskID, SBP_START_DEVICE_EVT);

    /* A/B 双分区回滚：启动 5 秒验证通过定时器
     * 如果当前分区 bootable=1 且 successful=0（正在验证），
     * 5 秒后标记 successful=1，表示新固件运行正常。
     * 必须在所有初始化完成后启动，避免初始化过程中死机导致误判。 */
    {
        OTADataFlashInfo_t info;
        uint8_t cur_flag;
        uint8_t cur_bootable, cur_successful;

        EEPROM_READ(OTA_DATAFLASH_ADD, &info, sizeof(OTADataFlashInfo_t));

        /* CRC16 校验 */
        {
            uint16_t calc_crc = crc16_calc((const uint8_t *)&info, sizeof(OTADataFlashInfo_t) - 2);
            if(calc_crc != info.Crc16)
            {
                PRINT("OTA VERIFY: DataFlash CRC mismatch calc=0x%04X stored=0x%04X, skip timer\n",
                      calc_crc, info.Crc16);
                return;  /* Peripheral_Init 中没有 events 参数 */
            }
        }

        cur_flag = info.ActiveFlag;
        cur_bootable = (cur_flag == PART_FLAG_A) ? (info.Bootable & PART_FLAG_A) : (info.Bootable & PART_FLAG_B);
        cur_successful = (cur_flag == PART_FLAG_A) ? (info.Successful & PART_FLAG_A) : (info.Successful & PART_FLAG_B);

        /* 当前分区 bootable=1 且 successful=0 → 正在验证，启动 5 秒定时器 */
        if(cur_bootable && !cur_successful)
        {
            PRINT("OTA VERIFY: Active=0x%02X bootable but not successful, start 5s timer\n", cur_flag);
            tmos_start_task(Peripheral_TaskID, OTA_VERIFY_PASS_EVT, 5000);
            ota_rollback_test_schedule_if_needed(cur_flag, cur_bootable, cur_successful);
        }
    }
}

void PeripheralParamUpdate(uint16_t connInterval, uint16_t connSlaveLatency, uint16_t connTimeout)
{
    PRINT("update %d %d %d \n", connInterval, connSlaveLatency, connTimeout);
}

/*********************************************************************
 * @fn      Peripheral_ProcessEvent
 *
 * @brief   Peripheral Application Task event processor.  This function
 *          is called to process all events for the task.  Events
 *          include timers, messages and any other user defined events.
 *
 * @param   task_id  - The TMOS assigned task ID.
 * @param   events - events to process.  This is a bit map and can
 *                   contain more than one event.
 *
 * @return  events not processed
 */
uint16_t Peripheral_ProcessEvent(uint8_t task_id, uint16_t events)
{
    if(events & SYS_EVENT_MSG)
    {
        uint8_t *pMsg;

        if((pMsg = tmos_msg_receive(Peripheral_TaskID)) != NULL)
        {
            Peripheral_ProcessTMOSMsg((tmos_event_hdr_t *)pMsg);
            // Release the TMOS message
            tmos_msg_deallocate(pMsg);
        }
        // return unprocessed events
        return (events ^ SYS_EVENT_MSG);
    }

    if(events & SBP_START_DEVICE_EVT)
    {
        // Start the Device
        GAPRole_PeripheralStartDevice(Peripheral_TaskID, &Peripheral_BondMgrCBs, &Peripheral_PeripheralCBs);
        return (events ^ SBP_START_DEVICE_EVT);
    }

    if(events & BYD_OTA_ERASE_EVT)
    {
        /* BYD OTA: erase one block per task tick; re-arm event until completed */
        if(BYD_OTA_ProcessEraseEvent())
            BYD_OTA_ArmEraseEvent();
        return (events ^ BYD_OTA_ERASE_EVT);
    }

    if(events & BYD_OTA_PARSE_EVT)
    {
        /* BYD OTA: frame assembly, CRC, flash write, and response in task context */
        BYD_OTA_ProcessParseEvent();
        return (events ^ BYD_OTA_PARSE_EVT);
    }

    if(events & MODEGROUP1_FANOUT_NOTIFY_EVT)
    {
        modegroup1_fanout_notify_step();
        return (events ^ MODEGROUP1_FANOUT_NOTIFY_EVT);
    }

    if(events & BYD_STATE2_CONNECT_SYNC_EVT)
    {
#if (BYD_STATE2_SYNC_NOTIFY_ENABLE)
        uint8_t needRetry = 0u;
        if(peripheralConnList.connHandle != INVALID_CONNHANDLE)
        {
            /* CHAR3 (State2 sync) CCCD polling */
            if(!g_connectSyncSent)
            {
                uint16_t cccd = MODESTATE1_GetChar3NotifyCfg(peripheralConnList.connHandle);
                if(cccd & GATT_CLIENT_CFG_NOTIFY)
                {
                    BYD_TLOG_STATE2("State2 connect notify: CHAR3 CCCD ready, send one full sync\n");
                    /* Connect-time requirement: only one full State2 notify (0x0018), no 6-param fanout. */
                    notify_state2_sync_snapshot(0x00);
                    g_connectSyncSent = 1u;
                }
                else
                {
                    g_connectSyncCheckCnt++;
                    if((g_connectSyncCheckCnt <= 5u) || ((g_connectSyncCheckCnt % 20u) == 0u))
                    {
                        BYD_TLOG_STATE2("State2 connect notify wait CCCD: cfg=0x%04X try=%u\n",
                              (unsigned)cccd,
                              (unsigned)g_connectSyncCheckCnt);
                    }
                    needRetry = 1u;
                }
            }
            /* CHAR1 (Virtual Button) CCCD polling */
            if(!g_connectChar1SyncSent)
            {
                uint16_t cccd1 = MODESTATE1_GetChar1NotifyCfg(peripheralConnList.connHandle);
                if(cccd1 & GATT_CLIENT_CFG_NOTIFY)
                {
                    uint8_t vb = frame.payload.sleep_switch & 0x01;
                    MODESTATE1_Char1Notify(&vb, 1);
                    g_connectChar1SyncSent = 1u;
                    BYD_TLOG_STATE2("CHAR1 connect sync: CCCD ready, sent sleep_switch=%u\n", (unsigned)vb);
                }
                else
                {
                    needRetry = 1u;
                }
            }
            if(needRetry)
            {
                tmos_start_task(Peripheral_TaskID, BYD_STATE2_CONNECT_SYNC_EVT, BYD_STATE2_CONNECT_SYNC_CHECK_DELAY_MS);
            }
        }
#endif
        return (events ^ BYD_STATE2_CONNECT_SYNC_EVT);
    }

    if(events & STATE2_DEFERRED_SYNC_EVT)
    {
#if (BYD_STATE2_SYNC_NOTIFY_ENABLE)
        /* TMOS_GetSystemClock() returns 625us ticks; convert cooling interval to ticks */
        #define STATE2_COOLING_TICKS  MS1_TO_SYSTEM_TIME(STATE2_MIN_INTERVAL_MS) /* 250ms → 400 ticks */
        uint32_t now = TMOS_GetSystemClock();
        uint32_t elapsed_ticks = now - g_state2LastSendTick;
        BOOL cooling = (elapsed_ticks < STATE2_COOLING_TICKS);

        if(g_state2DeferredPending)
        {
            g_state2DeferredPending = 0u;
            if(cooling)
            {
                /* Cooling active → coalesce, reschedule for when cooling expires */
                uint32_t remain_ticks = STATE2_COOLING_TICKS - elapsed_ticks;
                uint16_t remain_ms = (uint16_t)(remain_ticks * SYSTEM_TIME_MICROSEN / 1000u);
                if(remain_ms == 0u) remain_ms = 1u;
                g_state2Coalesced = 1u;
                PRINT("[S2] coalesced, elap=%lu, resched %ums\n",
                      (unsigned long)elapsed_ticks, (unsigned)remain_ms);
                tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, remain_ms);
            }
            else
            {
                /* Cooling expired → send now */
                g_state2Coalesced = 0u;
                PRINT("[S2] send now\n");
                notify_state2_sync_snapshot(0x01);
                g_state2LastSendTick = TMOS_GetSystemClock();
            }
        }
        else if(g_state2Coalesced && !cooling)
        {
            if(g_state2DeferredPending)
            {
                /* New ChangeCB arrived during cooling — skip stale re-send,
                 * let the pending task send the latest data instead */
                g_state2Coalesced = 0u;
                PRINT("[S2] skip stale coalesced, pending=1\n");
            }
            else
            {
                /* Cooling expired and coalesced data pending → re-send */
                g_state2Coalesced = 0u;
                PRINT("[S2] re-send coalesced\n");
                notify_state2_sync_snapshot(0x01);
                g_state2LastSendTick = TMOS_GetSystemClock();
            }
        }
        else if(cooling)
        {
            /* Still cooling — if coalesced data pending, reschedule for when cooling expires */
            if(g_state2Coalesced)
            {
                uint32_t remain_ticks = STATE2_COOLING_TICKS - elapsed_ticks;
                uint16_t remain_ms = (uint16_t)(remain_ticks * SYSTEM_TIME_MICROSEN / 1000u);
                if(remain_ms == 0u) remain_ms = 1u;
                PRINT("[S2] cooling, %lums left, resched\n", (unsigned long)remain_ms);
                tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, remain_ms);
            }
        }
        else
        {
            /* Idle: cooling expired, no coalesced data, no pending */
            PRINT("[S2] idle\n");
        }
#endif
        return (events ^ STATE2_DEFERRED_SYNC_EVT);
    }

    if(events & STATE_SAVE_DEFERRED_EVT)
    {
        if(g_stateSaveDeferredPending)
        {
            /* Normal deferred save request from a CHAR write */
            g_stateSaveDeferredPending = 0u;
            if(g_saveCoolingActive)
            {
                /* Minimum interval active → coalesce, reschedule for when cooling expires */
                g_saveCoalesced = 1u;
                PRINT("[SAVE] DEFERRED_EVT: coalesced (cooling %ums)\n",
                      (unsigned)SAVE_MIN_INTERVAL_MS);
                tmos_start_task(Peripheral_TaskID, STATE_SAVE_DEFERRED_EVT, SAVE_MIN_INTERVAL_MS);
            }
            else
            {
                /* Not in cooling → save now, then enter cooling period */
                g_saveCoalesced = 0u;
                PRINT("[SAVE] DEFERRED_EVT: save (cooling start)\n");
                ModeControl_SaveState();
                PRINT("[SAVE] DEFERRED_EVT: SaveState done\n");
                g_saveCoolingActive = 1u;
                tmos_start_task(Peripheral_TaskID, STATE_SAVE_DEFERRED_EVT, SAVE_MIN_INTERVAL_MS);
            }
        }
        else if(g_saveCoalesced && !g_saveCoolingActive)
        {
            /* Cooling expired and coalesced data pending → save latest state once */
            g_saveCoalesced = 0u;
            PRINT("[SAVE] DEFERRED_EVT: re-save coalesced\n");
            ModeControl_SaveState();
            PRINT("[SAVE] DEFERRED_EVT: SaveState done\n");
            g_saveCoolingActive = 1u;
            tmos_start_task(Peripheral_TaskID, STATE_SAVE_DEFERRED_EVT, SAVE_MIN_INTERVAL_MS);
        }
        else
        {
            /* Cooling expired */
            if(g_saveCoalesced)
            {
                /* Coalesced data pending → save once */
                g_saveCoalesced = 0u;
                g_saveCoolingActive = 0u;
                PRINT("[SAVE] DEFERRED_EVT: re-save coalesced\n");
                ModeControl_SaveState();
                PRINT("[SAVE] DEFERRED_EVT: SaveState done\n");
            }
            else
            {
                /* No coalesced data → clear cooling */
                g_saveCoolingActive = 0u;
            }
        }
        events &= ~STATE_SAVE_DEFERRED_EVT;
    }

    /* Echo notify — deferred send outside GATT callback to avoid blePending.
     * Queue-based: process all pending entries (depth=CHAR_ECHO_QUEUE_SIZE). */
    if(events & CHAR_ECHO_DEFERRED_EVT)
    {
        uint8_t qi;
        for(qi = 0u; qi < CHAR_ECHO_QUEUE_SIZE; qi++)
        {
            if(!g_charEchoQueue[qi].pending)
                continue;
            uint8_t which = g_charEchoQueue[qi].which;
            uint8_t is_modestate1 = which & ECHO_MODESTATE1_FLAG;
            which &= ~ECHO_MODESTATE1_FLAG;
            g_charEchoQueue[qi].pending = 0u;
            PRINT("[ECHO] send: slot=%u which=0x%02X len=%u svc=%s\n",
                  (unsigned)qi, (unsigned)which, (unsigned)g_charEchoQueue[qi].len,
                  is_modestate1 ? "MS1" : "MG1");
            bStatus_t st = FAILURE;
            if(is_modestate1)
            {
                if(which == MODESTATE1_CHAR1)
                    MODESTATE1_Char1Notify(g_charEchoQueue[qi].data, g_charEchoQueue[qi].len);
                else if(which == MODESTATE1_CHAR3)
                    MODESTATE1_Char3Notify(g_charEchoQueue[qi].data, g_charEchoQueue[qi].len);
                else if(which == MODESTATE1_CHAR5)
                    MODESTATE1_Char5Notify(g_charEchoQueue[qi].data, g_charEchoQueue[qi].len);
                else if(which == MODESTATE1_CHAR6)
                    MODESTATE1_Char6Notify(g_charEchoQueue[qi].data, g_charEchoQueue[qi].len);
                else { PRINT("[ECHO] unknown MS1 which=0x%02X\n", (unsigned)which); }
                st = SUCCESS;  /* void fn, errors logged internally */
            }
            else
            {
                st = modegroup1_notify_by_which(which,
                                                g_charEchoQueue[qi].data,
                                                g_charEchoQueue[qi].len);
            }
            if(st != SUCCESS)
                PRINT("[ECHO] send failed: st=0x%02X which=0x%02X slot=%u\n",
                      (unsigned)st, (unsigned)g_charEchoQueue[qi].which, (unsigned)qi);
        }
        events &= ~CHAR_ECHO_DEFERRED_EVT;
    }

    /* WCH 原厂 OTA IAP：与 11 示例工程 OTA_FLASH_ERASE_EVT 逻辑一致（未完成时 return(events) 保持事件位） */
    if(events & OTA_FLASH_ERASE_EVT)
    {
        uint8_t status;

        PRINT("ERASE:%08x num:%d\r\n", (int)(EraseAdd + EraseBlockCnt * FLASH_BLOCK_SIZE), (int)EraseBlockCnt);
        status = FLASH_ROM_ERASE(EraseAdd + EraseBlockCnt * FLASH_BLOCK_SIZE, FLASH_BLOCK_SIZE);

        if(status != SUCCESS)
        {
            OTA_IAP_SendCMDDealSta(status);
            return (events ^ OTA_FLASH_ERASE_EVT);
        }

        EraseBlockCnt++;

        if(EraseBlockCnt >= EraseBlockNum)
        {
            PRINT("ERASE Complete\r\n");
            OTA_IAP_SendCMDDealSta(status);
            return (events ^ OTA_FLASH_ERASE_EVT);
        }

        return (events);
    }

    if(events & TOUCH_CRYPTO_HANDSHAKE_EVT)
    {
#if (BYD_TOUCH_CRYPTO_ENABLE)
        if(g_handshakePending)
        {
            g_handshakePending = 0u;
            {
                uint16_t curMtu = ATT_MTU_SIZE;
                if(peripheralConnList.connHandle != GAP_CONNHANDLE_INIT &&
                   peripheralConnList.connHandle != INVALID_CONNHANDLE)
                {
                    uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
                    if(m >= ATT_MTU_SIZE)
                        curMtu = m;
                }
                PRINT("EVENT async handshake: seq=%u payload_len=%u current_mtu=%u max_write=%u\n",
                      (unsigned)g_handshakeSeq, (unsigned)g_handshakePayloadLen,
                      (unsigned)curMtu, (unsigned)(curMtu - 3u));
            }
            touch_send_dev_auth_resp(g_handshakeSeq); /* GW_INIT_CHL → DEV_AUTH_RESP */
        }
#endif
        return (events ^ TOUCH_CRYPTO_HANDSHAKE_EVT);
    }

#if (BYD_TOUCH_GCM_TEST_TRIGGER)
    if(events & TOUCH_GCM_TEST_EVT)
    {
        if(g_gcmTestCount > 0u && g_touchSecureReady &&
           peripheralConnList.connHandle != INVALID_CONNHANDLE)
        {
            uint8_t val = (uint8_t)(4u - g_gcmTestCount); /* 1, 2, 3 */
            PRINT("GCM TEST: sending SlideUp val=%u (remaining=%u)\n",
                  (unsigned)val, (unsigned)g_gcmTestCount);
            Peripheral_ReportTouchEvent(TOUCH_EVENT_SLIDE_UP, val);
            g_gcmTestCount--;
            if(g_gcmTestCount > 0u)
                tmos_start_task(Peripheral_TaskID, TOUCH_GCM_TEST_EVT, 500u);
        }
        return (events ^ TOUCH_GCM_TEST_EVT);
    }
#endif

    /* ECC k*G 预计算异步重算 */
    if(events & ECC_PRECOMPUTE_EVT)
    {
#if (BYD_TOUCH_CRYPTO_ENABLE) && (BYD_TOUCH_WCH_CRYPTO_ENABLE)
        static uint8_t g_precomputeRunning = 0;
        if(!g_precomputeRunning)
        {
            g_precomputeRunning = 1;
            if(ecc_precompute_kG())
            {
                PRINT("ECC PRECOMPUTE: OK crc=0x%04X\n", (unsigned)g_cached_crc);
                g_precomputeTrigger = 0;  /* 仅成功时清除，失败时保留由 CRC_CHECK 重试 */
            }
            else
            {
                PRINT("ECC PRECOMPUTE: FAIL (trigger=0x%02X, will retry)\n",
                      (unsigned)g_precomputeTrigger);
            }
            g_precomputeRunning = 0;
        }
#endif
        return (events ^ ECC_PRECOMPUTE_EVT);
    }

    /* ECC CRC 周期性检测（每秒一次） */
    if(events & ECC_CRC_CHECK_EVT)
    {
#if (BYD_TOUCH_CRYPTO_ENABLE) && (BYD_TOUCH_WCH_CRYPTO_ENABLE)
        /* 缓存无效且无其他触发源时启动重算（兜底）。
         * HANDSHAKE/DISCONNECT 已直接启动 ECC_PRECOMPUTE_EVT，
         * 此处仅覆盖它们遗漏的场景（tmos 队列满、ecc_precompute_kG 失败等）。 */
        if(!g_cache_valid && !g_precomputeTrigger)
        {
            PRINT("ECC CRC CHECK: cache invalid, starting precompute\n");
            g_precomputeTrigger = PRECOMPUTE_TRIGGER_CRC_CHECK;
            tmos_start_task(Peripheral_TaskID, ECC_PRECOMPUTE_EVT, 0u);
        }
        /* 重新启动 1 秒定时器（在守卫内，加密禁用时不空转） */
        tmos_start_task(Peripheral_TaskID, ECC_CRC_CHECK_EVT, 1000u);
#endif
        return (events ^ ECC_CRC_CHECK_EVT);
    }

    /* AUTH_RESP 超时重发 */
    if(events & AUTH_RESP_RETRY_EVT)
    {
#if (BYD_TOUCH_CRYPTO_ENABLE)
        PRINT("AUTH RESP RETRY: EVT fired! len=%u count=%u max=%u\n",
              (unsigned)g_authRespRetryLen, (unsigned)g_authRespRetryCount, (unsigned)AUTH_RESP_RETRY_MAX);
        if(g_authRespRetryLen > 0u && g_authRespRetryCount < AUTH_RESP_RETRY_MAX)
        {
            g_authRespRetryCount++;
            PRINT("AUTH RESP RETRY: timeout, resending (attempt %u/%u, len=%u)\n",
                  (unsigned)(g_authRespRetryCount + 1u),
                  (unsigned)(AUTH_RESP_RETRY_MAX + 1u),
                  (unsigned)g_authRespRetryLen);
            EVENT_Char3Notify(g_authRespRetryBuf, g_authRespRetryLen);
            uint8_t ret = tmos_start_task(Peripheral_TaskID, AUTH_RESP_RETRY_EVT, AUTH_RESP_RETRY_TIMEOUT);
            PRINT("AUTH RESP RETRY: next timer ret=%u\n", (unsigned)ret);
        }
        else
        {
            PRINT("AUTH RESP RETRY: max retries reached or no data, giving up\n");
            g_authRespRetryLen = 0;
            g_authRespRetryCount = 0;
        }
#endif
        return (events ^ AUTH_RESP_RETRY_EVT);
    }

    /* A/B 双分区回滚：5 秒验证通过标记 */
    if(events & OTA_ROLLBACK_TEST_EVT)
    {
#if (OTA_ROLLBACK_TEST_ENABLE)
        OTADataFlashInfo_t info;
        uint8_t cur_flag;
        uint8_t cur_bootable, cur_successful;

        EEPROM_READ(OTA_DATAFLASH_ADD, &info, sizeof(OTADataFlashInfo_t));
        {
            uint16_t calc_crc = crc16_calc((const uint8_t *)&info, sizeof(OTADataFlashInfo_t) - 2);
            if(calc_crc != info.Crc16)
            {
                PRINT("OTA ROLLBACK TEST: DataFlash CRC mismatch, skip forced reset\n");
                return (events ^ OTA_ROLLBACK_TEST_EVT);
            }
        }

        cur_flag = info.ActiveFlag;
        cur_bootable = (cur_flag == PART_FLAG_A) ? (info.Bootable & PART_FLAG_A) : (info.Bootable & PART_FLAG_B);
        cur_successful = (cur_flag == PART_FLAG_A) ? (info.Successful & PART_FLAG_A) : (info.Successful & PART_FLAG_B);

        if(cur_bootable && !cur_successful && ota_rollback_test_target_match(cur_flag))
        {
            PRINT("OTA ROLLBACK TEST: force reset now (Active=0x%02X before 5s confirm)\n",
                  (unsigned)cur_flag);
            mDelaymS(10);
            SYS_ResetExecute();
        }
        else
        {
            PRINT("OTA ROLLBACK TEST: skip, state changed (Active=0x%02X Boot=0x%02X OK=0x%02X)\n",
                  (unsigned)cur_flag, (unsigned)info.Bootable, (unsigned)info.Successful);
        }
#endif
        return (events ^ OTA_ROLLBACK_TEST_EVT);
    }

    if(events & OTA_VERIFY_PASS_EVT)
    {
        OTADataFlashInfo_t info;
        uint8_t cur_flag;
        uint8_t cur_bootable, cur_successful;

        EEPROM_READ(OTA_DATAFLASH_ADD, &info, sizeof(OTADataFlashInfo_t));

        /* CRC16 校验 */
        {
            uint16_t calc_crc = crc16_calc((const uint8_t *)&info, sizeof(OTADataFlashInfo_t) - 2);
            if(calc_crc != info.Crc16)
            {
                PRINT("OTA VERIFY: DataFlash CRC mismatch, skip\n");
                return (events ^ OTA_VERIFY_PASS_EVT);
            }
        }

        cur_flag = info.ActiveFlag;
        cur_bootable = (cur_flag == PART_FLAG_A) ? (info.Bootable & PART_FLAG_A) : (info.Bootable & PART_FLAG_B);
        cur_successful = (cur_flag == PART_FLAG_A) ? (info.Successful & PART_FLAG_A) : (info.Successful & PART_FLAG_B);

        /* 当前分区 bootable=1 且 successful=0 → 标记 successful=1 */
        if(cur_bootable && !cur_successful)
        {
            PRINT("OTA VERIFY: 5s passed, mark successful (Active=0x%02X)\n", cur_flag);
            if(cur_flag == PART_FLAG_A)
                info.Successful |= PART_FLAG_A;
            else
                info.Successful |= PART_FLAG_B;
            info.BootCount = 0;

            /* 读-改-写 DataFlash（含 CRC16） */
            {
                uint8_t page_buf[EEPROM_PAGE_SIZE];
                uint32_t page_start = OTA_DATAFLASH_ADD & ~(EEPROM_PAGE_SIZE-1);
                uint32_t df_offset = OTA_DATAFLASH_ADD & (EEPROM_PAGE_SIZE-1);

                /* 计算 CRC16 */
                info.Crc16 = crc16_calc((const uint8_t *)&info, sizeof(OTADataFlashInfo_t) - 2);

                EEPROM_READ(page_start, page_buf, EEPROM_PAGE_SIZE);
                memcpy(page_buf + df_offset, &info, sizeof(OTADataFlashInfo_t));
                EEPROM_ERASE(page_start, EEPROM_PAGE_SIZE);
                EEPROM_WRITE(page_start, page_buf, EEPROM_PAGE_SIZE);
            }
        }
        else
        {
            PRINT("OTA VERIFY: already successful or not bootable, skip\n");
        }
        return (events ^ OTA_VERIFY_PASS_EVT);
    }

    return 0;
}
/*********************************************************************
 * @fn      Peripheral_ProcessTMOSMsg
 *
 * @brief   Process an incoming task message.
 *
 * @param   pMsg - message to process
 *
 * @return  none
 */
static void Peripheral_ProcessTMOSMsg(tmos_event_hdr_t *pMsg)
{
    switch(pMsg->event)
    {
        case GATT_MSG_EVENT:
        {
            gattMsgEvent_t *pGattMsg = (gattMsgEvent_t *)pMsg;
            if(pGattMsg->method == ATT_EXCHANGE_MTU_RSP)
            {
                /* MTU exchange 响应的 connHandle 可能是 0x0000（INVALID），
                 * 用 peripheralConnList.connHandle 查询真实 MTU */
                uint16_t realHandle = peripheralConnList.connHandle;
                uint16_t newMtu = ATT_GetMTU(realHandle);
                if(newMtu > peripheralMTU)
                {
                    peripheralMTU = newMtu;
                    PRINT("BLE MTU updated: conn=0x%04X mtu=%u max_write=%u\n",
                          (unsigned)realHandle,
                          (unsigned)peripheralMTU,
                          (unsigned)(peripheralMTU - 3u));
                }
            }
            break;
        }
        case GAP_MSG_EVENT:
        {
            gapRoleEvent_t *pGapMsg = (gapRoleEvent_t *)pMsg;
            if(pGapMsg->gap.opcode == GAP_LINK_PARAM_UPDATE_EVENT)
            {
                uint16_t mtu_now = ATT_GetMTU(pGapMsg->linkUpdate.connectionHandle);
                PRINT("BLE PARAM: update result status=0x%02X conn=0x%04X interval=%u latency=%u timeout=%u mtu=%u max_write=%u\n",
                      (unsigned)pGapMsg->linkUpdate.status,
                      (unsigned)pGapMsg->linkUpdate.connectionHandle,
                      (unsigned)pGapMsg->linkUpdate.connInterval,
                      (unsigned)pGapMsg->linkUpdate.connLatency,
                      (unsigned)pGapMsg->linkUpdate.connTimeout,
                      (unsigned)mtu_now,
                      (unsigned)(mtu_now - 3u));
            }
            break;
        }
        default:
            break;
    }
}

/*********************************************************************
 * @fn      peripheralStateNotificationCB
 *
 * @brief   Notification from the profile of a state change.
 *
 * @param   newState - new state
 *
 * @return  none
 */
static void peripheralStateNotificationCB(gapRole_States_t newState, gapRoleEvent_t *pEvent)
{
    switch(newState)
    {
        case GAPROLE_STARTED:
            PRINT("Initialized..\n");
            break;

        case GAPROLE_ADVERTISING:
            PRINT("Advertising..\n");
            break;

        case GAPROLE_CONNECTED:
        {
            gapEstLinkReqEvent_t *event = (gapEstLinkReqEvent_t *)pEvent;
            uint16_t              conn_interval = 0;

            conn_interval = event->connInterval;
            PRINT("Connected.. \n");
            peripheralConnList.connHandle = event->connectionHandle;
            peripheralConnList.connInterval = event->connInterval;
            peripheralConnList.connSlaveLatency = event->connLatency;
            peripheralConnList.connTimeout = event->connTimeout;
            peripheralMTU = ATT_MTU_SIZE;
            {
                uint16_t m = ATT_GetMTU(event->connectionHandle);
                if(m >= ATT_MTU_SIZE)
                    peripheralMTU = m;
                PRINT("BLE link: conn=0x%04X interval=%u latency=%u timeout=%u mtu=%u max_write=%u\n",
                      (unsigned)event->connectionHandle,
                      (unsigned)event->connInterval,
                      (unsigned)event->connLatency,
                      (unsigned)event->connTimeout,
                      (unsigned)peripheralMTU,
                      (unsigned)(peripheralMTU - 3u));
                PRINT("⭐ CONN PARAMS: interval=%.1fms latency=%u supervision_timeout=%ums (raw=%u)\n",
                      event->connInterval * 1.25f,
                      (unsigned)event->connLatency,
                      event->connTimeout * 10,
                      (unsigned)event->connTimeout);
                PRINT("⭐ TIMEOUT ANALYSIS: crypto_handshake_max~7s, safety_margin=%ums\n",
                      (event->connTimeout * 10 > 7000) ? (unsigned)(event->connTimeout * 10 - 7000) : 0u);
                PRINT("APP Firmware Version: %s\n", devInfoFirmwareRev);
            }
#if (BYD_TOUCH_CRYPTO_ENABLE)
            g_touchSecureReady = 0u; /* 每次新连接清零，防止异常断连残留加密状态 */
#endif
            /* ATT Exchange MTU is a GATT client procedure; peripheral must not call GATT_ExchangeMTU (returns INVALIDPARAMETER).
             * Larger MTU depends on the central (车机) initiating exchange; use ATT_GetMTU() after negotiation. */
            /* Keep link even when MTU=23 for phone/app compatibility. */
            /* Ensure 0x0018 read returns current state right after link up. */
            refresh_state2_read_cache(0x00);
            /* 连接后等待 0x0018 CCCD 就绪，再单次发送全量同步。 */
            g_connectSyncSent = 0u;
            g_connectChar1SyncSent = 0u;
            g_connectSyncCheckCnt = 0u;
            tmos_start_task(Peripheral_TaskID, BYD_STATE2_CONNECT_SYNC_EVT, BYD_STATE2_CONNECT_SYNC_DELAY_MS);
#if (BYD_TOUCH_CRYPTO_ENABLE)
            touch_reset_handshake_state();
#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)
            if(g_ephemeralPrecomputed)
                PRINT("TOUCH CRYPTO: ephemeral keypair ready\n");
            else
                PRINT("TOUCH CRYPTO: ephemeral keypair not ready\n");
#endif
#endif
            /* Connection parameter update request is DISABLED on connect.
             * Two reasons:
             * 1) GAPRole_PeripheralConnParamUpdateReq blocks BLE stack in pending state,
             *    preventing notifications (DEV_AUTH_RESP) from being sent → disconnects.
             * 2) Even when accepted, car forces supervision_timeout=5s, rejecting our 50s
             *    request. A 5s timeout is too short for software ECDSA sign (~10s).
             *
             * The real fix: car side must increase supervision timeout to ≥20s.
             * Device-side connection param update cannot solve this. */
            break;
        }
        case GAPROLE_CONNECTED_ADV:
            PRINT("Connected Advertising..\n");
            break;
        case GAPROLE_WAITING:
        {
            if(pEvent != NULL && pEvent->linkTerminate.opcode == GAP_LINK_TERMINATED_EVENT)
            {
                const uint8_t r = pEvent->linkTerminate.reason;
                /* Core LL: 0x13=对端用户/主机发起的断开；0x16=本机主机发起的断开；0x08=监督超时。
                 * 从机收到的 0x13 通常表示主机(车机)侧先请求断开——与 UART 日志打印顺序无关。 */
                PRINT("BLE disconnect LL reason=0x%02X conn=0x%04X role=%u [%s]\n",
                      (unsigned)r,
                      (unsigned)pEvent->linkTerminate.connectionHandle,
                      (unsigned)pEvent->linkTerminate.connRole,
                      (r == 0x13u) ? "REMOTE(peer)" :
                      (r == 0x16u) ? "LOCAL(us)" :
                      (r == 0x08u) ? "SUPERVISION" : "?");
                PRINT("FINAL DISCONNECT: reason=0x%02X tag=%s conn=0x%04X\n",
                      (unsigned)r,
                      (r == 0x13u) ? "REMOTE(peer)" :
                      (r == 0x16u) ? "LOCAL(us)" :
                      (r == 0x08u) ? "SUPERVISION" : "?",
                      (unsigned)pEvent->linkTerminate.connectionHandle);
            }
            BYD_OTA_OnLinkDisconnected();
#if (BYD_TOUCH_CRYPTO_ENABLE)
            g_touchSecureReady = 0u; /* 断连后重置加密状态，允许下次连接重新握手 */
#endif

             peripheralConnList.connHandle = GAP_CONNHANDLE_INIT;
             peripheralConnList.connInterval = 0;
             peripheralConnList.connSlaveLatency = 0;
             peripheralConnList.connTimeout = 0;
            uint8_t initial_advertising_enable = TRUE;
            // Set the GAP Role Parameters
            GAPRole_SetParameter(GAPROLE_ADVERT_ENABLED, sizeof(uint8_t), &initial_advertising_enable);
             tmos_stop_task(Peripheral_TaskID, BYD_STATE2_CONNECT_SYNC_EVT);
             tmos_stop_task(Peripheral_TaskID, STATE_SAVE_DEFERRED_EVT);
             tmos_stop_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT);
             g_connectSyncSent = 0u;
             g_connectChar1SyncSent = 0u;
             g_connectSyncCheckCnt = 0u;
             g_state2DeferredPending = 0u;
             g_state2Coalesced = 0u;
             g_state2LastSendTick = 0u;
             g_saveCoalesced = 0u;
             g_saveCoolingActive = 0u;

            /* 断连时兜底保存 */
            if(g_stateSaveDeferredPending)
            {
                PRINT("[SAVE] Disconnect: pending save, saving now\n");
                g_stateSaveDeferredPending = 0u;
                ModeControl_SaveState();
            }

            /* 断连后触发 k*G 重算（空闲期预计算）。
             * 守卫避免覆盖 HANDSHAKE/CRC_CHECK 触发；ecc_precompute_kG() 内部
             * g_cache_valid 守卫是主要保护，此处仅避免无用的 tmos_start_task。 */
#if (BYD_TOUCH_CRYPTO_ENABLE) && (BYD_TOUCH_WCH_CRYPTO_ENABLE)
            if(!g_precomputeTrigger)
            {
                g_precomputeTrigger = PRECOMPUTE_TRIGGER_DISCONNECT;
                tmos_start_task(Peripheral_TaskID, ECC_PRECOMPUTE_EVT, 500u);
            }
#endif

            /* 断连时取消 AUTH_RESP 重发定时器 */
            PRINT("AUTH RESP RETRY: disconnect, stopping timer (len=%u count=%u)\n",
                  (unsigned)g_authRespRetryLen, (unsigned)g_authRespRetryCount);
            tmos_stop_task(Peripheral_TaskID, AUTH_RESP_RETRY_EVT);
            g_authRespRetryLen = 0;
            g_authRespRetryCount = 0;

            PRINT("Disconnected..\n");
        }
        break;

        case GAPROLE_ERROR:
            PRINT("Error..\n");
            break;

        default:
            break;
    }
}

/*===========================================================================
 * WCH 原厂 IAP OTA（与 byd_ota.c 的 BYD OTA 路径独立）
 *===========================================================================*/

/*********************************************************************
 * @fn      OTA_IAP_SendData
 *
 * @brief   OTA IAP 发送数据
 *
 * @param   p_send_data - 数据指针
 * @param   send_len    - 数据长度
 *
 * @return  none
 */
void OTA_IAP_SendData(uint8_t *p_send_data, uint8_t send_len)
{
    OTAProfile_SendData(OTAPROFILE_CHAR, p_send_data, send_len);
}

/*********************************************************************
 * @fn      OTA_IAP_SendCMDDealSta
 *
 * @brief   OTA IAP 命令执行状态回复
 *
 * @param   deal_status - 返回的状态码
 *
 * @return  none
 */
void OTA_IAP_SendCMDDealSta(uint8_t deal_status)
{
    uint8_t send_buf[2];

    send_buf[0] = deal_status;
    send_buf[1] = 0;
    OTA_IAP_SendData(send_buf, 2);
}

/*********************************************************************
 * @fn      OTA_IAP_CMDErrDeal
 *
 * @brief   OTA IAP 异常错误处理
 *
 * @return  none
 */
void OTA_IAP_CMDErrDeal(void)
{
    OTA_IAP_SendCMDDealSta(0xfe);
}

/*********************************************************************
 * @fn      SwitchImageFlag
 *
 * @brief   切换 DataFlash 中的 ImageFlag
 *
 * @param   new_flag    - 新的 ImageFlag
 *
 * @return  none
 */
void SwitchImageFlag(uint8_t new_flag)
{
    OTADataFlashInfo_t info;
    uint8_t page_buf[EEPROM_PAGE_SIZE];
    uint32_t page_start = OTA_DATAFLASH_ADD & ~(EEPROM_PAGE_SIZE-1);
    uint32_t df_offset = OTA_DATAFLASH_ADD & (EEPROM_PAGE_SIZE-1);

    /* 读取完整的 OTADataFlashInfo_t 结构 */
    EEPROM_READ(OTA_DATAFLASH_ADD, &info, sizeof(OTADataFlashInfo_t));

    /* 只修改 ActiveFlag，保留其他字段 */
    info.ActiveFlag = new_flag;

    /* 重新计算 CRC16 */
    info.Crc16 = crc16_calc((const uint8_t *)&info, sizeof(OTADataFlashInfo_t) - 2);

    /* 读-改-写整页（不破坏同页其他数据） */
    EEPROM_READ(page_start, page_buf, EEPROM_PAGE_SIZE);
    memcpy(page_buf + df_offset, &info, sizeof(OTADataFlashInfo_t));
    EEPROM_ERASE(page_start, EEPROM_PAGE_SIZE);
    EEPROM_WRITE(page_start, page_buf, EEPROM_PAGE_SIZE);
}

/*********************************************************************
 * @fn      DisableAllIRQ
 *
 * @brief   关闭所有的中断
 *
 * @return  none
 */
void DisableAllIRQ(void)
{
    SYS_DisableAllIrq(NULL);
}

/*********************************************************************
 * @fn      Rec_OTA_IAP_DataDeal
 *
 * @brief   处理收到的 OTA 数据包
 *
 * @return  none
 */
void Rec_OTA_IAP_DataDeal(void)
{
    switch(iap_rec_data.other.buf[0])
    {
        /* 编程 */
        case CMD_IAP_PROM:
        {
            uint32_t i;
            uint8_t  status;

            OpParaDataLen = iap_rec_data.program.len;
            OpAdd = (uint32_t)(iap_rec_data.program.addr[0]);
            OpAdd |= ((uint32_t)(iap_rec_data.program.addr[1]) << 8);
            OpAdd = OpAdd * 16;

            OpAdd += IMAGE_A_SIZE;

            PRINT("IAP_PROM: %08x len:%d \r\n", (int)OpAdd, (int)OpParaDataLen);

            /* 当前为 ImageA，直接编程 */
            status = FLASH_ROM_WRITE(OpAdd, iap_rec_data.program.buf, (uint16_t)OpParaDataLen);
            if(status)             PRINT("IAP_PROM err \r\n");
            OTA_IAP_SendCMDDealSta(status);
            break;
        }
        /* 擦除 — 分块擦除，擦完后通知车机 */
        case CMD_IAP_ERASE:
        {
            OpAdd = (uint32_t)(iap_rec_data.erase.addr[0]);
            OpAdd |= ((uint32_t)(iap_rec_data.erase.addr[1]) << 8);
            OpAdd = OpAdd * 16;

            OpAdd += IMAGE_A_SIZE;

            EraseBlockNum = (uint32_t)(iap_rec_data.erase.block_num[0]);
            EraseBlockNum |= ((uint32_t)(iap_rec_data.erase.block_num[1]) << 8);
            EraseAdd = OpAdd;
            EraseBlockCnt = 0;

            /* 清空校验状态 */
            VerifyStatus = 0;

            PRINT("IAP_ERASE start:%08x num:%d\r\n", (int)OpAdd, (int)EraseBlockNum);

            if(EraseAdd < IMAGE_B_START_ADD || (EraseAdd + (EraseBlockNum - 1) * FLASH_BLOCK_SIZE) > IMAGE_ROM_START_ADD)
            {
                OTA_IAP_SendCMDDealSta(0xFF);
            }
            else
            {
                /* 启动擦除 */
                tmos_set_event(Peripheral_TaskID, OTA_FLASH_ERASE_EVT);
            }
            break;
        }
        /* 校验 */
        case CMD_IAP_VERIFY:
        {
            uint32_t i;
            uint8_t  status = 0;

            OpParaDataLen = iap_rec_data.verify.len;

            OpAdd = (uint32_t)(iap_rec_data.verify.addr[0]);
            OpAdd |= ((uint32_t)(iap_rec_data.verify.addr[1]) << 8);
            OpAdd = OpAdd * 16;

            OpAdd += IMAGE_A_SIZE;
            PRINT("IAP_VERIFY: %08x len:%d \r\n", (int)OpAdd, (int)OpParaDataLen);

            /* 当前为 ImageA，直接读取 ImageB 校验 */
            status = FLASH_ROM_VERIFY(OpAdd, iap_rec_data.verify.buf, OpParaDataLen);
            if(status)
            {
                PRINT("IAP_VERIFY err \r\n");
            }
            VerifyStatus |= status;
            OTA_IAP_SendCMDDealSta(VerifyStatus);
            break;
        }
        /* 传输结束 */
        case CMD_IAP_END:
        {
            PRINT("IAP_END \r\n");

            /* 当前运行的是 ImageA */
            /* 关闭当前使用的中断，防止发送一次直接全部关闭 */
            DisableAllIRQ();

            /* 修改 DataFlash，切换到 ImageIAP */
            SwitchImageFlag(IMAGE_IAP_FLAG);

            /* 等待打印完成，然后复位 */
            mDelaymS(10);
            SYS_ResetExecute();

            break;
        }
        case CMD_IAP_INFO:
        {
            uint8_t send_buf[20];

            PRINT("IAP_INFO \r\n");

            /* IMAGE FLAG（与 WCH 示例一致：固定上报 IMAGE_B_FLAG） */
            send_buf[0] = IMAGE_B_FLAG;

            /* IMAGE_SIZE */
            send_buf[1] = (uint8_t)(IMAGE_SIZE & 0xff);
            send_buf[2] = (uint8_t)((IMAGE_SIZE >> 8) & 0xff);
            send_buf[3] = (uint8_t)((IMAGE_SIZE >> 16) & 0xff);
            send_buf[4] = (uint8_t)((IMAGE_SIZE >> 24) & 0xff);

            /* BLOCK SIZE */
            send_buf[5] = (uint8_t)(FLASH_BLOCK_SIZE & 0xff);
            send_buf[6] = (uint8_t)((FLASH_BLOCK_SIZE >> 8) & 0xff);

            send_buf[7] = CHIP_ID&0xFF;
            send_buf[8] = (CHIP_ID>>8)&0xFF;
            /* 其余字节保留 */

            /* 回复信息 */
            OTA_IAP_SendData(send_buf, 20);

            break;
        }

        default:
        {
            OTA_IAP_CMDErrDeal();
            break;
        }
    }
}

/*********************************************************************
 * @fn      OTA_IAPReadDataComplete
 *
 * @brief   OTA 数据读取完成回调
 *
 * @param   index   - OTA 通道索引
 *
 * @return  none
 */
void OTA_IAPReadDataComplete(unsigned char index)
{
    PRINT("OTA Send Comp \r\n");
}

/*********************************************************************
 * @fn      OTA_IAPWriteData
 *
 * @brief   OTA 通道数据接收完成回调
 *
 * @param   index   - OTA 通道索引
 * @param   p_data  - 写入数据
 * @param   w_len   - 写入的长度
 *
 * @return  none
 */
void OTA_IAPWriteData(unsigned char index, unsigned char *p_data, unsigned char w_len)
{
    unsigned char  rec_len;
    unsigned char *rec_data;

    rec_len = w_len;
    rec_data = p_data;
    tmos_memcpy((unsigned char *)&iap_rec_data, rec_data, rec_len);
    Rec_OTA_IAP_DataDeal();
}

/*===========================================================================
 * Notify 包装（BLE GATT 通知发送）
 *===========================================================================*/

/* OTA Char2 通知（BYD OTA 响应通道） */
static void OTA_Char2Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    uint16_t effMtu = ATT_MTU_SIZE;

    if(peripheralConnList.connHandle != GAP_CONNHANDLE_INIT &&
       peripheralConnList.connHandle != INVALID_CONNHANDLE)
    {
        uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
        if(m >= ATT_MTU_SIZE)
            effMtu = m;
    }
    else if(peripheralMTU >= ATT_MTU_SIZE)
        effMtu = peripheralMTU;

    if(len > (effMtu - 3u))
    {
        PRINT("BYD OTA CHAR2 notify drop: len=%u effMtu=%u max_pdu=%u\n",
              (unsigned)len, (unsigned)effMtu, (unsigned)(effMtu - 3u));
        return;
    }
    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        if(OTA_Notify_CHAR2(peripheralConnList.connHandle, &noti) != SUCCESS)
        {
            PRINT("BYD OTA CHAR2 notify send fail len=%u\n", (unsigned)len);
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
        }
    }
    else
        PRINT("BYD OTA CHAR2 GATT_bm_alloc fail len=%u\n", (unsigned)len);
}

/* OTA Char3 通知（WCH 原厂 OTA 响应通道） */
static void OTA_Char3Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    if(len > (peripheralMTU - 3))
    {
        PRINT("Too large noti\n");
        return;
    }
    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        if(OTA_Notify_CHAR3(peripheralConnList.connHandle, &noti) != SUCCESS)
        {
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
        }
    }
}

/* EVENT Char3 通知（加密触摸事件上报通道） */
static void EVENT_Char3Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    uint16_t effMtu = ATT_MTU_SIZE;

    /* 调试：打印 LL 层未确认包数量 */
    if(peripheralConnList.connHandle != GAP_CONNHANDLE_INIT &&
       peripheralConnList.connHandle != INVALID_CONNHANDLE)
    {
        uint32_t unacked = LL_GetNumberOfUnAckPacket(peripheralConnList.connHandle);
        if(unacked > 0u)
        {
            PRINT("LL_UNACK: %lu (len=%u)\n", (unsigned long)unacked, (unsigned)len);
        }
    }
    if(peripheralConnList.connHandle != GAP_CONNHANDLE_INIT &&
       peripheralConnList.connHandle != INVALID_CONNHANDLE)
    {
        uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
        if(m >= ATT_MTU_SIZE)
            effMtu = m;
    }
    else if(peripheralMTU >= ATT_MTU_SIZE)
        effMtu = peripheralMTU;

    if(len > (effMtu - 3u))
    {
        static uint8_t s_drop_div = 0;
        /* Rate-limit to avoid log flooding when MTU is small (e.g. phone MTU=23). */
        if((s_drop_div++ & 0x0Fu) == 0u)
        {
            PRINT("Notify drop: len=%u > max_write=%u (mtu=%u)\n",
                  (unsigned)len,
                  (unsigned)(effMtu - 3u),
                  (unsigned)effMtu);
        }
        return;
    }
    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        if(EVENT_Notify_CHAR3(peripheralConnList.connHandle, &noti) != SUCCESS)
        {
            PRINT("EVENT CHAR3 notify send fail len=%u conn=0x%04X\n",
                  (unsigned)len, (unsigned)peripheralConnList.connHandle);
            if(len >= 180u)
            {
                PRINT("FINAL AUTH_RESP_TX: FAIL len=%u conn=0x%04X\n",
                      (unsigned)len, (unsigned)peripheralConnList.connHandle);
            }
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
        }
        else
        {
            PRINT("EVENT CHAR3 notify ok len=%u conn=0x%04X\n",
                  (unsigned)len, (unsigned)peripheralConnList.connHandle);
            if(len >= 180u)
            {
                PRINT("FINAL AUTH_RESP_TX: OK len=%u conn=0x%04X\n",
                      (unsigned)len, (unsigned)peripheralConnList.connHandle);
            }
        }
    }
    else
    {
        PRINT("EVENT CHAR3 GATT_bm_alloc fail len=%u conn=0x%04X\n",
              (unsigned)len, (unsigned)peripheralConnList.connHandle);
    }
}

#if (BYD_SN_STORE_ENABLE)
/* EVENT Char5 通知（工厂 SN 写入结果回传）
 * 返回 0=成功, -1=MTU不足, -2=发送失败 */
static int8_t EVENT_Char5Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    uint16_t effMtu = ATT_MTU_SIZE;

    if(peripheralConnList.connHandle != GAP_CONNHANDLE_INIT &&
       peripheralConnList.connHandle != INVALID_CONNHANDLE)
    {
        uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
        if(m >= ATT_MTU_SIZE)
            effMtu = m;
    }
    else if(peripheralMTU >= ATT_MTU_SIZE)
    {
        effMtu = peripheralMTU;
    }

    if(len > (effMtu - 3u))
    {
        PRINT("SN CHAR5 notify drop: len=%u > max=%u (mtu=%u). "
              "Production tool must negotiate MTU >= 31.\n",
              (unsigned)len, (unsigned)(effMtu - 3u), (unsigned)effMtu);
        return -1;
    }

    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle,
                                 ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        if(EVENT_Notify_CHAR5(peripheralConnList.connHandle, &noti) != SUCCESS)
        {
            PRINT("EVENT CHAR5 notify fail len=%u\n", (unsigned)len);
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
            return -2;
        }
        return 0;
    }
    return -2;
}
#endif

/* MODEGROUP1 Char1 通知（车机名称同步） */
static void MODEGROUP1_Char1Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    uint16_t effMtu = ATT_MTU_SIZE;
    if(peripheralConnList.connHandle != INVALID_CONNHANDLE)
    {
        uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
        if(m >= ATT_MTU_SIZE) effMtu = m;
    }
    else if(peripheralMTU >= ATT_MTU_SIZE)
    {
        effMtu = peripheralMTU;
    }
    if(len > (effMtu - 3))
    {
        PRINT("Too large noti: len=%u max=%u (mtu=%u)\n", (unsigned)len, (unsigned)(effMtu - 3), (unsigned)effMtu);
        return;
    }
    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        if(MODEGROUP1_Notify_CHAR1(peripheralConnList.connHandle, &noti) != SUCCESS)
        {
            PRINT("CHAR1 notify failed: len=%u conn=0x%04X\n", (unsigned)len, (unsigned)peripheralConnList.connHandle);
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
        }
        else
        {
            PRINT("CHAR1 notify ok: len=%u\n", (unsigned)len);
        }
    }
    else
    {
        PRINT("CHAR1 GATT_bm_alloc fail len=%u conn=0x%04X\n", (unsigned)len, (unsigned)peripheralConnList.connHandle);
    }

}

/* ModeGroup1 Notify wrappers — 统一模式：分配 → 复制 → Notify → 失败释放 */
#define DEFINE_MG1_NOTIFY(name, profile_fn) \
static void name(uint8_t *pValue, uint16_t len) { \
    attHandleValueNoti_t noti; \
    if(len > (peripheralMTU - 3u)) { \
        PRINT("MG1_NOTIFY " #name " mtu=%u len=%u skip\n", (unsigned)peripheralMTU, (unsigned)len); \
        return; \
    } \
    noti.len = len; \
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0); \
    if(noti.pValue) { \
        tmos_memcpy(noti.pValue, pValue, noti.len); \
        if(profile_fn(peripheralConnList.connHandle, &noti) != SUCCESS) { \
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI); \
            PRINT("MG1_NOTIFY " #name " FAIL len=%u\n", (unsigned)len); \
        } \
    } else { \
        PRINT("MG1_NOTIFY " #name " alloc_fail len=%u\n", (unsigned)len); \
    } \
}
DEFINE_MG1_NOTIFY(MODEGROUP1_Char5Notify,  MODEGROUP1_Notify_CHAR5)
DEFINE_MG1_NOTIFY(MODEGROUP1_Char7Notify,  MODEGROUP1_Notify_CHAR7)
DEFINE_MG1_NOTIFY(MODEGROUP1_Char9Notify,  MODEGROUP1_Notify_CHAR9)
DEFINE_MG1_NOTIFY(MODEGROUP1_Char11Notify, MODEGROUP1_Notify_CHAR11)
DEFINE_MG1_NOTIFY(MODEGROUP1_Char13Notify, MODEGROUP1_Notify_CHAR13)
DEFINE_MG1_NOTIFY(MODEGROUP1_Char15Notify, MODEGROUP1_Notify_CHAR15)
DEFINE_MG1_NOTIFY(MODEGROUP1_Char17Notify, MODEGROUP1_Notify_CHAR17)
DEFINE_MG1_NOTIFY(MODEGROUP1_Char19Notify, MODEGROUP1_Notify_CHAR19)
#undef DEFINE_MG1_NOTIFY

/* MODESTATE1 Char1 通知（虚拟按键状态） */
static void MODESTATE1_Char1Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    if (len > (peripheralMTU - 3))
    {
        PRINT("Too large noti\n");
        return;
    }
    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        if(MODESTATE1_Notify_CHAR1(peripheralConnList.connHandle, &noti) != SUCCESS)
        {
            BYD_TLOG_STATE2("CHAR1 notify failed (CCCD not subscribed?)\n");
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
        }
    }

}

/* MODESTATE1 Char3 通知（左右灯 State2 同步） */
__attribute__((section(".highcode")))
static void MODESTATE1_Char3Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    uint16_t effMtu = ATT_MTU_SIZE;
    bStatus_t st;
    {
        uint32_t _ua = LL_GetNumberOfUnAckPacket(peripheralConnList.connHandle);
        if(_ua > 0u) PRINT("LL_UNACK[S2]: %lu len=%u\n", (unsigned long)_ua, (unsigned)len);
    }
    if(peripheralConnList.connHandle != GAP_CONNHANDLE_INIT &&
       peripheralConnList.connHandle != INVALID_CONNHANDLE)
    {
        uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
        if(m >= ATT_MTU_SIZE)
            effMtu = m;
    }
    else if(peripheralMTU >= ATT_MTU_SIZE)
        effMtu = peripheralMTU;

    if(len > (effMtu - 3u))
    {
        BYD_TLOG_STATE2("State2 notify drop: len=%u effMtu=%u max_pdu=%u\n",
              (unsigned)len, (unsigned)effMtu, (unsigned)(effMtu - 3u));
        return;
    }
    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        st = MODESTATE1_Notify_CHAR3(peripheralConnList.connHandle, &noti);
        if(st != SUCCESS)
        {
            BYD_TLOG_STATE2("State2 notify send failed: st=0x%02X len=%u\n",
                  (unsigned)st, (unsigned)len);
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
        }
        else
        {
            BYD_TLOG_STATE2("State2 notify send ok: len=%u\n", (unsigned)len);
        }
    }

}

/* MODESTATE1 Char5 通知（竞速开关） */
static void MODESTATE1_Char5Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    bStatus_t st;
    if(len > (peripheralMTU - 3u)) { PRINT("race_notify: mtu too small\n"); return; }
    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        st = MODESTATE1_Notify_CHAR5(peripheralConnList.connHandle, &noti);
        if(st != SUCCESS)
        {
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
            PRINT("race_notify FAIL: st=0x%02X val=%u\n", (unsigned)st, (unsigned)*pValue);
        }
        else
        {
            PRINT("race_notify OK: val=%u\n", (unsigned)*pValue);
        }
    }
    else
    {
        PRINT("race_notify: alloc failed\n");
    }
}

/* MODESTATE1 Char6 通知（闪烁频率） */
static void MODESTATE1_Char6Notify(uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    bStatus_t st;
    if(len > (peripheralMTU - 3u)) return;
    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue)
    {
        tmos_memcpy(noti.pValue, pValue, noti.len);
        st = MODESTATE1_Notify_CHAR6(peripheralConnList.connHandle, &noti);
        if(st != SUCCESS)
        {
            GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
            PRINT("[S2] flicker notify failed: st=0x%02X val=%u\n", (unsigned)st, (unsigned)*pValue);
        }
    }
}

void Peripheral_SetOTAStatus(uint8_t status)
{
    g_otaStatus = status;
}

/*********************************************************************
 * @fn      temp_adc_notify
 *
 * @brief   通过 SimpleProfile CHAR5 (0xFFE5) notify 上报温度 ADC 原始值。
 *          测试用，由 BYD_TEMP_ADC_NOTIFY_ENABLE 宏控制。
 *
 * @param   adc_val - 12-bit ADC value (0-4095)
 *
 * @return  none
 */
void temp_adc_notify(uint16_t adc_val)
{
#if (BYD_TEMP_ADC_NOTIFY_ENABLE)
    if(peripheralConnList.connHandle != INVALID_CONNHANDLE)
    {
        uint8_t buf[2];
        attHandleValueNoti_t noti;
        bStatus_t st;

        buf[0] = (uint8_t)(adc_val & 0xFF);         /* 低字节 */
        buf[1] = (uint8_t)((adc_val >> 8) & 0xFF);   /* 高字节 */

        noti.len = 2;
        noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle,
                                     ATT_HANDLE_VALUE_NOTI, 2, NULL, 0);
        if(noti.pValue)
        {
            tmos_memcpy(noti.pValue, buf, 2);
            st = MODEGROUP1_Notify_CHAR20(peripheralConnList.connHandle, &noti);
            if(st != SUCCESS)
            {
                PRINT("TEMP_ADC notify FAIL: st=0x%02X adc=%u\n", (unsigned)st, (unsigned)adc_val);
                GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
            }
            else
            {
                PRINT("TEMP_ADC notify OK: adc=%u\n", (unsigned)adc_val);
            }
        }
        else
        {
            PRINT("TEMP_ADC alloc fail\n");
        }
    }
    else
    {
        PRINT("TEMP_ADC: no conn\n");
    }
#else
    (void)adc_val;
#endif
}

/*===========================================================================
 * GATT 写入回调（车机→设备的特征值写入处理）
 *===========================================================================*/

/*********************************************************************
 * @fn      OTAChangeCB
 *
 * @brief   BYD OTA: CHAR1 receives FE FE protocol frames; responses via CHAR2 notify.
 *          Parsing and flash writes are executed in task events.
 */
static void OTAChangeCB(uint8_t paramID, uint8_t *pValue, uint16_t len)
{
    switch(paramID)
    {
        case OTA_CHAR1:
        {
            uint16_t mtu_now = ATT_MTU_SIZE;
            if(peripheralConnList.connHandle != GAP_CONNHANDLE_INIT &&
               peripheralConnList.connHandle != INVALID_CONNHANDLE)
            {
                uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
                if(m >= ATT_MTU_SIZE)
                    mtu_now = m;
            }
            PRINT("BYD OTA CHAR1 write: len=%u mtu=%u max_write=%u\n",
                  (unsigned)len, (unsigned)mtu_now, (unsigned)(mtu_now - 3u));
            BYD_OTA_OnChar1Write(pValue, len);
            break;
        }

        case OTA_CHAR3:
            PRINT("OTA ChangeCB CHAR3 (OTA能力) capability=%d\n", pValue[0]);
            OTA_SetParameter(OTA_CHAR3, 1, pValue);
            OTA_Char3Notify(pValue, 1);
            break;

        case OTA_CHAR5:
            PRINT("OTA ChangeCB CHAR5 partition=%d\n", pValue[0]);
            OTA_SetParameter(OTA_CHAR5, 1, pValue);
            break;

        case OTA_CHAR2:
            PRINT("OTA CHAR2 write len=%d (unexpected)\n", len);
            break;
    }
}


static void EVENTChangeCB(uint8_t paramID, uint8_t *pValue, uint16_t len)
{
    switch(paramID)
    {
        case EVENT_CHAR1: // 触摸滑动条请求，具体定义见事件类型（单击/双击/长按/上滑/下滑）
        {
            uint8_t newValue[OTA_CHAR1_LEN];
            tmos_memcpy(newValue, pValue, len);
            PRINT("EVENT ChangeCB CHAR1 entry: len=%u conn=0x%04X\n",
                  (unsigned)len, (unsigned)peripheralConnList.connHandle);
            
            PRINT("EventData: len=%d\n",len);
            for(int i = 0; i < len && i < 16; i++)
            {
                PRINT("  [%d]: 0x%02X\n", i, newValue[i]);
            }

            if(len >= 14u && newValue[0] == TOUCH_FRM_HDR0 && newValue[1] == TOUCH_FRM_HDR1 && newValue[2] == TOUCH_FRM_HDR2)
            {
#if (BYD_TOUCH_CRYPTO_ENABLE)
                uint8_t flags = 0u;
                uint8_t seq = 0u;
                uint16_t opcode = 0u;
                uint16_t payload_len = 0u;
                const uint8_t *payload = NULL;
                if(!touch_parse_frame_header(newValue, len, &flags, &seq, &opcode, &payload, &payload_len))
                {
                    PRINT("EVENT FRAME parse failed: len=%u (see touch_parse_frame_header logs)\n", (unsigned)len);
                    touch_send_crypto_error(seq, TOUCH_CRYPTO_ERR_UNKNOWN);
                    break;
                }
                PRINT("EVENT FRAME parsed: flags=0x%02X seq=%u opcode=0x%04X payload_len=%u\n",
                      (unsigned)flags, (unsigned)seq, (unsigned)opcode, (unsigned)payload_len);
                if(opcode == TOUCH_OP_QUERY_CAP)
                {
                    touch_send_dev_cap_resp(seq);
                }
                else if(opcode == TOUCH_OP_GW_INIT_CHL)
                {
                    if(!touch_handle_gw_init(payload, payload_len, seq))
                        PRINT("EVENT GW_INIT_CHL handle failed\n");
                }
                else if(opcode == TOUCH_OP_AUTH_RESULT)
                {
                    uint16_t l = 0u;
                    const uint8_t *p = touch_find_tlv(payload, payload_len, TOUCH_TLV_AUTH_RESULT, &l);
                    if(p && l == 1u && p[0] == 0x01u)
                    {
                        g_touchSecureReady = 1u;
                        g_touchHandshakeDone = 1u;
                        /* 取消 AUTH_RESP 重发定时器 */
                        tmos_stop_task(Peripheral_TaskID, AUTH_RESP_RETRY_EVT);
                        g_authRespRetryLen = 0;
                        g_authRespRetryCount = 0;
                        PRINT("EVENT AUTH_RESULT: secure_ready=1\n");
                        PRINT("FINAL AUTH_RESULT: READY=1 (retry cancelled)\n");
#if (BYD_TOUCH_GCM_TEST_TRIGGER)
                        /* 握手完成，触发3次滑动加密事件测试 */
                        g_gcmTestCount = 3u;
                        tmos_start_task(Peripheral_TaskID, TOUCH_GCM_TEST_EVT, 200u);
#endif
#if (BYD_TOUCH_WCH_CRYPTO_ENABLE)
                        /* HANDSHAKE 触发：收到 AUTH_RESULT 确认握手成功后，
                         * 检查缓存是否失效（签名已用完），启动重算。
                         * 此时 BLE 队列已清空，延迟 500ms 足够。 */
                        if(!g_cache_valid)
                        {
                            if(!g_precomputeTrigger)
                                g_precomputeTrigger = PRECOMPUTE_TRIGGER_HANDSHAKE;
                            PRINT("ECC HANDSHAKE TRIGGER: cache invalid, starting precompute\n");
                            tmos_start_task(Peripheral_TaskID, ECC_PRECOMPUTE_EVT, 500u);
                        }
#endif
                    }
                    else
                    {
                        touch_reset_handshake_state();
                        PRINT("EVENT AUTH_RESULT: secure_ready=0\n");
                        PRINT("FINAL AUTH_RESULT: READY=0\n");
                    }
                }
                else if(opcode == TOUCH_OP_DEV_OP_PUSH)
                {
                    if((flags & TOUCH_FLAG_ENC) != 0u)
                    {
                        uint8_t plain[16];
                        uint16_t plain_len = 0u;
                        if(!touch_decrypt_event_payload(payload, payload_len, plain, &plain_len))
                        {
                            touch_send_crypto_error(seq, TOUCH_CRYPTO_ERR_HANDSHAKE_INCOMPLETE);
                            break;
                        }
                        PRINT("EVENT Request1 decrypt ok, len=%u\n", (unsigned)plain_len);
                    }
                    else
                    {
                        PRINT("EVENT Request1 plaintext payload len=%u\n", (unsigned)payload_len);
                    }
                }
                else
                {
                    touch_send_crypto_error(seq, TOUCH_CRYPTO_ERR_UNKNOWN);
                }
#endif
            }
            else
            {
                PRINT("EVENT CHAR1 non-touch-frame or too short: len=%u hdr=%02X %02X %02X\n",
                      (unsigned)len,
                      (unsigned)(len > 0u ? newValue[0] : 0u),
                      (unsigned)(len > 1u ? newValue[1] : 0u),
                      (unsigned)(len > 2u ? newValue[2] : 0u));
            }
            
            /* 触摸事件由 Peripheral_ReportTouchEvent() 独立处理，此处仅日志 */
            break;
        }
#if (BYD_SN_STORE_ENABLE)
        case EVENT_CHAR5:
        {
            PRINT("SN CMD: CHAR5 len=%u cmd=0x%02X\n", (unsigned)len,
                  (unsigned)(len > 0 ? pValue[0] : 0xFF));

            if(len < 1u)
            {
                uint8_t err = (uint8_t)SN_ERR_LEN;
                EVENT_Char5Notify(&err, 1u);
                break;
            }

            uint8_t cmd = pValue[0];

            if(cmd == 0x01u)   /* ---- 写 SN ---- */
            {
                /* 严格长度：只接受 26 或 32 */
                if(len != 1u + SN_LEN && len != EVENT_CHAR5_LEN)
                {
                    PRINT("SN WRITE: bad len=%u, expected 26 or 32\n", (unsigned)len);
                    uint8_t err = (uint8_t)SN_ERR_LEN;
                    EVENT_Char5Notify(&err, 1u);
                    break;
                }

                /* len==32 时校验 padding 必须全 0x00 */
                if(len == EVENT_CHAR5_LEN)
                {
                    uint8_t i;
                    for(i = 1u + SN_LEN; i < EVENT_CHAR5_LEN; i++)
                    {
                        if(pValue[i] != 0x00)
                        {
                            PRINT("SN WRITE: padding[%u]=0x%02X\n",
                                  (unsigned)i, (unsigned)pValue[i]);
                            uint8_t fmt_err = (uint8_t)SN_ERR_FORMAT;
                            EVENT_Char5Notify(&fmt_err, 1u);
                            break;
                        }
                    }
                    if(i < EVENT_CHAR5_LEN)
                        break;
                }

                SnResult_t r = SnStore_Write((const char *)&pValue[1], SN_LEN);
                uint8_t result = (uint8_t)r;
                PRINT("SN WRITE: result=%u locked=%u\n",
                      (unsigned)r, (unsigned)SnStore_IsLocked());
                EVENT_Char5Notify(&result, 1u);
            }
            else if(cmd == 0x02u)   /* ---- 锁定 ---- */
            {
                if(len != 1u)
                {
                    PRINT("SN LOCK: bad len=%u, expected 1\n", (unsigned)len);
                    uint8_t err = (uint8_t)SN_ERR_LEN;
                    EVENT_Char5Notify(&err, 1u);
                    break;
                }
                SnResult_t r = SnStore_Lock();
                uint8_t result = (uint8_t)r;
                PRINT("SN LOCK: result=%u\n", (unsigned)r);
                EVENT_Char5Notify(&result, 1u);
            }
            else if(cmd == 0x03u)   /* ---- 查询状态 ---- */
            {
                if(len != 1u)
                {
                    PRINT("SN QUERY: bad len=%u, expected 1\n", (unsigned)len);
                    uint8_t err = (uint8_t)SN_ERR_LEN;
                    EVENT_Char5Notify(&err, 1u);
                    break;
                }
                uint8_t resp[28];
                tmos_memset(resp, 0, sizeof(resp));
                SnResult_t r = SnStore_Query(&resp[1]);
                resp[0] = (uint8_t)r;
                PRINT("SN QUERY: result=%u lock=%u\n", (unsigned)r, (unsigned)resp[1]);
                if(EVENT_Char5Notify(resp, 28u) != 0)
                {
                    /* MTU 不足，回退到 1 字节错误码 */
                    uint8_t fallback = (uint8_t)SN_ERR_LEN;
                    PRINT("SN QUERY: MTU too small, sending 1-byte fallback\n");
                    EVENT_Char5Notify(&fallback, 1u);
                }
            }
            else
            {
                PRINT("SN CMD: unknown cmd=0x%02X\n", (unsigned)cmd);
                uint8_t err = (uint8_t)SN_ERR_FORMAT;
                EVENT_Char5Notify(&err, 1u);
            }
            break;
        }
#endif
        default:
            // should not reach here!
            break;
    }
}

/* 车机将 9 字节 RGB 以 UTF-8 或十六进制文本下发时可能变为 18 字节：
 * - 方式 A：18 个 ASCII 十六进制字符（如 "FF00AA..."），每 2 字符还原 1 字节；
 * - 方式 B：9 个 Unicode 码点经 UTF-8 编码共 18 字节（常见于每字节≥0x80 时为 2 字节/码点），
 *   解码后取各码点低 8 位作为 RGB 字节。
 * len==9 时仍按原始二进制兼容旧行为。
 */
/* hex 字符转 4 位数值（'0'-'9' → 0-9, 'a'-'f' → 10-15, 其他返回 0xFF） */
static uint8_t char11_hex_nibble(uint8_t c)
{
    if (c >= '0' && c <= '9')
        return (uint8_t)(c - '0');
    if (c >= 'A' && c <= 'F')
        return (uint8_t)(c - 'A' + 10);
    if (c >= 'a' && c <= 'f')
        return (uint8_t)(c - 'a' + 10);
    return 0xFF;
}

/* 16 字节 State2 载荷的 CRC16-Modbus 校验（兼容旧帧解析） */
static uint16_t sync_crc16_payload16(const uint8_t *data16)
{
    uint16_t crc = 0xFFFF;
    uint8_t i, j;
    for(i = 0; i < 16u; i++)
    {
        crc ^= data16[i];
        for(j = 0; j < 8u; j++)
        {
            if(crc & 1u)
                crc = (uint16_t)((crc >> 1) ^ 0xA001u);
            else
                crc >>= 1;
        }
    }
    return crc;
}

/* 18 字节 State2 载荷的 CRC16-Modbus 校验 */
static uint16_t sync_crc16_payload18(const uint8_t *data18)
{
    uint16_t crc = 0xFFFF;
    uint8_t i, j;
    for(i = 0; i < 18u; i++)
    {
        crc ^= data18[i];
        for(j = 0; j < 8u; j++)
        {
            if(crc & 1u)
                crc = (uint16_t)((crc >> 1) ^ 0xA001u);
            else
                crc >>= 1;
        }
    }
    return crc;
}

/* 大端读取 uint16 */
static uint16_t read_be16_u8(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | p[1]);
}

/* 大端写入 uint16 */
static void write_be16_u8(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)(v & 0xFFu);
}

/* 解析 State2 同步载荷（A9 CE 31 帧 → 18 字节 payload，兼容旧16字节帧） */
static uint8_t parse_state2_sync_payload(const uint8_t *in, uint16_t len, uint8_t out18[18], uint8_t *seq, uint8_t *hadFrame)
{
    if(len >= 30u &&
       in[0] == 0xA9u && in[1] == 0xCEu && in[2] == 0x31u &&
       in[len - 1u] == 0x4Eu)
    {
        uint16_t payloadLen = read_be16_u8(&in[9]);
        uint16_t totalLen = (uint16_t)(11u + payloadLen + 1u);

        if(payloadLen == 20u && totalLen == len && len >= 32u)
        {
            /* 新帧：18字节 payload + 2字节 CRC */
            uint16_t rxCrc = read_be16_u8(&in[29]);
            uint16_t calcCrc = sync_crc16_payload18(&in[11]);
            if(rxCrc == calcCrc)
            {
                tmos_memcpy(out18, &in[11], 18u);
                *seq = in[6];
                *hadFrame = 1u;
                return 1u;
            }
        }
        else if(payloadLen == 18u && totalLen == len && len >= 30u)
        {
            /* 旧帧兼容：16字节 payload + 2字节 CRC */
            uint16_t rxCrc = read_be16_u8(&in[27]);
            uint16_t calcCrc = sync_crc16_payload16(&in[11]);
            if(rxCrc == calcCrc)
            {
                tmos_memset(out18, 0, 18u);
                tmos_memcpy(out18, &in[11], 16u);
                *seq = in[6];
                *hadFrame = 1u;
                return 1u;
            }
        }
        /* Frame-shaped payload with bad CRC/len must be rejected. */
        return 0u;
    }

    /* Raw payload mode */
    if(len == 18u)
    {
        tmos_memcpy(out18, in, 18u);
        *seq = 0u;
        *hadFrame = 0u;
        return 1u;
    }
    if(len == 16u)
    {
        tmos_memset(out18, 0, 18u);
        tmos_memcpy(out18, in, 16u);
        *seq = 0u;
        *hadFrame = 0u;
        return 1u;
    }
    return 0u;
}

/* 构建 State2 同步响应帧（flag=0x02），18字节 payload，帧总长 32B */
__attribute__((section(".highcode")))
static uint16_t build_state2_sync_response_frame(uint8_t *out, uint8_t seq, const uint8_t payload18[18])
{
    uint16_t crc = sync_crc16_payload18(payload18);
    out[0] = 0xA9u;
    out[1] = 0xCEu;
    out[2] = 0x31u;
    out[3] = 0x10u;
    out[4] = 0x02u;      /* 氛囲灯同步参数定义手册：BizID=0x02 */
    out[5] = 0x02u;      /* 同步完成响应 */
    out[6] = seq;        /* 写入和响应序号一致 */
    write_be16_u8(&out[7], 0x0001u);
    write_be16_u8(&out[9], 20u); /* payload18 + crc16 */
    tmos_memcpy(&out[11], payload18, 18u);
    write_be16_u8(&out[29], crc);
    out[31] = 0x4Eu;
    return 32u;
}

/* 构建 State2 同步帧（可指定 flag：0x00=连接, 0x01=参数变化），18字节 payload */
static uint16_t build_state2_sync_frame(uint8_t *out, uint8_t seq, uint8_t flag, const uint8_t payload18[18])
{
    uint16_t n = build_state2_sync_response_frame(out, seq, payload18);
    out[5] = flag;
    return n;
}

/* 调试用 hex dump（限制输出长度） */
static void dump_hex_prefix(const char *tag, const uint8_t *buf, uint16_t len, uint16_t maxDump)
{
    uint16_t i;
    uint16_t n = (len < maxDump) ? len : maxDump;
    PRINT("%s len=%u:", tag, (unsigned)len);
    for(i = 0; i < n; i++)
        PRINT(" %02X", (unsigned)buf[i]);
    if(n < len)
        PRINT(" ...");
    PRINT("\n");
}

/*===========================================================================
 * State2 同步 + Echo 调度 + 参数全量同步
 *===========================================================================*/

/* Maintain 0x0018 readback cache even if connect-time notify is disabled. */
static void refresh_state2_read_cache(uint8_t flag)
{
    uint8_t payload18[18];
    uint8_t frameBuf[32];
    uint16_t n;
    bStatus_t st;

    fill_state2_payload_from_runtime(payload18);
    n = build_state2_sync_frame(frameBuf, g_state2SyncSeq, flag, payload18);
    st = MODESTATE1_SetParameter(MODESTATE1_CHAR3, (uint8_t)n, frameBuf);
    if(st != SUCCESS)
    {
        BYD_TLOG_STATE2("State2 read cache refresh failed: st=0x%02X len=%u\n",
              (unsigned)st, (unsigned)n);
    }
}

/* Keep notify payload shape aligned with MODEGROUP1_ReadAttrCB contract. */
static uint16_t modegroup1_build_notify_from_read_contract(uint8_t which, uint8_t *out, uint16_t outMax)
{
    uint16_t expectedLen = 0;

    if(out == NULL || outMax == 0u)
        return 0u;

    switch(which)
    {
    case MODEGROUP1_CHAR5:
        expectedLen = 1u;
        if(outMax < expectedLen) return 0u;
        out[0] = MODEGROUP1Char5[0];
        break;
    case MODEGROUP1_CHAR7:
        expectedLen = 1u;
        if(outMax < expectedLen) return 0u;
        out[0] = MODEGROUP1Char7[0];
        break;
    case MODEGROUP1_CHAR9:
        expectedLen = 1u;
        if(outMax < expectedLen) return 0u;
        out[0] = MODEGROUP1Char9[0];
        break;
    case MODEGROUP1_CHAR11:
        expectedLen = 18u; /* ReadAttrCB uses fixed 18-byte ASCII hex text. */
        if(outMax < expectedLen) return 0u;
        tmos_memcpy(out, MODEGROUP1Char11, expectedLen);
        break;
    case MODEGROUP1_CHAR13:
        expectedLen = 1u;
        if(outMax < expectedLen) return 0u;
        out[0] = MODEGROUP1Char13[0];
        break;
    case MODEGROUP1_CHAR15:
        expectedLen = 1u;
        if(outMax < expectedLen) return 0u;
        out[0] = MODEGROUP1Char15[0];
        break;
    default:
        expectedLen = 0u;
        break;
    }
    return expectedLen;
}

__attribute__((section(".highcode")))
/* 调度延迟 DataFlash 保存（1000ms 冷却合并） */
static void schedule_deferred_save(void)
{
    g_stateSaveDeferredPending = 1u;
    tmos_start_task(Peripheral_TaskID, STATE_SAVE_DEFERRED_EVT, STATE_SAVE_DEFERRED_DELAY_MS);
}

__attribute__((section(".highcode")))
/* 调度 Char 回显通知（TMOS 异步发送，避免 blePending）。
 * 队列深度 CHAR_ECHO_QUEUE_SIZE，找空槽位入队；满了覆盖最旧的槽位。 */
static void schedule_char_echo(uint8_t which, const uint8_t *data, uint8_t len)
{
    static uint32_t prev_sched_tick = 0;
    static uint8_t oldest_slot = 0u;  /* round-robin fallback when full */
    uint32_t now = TMOS_GetSystemClock();
    uint32_t delta_ms = (now - prev_sched_tick) * SYSTEM_TIME_MICROSEN / 1000u;
    uint8_t ret;
    uint8_t slot;
    prev_sched_tick = now;

    if(len > CHAR_ECHO_MAX_LEN)
        len = CHAR_ECHO_MAX_LEN;

    /* Find a free slot; if full, overwrite the oldest */
    slot = CHAR_ECHO_QUEUE_SIZE;  /* sentinel: no free slot */
    {
        uint8_t i;
        for(i = 0u; i < CHAR_ECHO_QUEUE_SIZE; i++)
        {
            if(!g_charEchoQueue[i].pending)
            {
                slot = i;
                break;
            }
        }
    }
    if(slot >= CHAR_ECHO_QUEUE_SIZE)
    {
        slot = oldest_slot;
        oldest_slot = (uint8_t)((oldest_slot + 1u) % CHAR_ECHO_QUEUE_SIZE);
    }
    g_charEchoQueue[slot].which = which;
    g_charEchoQueue[slot].len = len;
    tmos_memcpy(g_charEchoQueue[slot].data, data, len);
    g_charEchoQueue[slot].pending = 1;  /* pending 必须在数据就绪后才置位 */
    ret = tmos_start_task(Peripheral_TaskID, CHAR_ECHO_DEFERRED_EVT, 0u);
    PRINT("[ECHO] sched: tick=%lu delta=%lums ret=%u which=0x%02X slot=%u\n",
          (unsigned long)now, (unsigned long)delta_ms, (unsigned)ret, (unsigned)which, (unsigned)slot);
    if(!ret)
    {
        /* Timer start failed — fallback to synchronous notify */
        g_charEchoQueue[slot].pending = 0u;
        if(which & ECHO_MODESTATE1_FLAG)
        {
            uint8_t idx = which & ~ECHO_MODESTATE1_FLAG;
            if(idx == MODESTATE1_CHAR1)
                MODESTATE1_Char1Notify(g_charEchoQueue[slot].data, g_charEchoQueue[slot].len);
            else if(idx == MODESTATE1_CHAR3)
                MODESTATE1_Char3Notify(g_charEchoQueue[slot].data, g_charEchoQueue[slot].len);
            else if(idx == MODESTATE1_CHAR5)
                MODESTATE1_Char5Notify(g_charEchoQueue[slot].data, g_charEchoQueue[slot].len);
            else if(idx == MODESTATE1_CHAR6)
                MODESTATE1_Char6Notify(g_charEchoQueue[slot].data, g_charEchoQueue[slot].len);
        }
        else
            modegroup1_notify_by_which(which, g_charEchoQueue[slot].data, g_charEchoQueue[slot].len);
    }
}

__attribute__((section(".highcode")))
/* 按 which 分发 MODEGROUP1 通知到对应 CHAR 的 Profile 层 Notify 函数 */
static bStatus_t modegroup1_notify_by_which(uint8_t which, uint8_t *pValue, uint16_t len)
{
    attHandleValueNoti_t noti;
    {
        uint32_t _ua = LL_GetNumberOfUnAckPacket(peripheralConnList.connHandle);
        if(_ua > 0u) PRINT("LL_UNACK[MG1]: %lu which=%u\n", (unsigned long)_ua, (unsigned)which);
    }
    bStatus_t st;
    if(peripheralConnList.connHandle == INVALID_CONNHANDLE)
        return bleNotConnected;
    if(len == 0u)
        return INVALIDPARAMETER;
    if(len > (peripheralMTU - 3u))
        return bleInvalidRange;

    noti.len = len;
    noti.pValue = GATT_bm_alloc(peripheralConnList.connHandle, ATT_HANDLE_VALUE_NOTI, noti.len, NULL, 0);
    if(noti.pValue == NULL)
        return bleMemAllocError;

    tmos_memcpy(noti.pValue, pValue, noti.len);
    switch(which)
    {
    case MODEGROUP1_CHAR5:  st = MODEGROUP1_Notify_CHAR5(peripheralConnList.connHandle, &noti); break;
    case MODEGROUP1_CHAR7:  st = MODEGROUP1_Notify_CHAR7(peripheralConnList.connHandle, &noti); break;
    case MODEGROUP1_CHAR9:  st = MODEGROUP1_Notify_CHAR9(peripheralConnList.connHandle, &noti); break;
    case MODEGROUP1_CHAR11: st = MODEGROUP1_Notify_CHAR11(peripheralConnList.connHandle, &noti); break;
    case MODEGROUP1_CHAR13: st = MODEGROUP1_Notify_CHAR13(peripheralConnList.connHandle, &noti); break;
    case MODEGROUP1_CHAR15: st = MODEGROUP1_Notify_CHAR15(peripheralConnList.connHandle, &noti); break;
    case MODEGROUP1_CHAR17: st = MODEGROUP1_Notify_CHAR17(peripheralConnList.connHandle, &noti); break;
    case MODEGROUP1_CHAR19: st = MODEGROUP1_Notify_CHAR19(peripheralConnList.connHandle, &noti); break;
    default:
        st = INVALIDPARAMETER;
        break;
    }

    /* Follow original notify wrappers: free bm buffer on any send failure. */
    if(st != SUCCESS)
    {
        GATT_bm_free((gattMsg_t *)&noti, ATT_HANDLE_VALUE_NOTI);
    }
    return st;
}

/* 扇出通知队列单步调度（逐个发送，带重试） */
static void modegroup1_fanout_notify_step(void)
{
    modegroup1_fanout_item_t *it;
    bStatus_t st;
    if(!g_modegroup1FanoutActive)
        return;
    if(peripheralConnList.connHandle == INVALID_CONNHANDLE)
    {
        g_modegroup1FanoutActive = 0u;
        return;
    }
    if(g_modegroup1FanoutIndex >= g_modegroup1FanoutCount)
    {
        BYD_TLOG_STATE2("State2 fanout queue done: count=%u\n", (unsigned)g_modegroup1FanoutCount);
        g_modegroup1FanoutActive = 0u;
        if(g_modegroup1FanoutDirty)
        {
            g_modegroup1FanoutDirty = 0u;
            BYD_TLOG_STATE2("State2 fanout queue restart: apply coalesced latest snapshot\n");
            notify_modegroup1_sync_params_all();
        }
        return;
    }

    it = &g_modegroup1FanoutQ[g_modegroup1FanoutIndex];
    st = modegroup1_notify_by_which(it->which, it->data, it->len);
    if(st == SUCCESS)
    {
        BYD_TLOG_STATE2("State2 fanout queue send ok: idx=%u which=0x%02X len=%u\n",
              (unsigned)g_modegroup1FanoutIndex, (unsigned)it->which, (unsigned)it->len);
        g_modegroup1FanoutIndex++;
        tmos_start_task(Peripheral_TaskID, MODEGROUP1_FANOUT_NOTIFY_EVT, MODEGROUP1_FANOUT_NOTIFY_GAP_MS);
        return;
    }

    if(st == blePending && it->retry < MODEGROUP1_FANOUT_RETRY_MAX)
    {
        uint16_t retryDelay;
        it->retry++;
        retryDelay = (uint16_t)(MODEGROUP1_FANOUT_RETRY_MS + ((uint16_t)it->retry * 4u));
        BYD_TLOG_STATE2("State2 fanout queue pending: idx=%u which=0x%02X retry=%u/%u\n",
              (unsigned)g_modegroup1FanoutIndex, (unsigned)it->which,
              (unsigned)it->retry, (unsigned)MODEGROUP1_FANOUT_RETRY_MAX);
        tmos_start_task(Peripheral_TaskID, MODEGROUP1_FANOUT_NOTIFY_EVT, retryDelay);
        return;
    }

    BYD_TLOG_STATE2("State2 fanout queue drop: idx=%u which=0x%02X st=0x%02X retry=%u\n",
          (unsigned)g_modegroup1FanoutIndex, (unsigned)it->which, (unsigned)st, (unsigned)it->retry);
    g_modegroup1FanoutIndex++;
    tmos_start_task(Peripheral_TaskID, MODEGROUP1_FANOUT_NOTIFY_EVT, MODEGROUP1_FANOUT_NOTIFY_GAP_MS);
}

/* 从运行时状态填充 18 字节 State2 载荷 */
__attribute__((section(".highcode")))
static void fill_state2_payload_from_runtime(uint8_t out18[18])
{
    out18[0]  = frame.payload.sleep_switch;
    out18[1]  = frame.payload.color_mode;
    out18[2]  = frame.payload.run_mode;
    out18[3]  = frame.payload.light_dir;
    out18[4]  = frame.payload.auto_bright_switch;
    out18[5]  = frame.payload.auto_bright_val;
    out18[6]  = frame.payload.manual_bright_val;
    out18[7]  = frame.payload.custom_rgb[0];
    out18[8]  = frame.payload.custom_rgb[1];
    out18[9]  = frame.payload.custom_rgb[2];
    out18[10] = frame.payload.grad_start_rgb[0];
    out18[11] = frame.payload.grad_start_rgb[1];
    out18[12] = frame.payload.grad_start_rgb[2];
    out18[13] = frame.payload.grad_end_rgb[0];
    out18[14] = frame.payload.grad_end_rgb[1];
    out18[15] = frame.payload.grad_end_rgb[2];
    out18[16] = frame.payload.race_mode;
    out18[17] = frame.payload.flicker_freq;
}

/* 发送 State2 同步快照（连接/参数变化/响应） */
__attribute__((section(".highcode")))
static void notify_state2_sync_snapshot(uint8_t flag)
{
#if (BYD_STATE2_SYNC_NOTIFY_ENABLE)
    uint8_t payload18[18];
    uint8_t frameBuf[32];
    uint16_t n;
    uint8_t seq = g_state2SyncSeq++;
    uint16_t effMtu = ATT_MTU_SIZE;

    if(peripheralConnList.connHandle == INVALID_CONNHANDLE)
        return;

            /* 参数变化全量同步包发出时，本灯重置呼吸相位。 */
    if((flag == 0x01u) &&
       (frame.payload.run_mode == MODE_BREATH) &&
       (frame.payload.race_mode == RACE_MODE_OFF) &&
       (frame.payload.sleep_switch != 0u))
    {
        Effect_Breath_ResetPhase();
    }

    {
        uint16_t m = ATT_GetMTU(peripheralConnList.connHandle);
        if(m >= ATT_MTU_SIZE)
            effMtu = m;
        else if(peripheralMTU >= ATT_MTU_SIZE)
            effMtu = peripheralMTU;
    }

    fill_state2_payload_from_runtime(payload18);
    PRINT("[DBG] State2 TX: mode=%u race=%u flicker=%u custom=[%02X%02X%02X] grad=[%02X%02X%02X]->[%02X%02X%02X]\n",
          (unsigned)frame.payload.color_mode,
          (unsigned)frame.payload.race_mode,
          (unsigned)frame.payload.flicker_freq,
          payload18[7], payload18[8], payload18[9],
          payload18[10], payload18[11], payload18[12],
          payload18[13], payload18[14], payload18[15]);
    n = build_state2_sync_frame(frameBuf, seq, flag, payload18);
    /* Read(0x0018) should return the latest sync content, not stale zeros.
     * Keep CHAR3 value aligned with the framed State2 payload (includes current flag).
     */
    {
        bStatus_t st = MODESTATE1_SetParameter(MODESTATE1_CHAR3, (uint8_t)n, frameBuf);
        if(st != SUCCESS)
        {
            BYD_TLOG_STATE2("State2 readback cache update failed: st=0x%02X len=%u\n",
                  (unsigned)st, (unsigned)n);
        }
    }
    if((uint16_t)(effMtu - 3u) < n)
    {
        /* 按手册：State2 业务帧固定 30B（含 A9 CE 31...CRC...4E），但 notify 单包上限为 (ATT_MTU-3)。
         * 这里每次发送前都用 ATT_GetMTU() 获取当前协商 MTU（effMtu），若不足以承载 30B 业务帧，
         * 则降级发送 16B 裸 payload（不带 header/opcode/len/crc/tail），保证默认 MTU=23 也能收到同步数据。
         */
        BYD_TLOG_STATE2("State2 sync notify downgrade: flag=0x%02X seq=%u frame_len=%u -> raw18 (mtu=%u)\n",
              (unsigned)flag, (unsigned)seq, (unsigned)n, (unsigned)effMtu);
        dump_hex_prefix("State2 notify(raw18)", payload18, 18u, 18u);
        MODESTATE1_Char3Notify(payload18, 18);
    }
    else
    {
        BYD_TLOG_STATE2("State2 sync notify: flag=0x%02X seq=%u len=%u mtu=%u\n",
              (unsigned)flag, (unsigned)seq, (unsigned)n, (unsigned)effMtu);
        dump_hex_prefix("State2 notify(frame32)", frameBuf, n, n);
        MODESTATE1_Char3Notify(frameBuf, n);
    }
#else
    (void)flag;
#endif
}

/* 同步参数对应的 6 个特性（ModeGroup1）：
 * - 0x000F MODEGROUP1_CHAR5  : 运行模式
 * - 0x0010 MODEGROUP1_CHAR7  : 光效方向
 * - 0x0011 MODEGROUP1_CHAR9  : 颜色方式
 * - 0x0012 MODEGROUP1_CHAR11 : 颜色参数（18字节 hex string）
 * - 0x0013 MODEGROUP1_CHAR13 : 自动亮度开关
 * - 0x0014 MODEGROUP1_CHAR15 : 手动亮度值（0~100）
 */
/* 全量同步所有 MODEGROUP1 参数（扇出通知） */
static void notify_modegroup1_sync_params_all(void)
{
#if (BYD_STATE2_SYNC_NOTIFY_ENABLE)
    uint8_t c5[1];
    uint8_t c7[1];
    uint8_t c9[1];
    uint8_t c13[1];
    uint8_t c15[1];
    uint8_t c11[18];

    if(peripheralConnList.connHandle == INVALID_CONNHANDLE)
        return;

    /* If a previous fanout round is still draining, coalesce to latest snapshot
     * and replay once after current round completes. This avoids queue rebuild storms.
     */
    if(g_modegroup1FanoutActive)
    {
        g_modegroup1FanoutDirty = 1u;
        BYD_TLOG_STATE2("State2 fanout queue coalesce: active idx=%u/%u\n",
              (unsigned)g_modegroup1FanoutIndex, (unsigned)g_modegroup1FanoutCount);
        return;
    }

    /* Build payload exactly by read contract, then notify with returned length. */
    {
        uint16_t l5  = modegroup1_build_notify_from_read_contract(MODEGROUP1_CHAR5,  c5,  sizeof(c5));
        uint16_t l7  = modegroup1_build_notify_from_read_contract(MODEGROUP1_CHAR7,  c7,  sizeof(c7));
        uint16_t l9  = modegroup1_build_notify_from_read_contract(MODEGROUP1_CHAR9,  c9,  sizeof(c9));
        uint16_t l11 = modegroup1_build_notify_from_read_contract(MODEGROUP1_CHAR11, c11, sizeof(c11));
        uint16_t l13 = modegroup1_build_notify_from_read_contract(MODEGROUP1_CHAR13, c13, sizeof(c13));
        uint16_t l15 = modegroup1_build_notify_from_read_contract(MODEGROUP1_CHAR15, c15, sizeof(c15));

        BYD_TLOG_STATE2("State2 fanout notify(read-ref): c5=%u c7=%u c9=%u c13=%u c15=%u c11=%c%c%c%c%c%c...\n",
              (unsigned)c5[0],
              (unsigned)c7[0],
              (unsigned)c9[0],
              (unsigned)c13[0],
              (unsigned)c15[0],
              c11[0], c11[1], c11[2], c11[3], c11[4], c11[5]);
        BYD_TLOG_STATE2("State2 fanout notify(read-ref): len c5=%u c7=%u c9=%u c11=%u c13=%u c15=%u\n",
              (unsigned)l5, (unsigned)l7, (unsigned)l9, (unsigned)l11, (unsigned)l13, (unsigned)l15);

        g_modegroup1FanoutCount = 0u;
        g_modegroup1FanoutIndex = 0u;
        g_modegroup1FanoutActive = 0u;

        if(l5 > 0u)
        {
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].which = MODEGROUP1_CHAR5;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].len = (uint8_t)l5;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].retry = 0u;
            tmos_memcpy(g_modegroup1FanoutQ[g_modegroup1FanoutCount].data, c5, l5);
            g_modegroup1FanoutCount++;
        }
        if(l7 > 0u)
        {
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].which = MODEGROUP1_CHAR7;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].len = (uint8_t)l7;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].retry = 0u;
            tmos_memcpy(g_modegroup1FanoutQ[g_modegroup1FanoutCount].data, c7, l7);
            g_modegroup1FanoutCount++;
        }
        if(l9 > 0u)
        {
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].which = MODEGROUP1_CHAR9;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].len = (uint8_t)l9;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].retry = 0u;
            tmos_memcpy(g_modegroup1FanoutQ[g_modegroup1FanoutCount].data, c9, l9);
            g_modegroup1FanoutCount++;
        }
        if(l11 > 0u)
        {
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].which = MODEGROUP1_CHAR11;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].len = (uint8_t)l11;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].retry = 0u;
            tmos_memcpy(g_modegroup1FanoutQ[g_modegroup1FanoutCount].data, c11, l11);
            g_modegroup1FanoutCount++;
        }
        if(l13 > 0u)
        {
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].which = MODEGROUP1_CHAR13;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].len = (uint8_t)l13;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].retry = 0u;
            tmos_memcpy(g_modegroup1FanoutQ[g_modegroup1FanoutCount].data, c13, l13);
            g_modegroup1FanoutCount++;
        }
        if(l15 > 0u)
        {
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].which = MODEGROUP1_CHAR15;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].len = (uint8_t)l15;
            g_modegroup1FanoutQ[g_modegroup1FanoutCount].retry = 0u;
            tmos_memcpy(g_modegroup1FanoutQ[g_modegroup1FanoutCount].data, c15, l15);
            g_modegroup1FanoutCount++;
        }

        if(g_modegroup1FanoutCount > 0u)
        {
            g_modegroup1FanoutActive = 1u;
            BYD_TLOG_STATE2("State2 fanout queue arm: count=%u\n", (unsigned)g_modegroup1FanoutCount);
            tmos_start_task(Peripheral_TaskID, MODEGROUP1_FANOUT_NOTIFY_EVT, MODEGROUP1_FANOUT_START_DELAY_MS);
        }
    }
#endif
}

/*===========================================================================
 * Char11 颜色解析（hex/UTF-8/二进制多格式兼容）
 *===========================================================================*/

/* 尝试解析 hexN 字符串（如 "FF00AA" → 3 字节） */
static int char11_try_parse_hexN(const uint8_t *p, uint8_t hex_len, uint8_t *out, uint8_t out_len)
{
    uint8_t i;

    for (i = 0; i < hex_len; i++)
    {
        if (char11_hex_nibble(p[i]) > 15)
            return -1;
    }
    for (i = 0; i < out_len; i++)
    {
        uint8_t hi = char11_hex_nibble(p[2 * i]);
        uint8_t lo = char11_hex_nibble(p[2 * i + 1]);
        out[i] = (uint8_t)((hi << 4) | lo);
    }
    return 0;
}

/* UTF-8 解码下一个码点（返回字节数，0=结束，-1=错误） */
static int char11_utf8_decode_next(const uint8_t *buf, uint16_t len, uint16_t *pos, uint32_t *cp)
{
    uint16_t i = *pos;

    if (i >= len)
        return -1;
    {
        uint8_t c0 = buf[i];
        if (c0 < 0x80u)
        {
            *cp = c0;
            *pos = (uint16_t)(i + 1);
            return 0;
        }
        if ((c0 & 0xE0u) == 0xC0u)
        {
            if (i + 1 >= len)
                return -1;
            {
                uint8_t c1 = buf[i + 1];
                if ((c1 & 0xC0u) != 0x80u)
                    return -1;
                *cp = ((uint32_t)(c0 & 0x1Fu) << 6) | (c1 & 0x3Fu);
                if (*cp < 0x80u)
                    return -1;
                *pos = (uint16_t)(i + 2);
                return 0;
            }
        }
        if ((c0 & 0xF0u) == 0xE0u)
        {
            if (i + 2 >= len)
                return -1;
            {
                uint8_t c1 = buf[i + 1];
                uint8_t c2 = buf[i + 2];
                if (((c1 | c2) & 0xC0u) != 0x80u)
                    return -1;
                *cp = ((uint32_t)(c0 & 0x0Fu) << 12) | ((uint32_t)(c1 & 0x3Fu) << 6) | (c2 & 0x3Fu);
                if (*cp < 0x800u)
                    return -1;
                *pos = (uint16_t)(i + 3);
                return 0;
            }
        }
        if ((c0 & 0xF8u) == 0xF0u)
        {
            if (i + 3 >= len)
                return -1;
            {
                uint8_t c1 = buf[i + 1];
                uint8_t c2 = buf[i + 2];
                uint8_t c3 = buf[i + 3];
                if (((c1 | c2 | c3) & 0xC0u) != 0x80u)
                    return -1;
                *cp = ((uint32_t)(c0 & 0x07u) << 18) | ((uint32_t)(c1 & 0x3Fu) << 12) | ((uint32_t)(c2 & 0x3Fu) << 6) | (c3 & 0x3Fu);
                if (*cp < 0x10000u || *cp > 0x10FFFFu)
                    return -1;
                *pos = (uint16_t)(i + 4);
                return 0;
            }
        }
    }
    return -1;
}

/* 尝试解析 18 字节 UTF-8 颜色（9 个码点 → 9 字节 RGB） */
static int char11_try_parse_utf8_18(const uint8_t *p, uint8_t out[9])
{
    uint16_t pos = 0;
    uint8_t n;

    for (n = 0; n < 9; n++)
    {
        uint32_t cp;

        if (char11_utf8_decode_next(p, 18, &pos, &cp) != 0)
            return -1;
        out[n] = (uint8_t)(cp & 0xFFu);
    }
    if (pos != 18)
        return -1;
    return 0;
}

/* Parse CHAR11 payload into a normalized 9-byte RGB tuple; return 0 on success.
 * Strategy (order-preserving, length-tolerant):
 * 1) Scan incoming bytes sequentially and collect hex chars only.
 * 2) Prefer hex decode in this priority:
 *    - >=18 hex chars -> 9-byte full payload
 *    - >=12 hex chars -> 6-byte compact payload (expanded to 9 bytes)
 *    - >=6  hex chars -> 3-byte single color (expanded to 9 bytes)
 *    - ==3  hex chars -> shorthand RGB nibble (expanded to 9 bytes)
 * 3) If hex chars are insufficient, fallback to raw slicing:
 *    - len>=9 -> first 9 raw bytes
 *    - len>=3 -> first 3 raw bytes (expanded to 9 bytes)
 */
static int char11_parse_color_payload(const uint8_t *p, uint16_t len, uint8_t out[9])
{
    uint8_t hexbuf[18];
    uint8_t tmp6[6];
    uint8_t tmp3[3];
    uint8_t hex_n = 0u;
    uint8_t i;

    /* expand 6-byte compact color into 9-byte tuple:
     * custom[0..2], grad_start[0..2], grad_end=grad_start
     */
#define CHAR11_EXPAND_6_TO_9()   \
    do {                         \
        out[0] = tmp6[0];        \
        out[1] = tmp6[1];        \
        out[2] = tmp6[2];        \
        out[3] = tmp6[3];        \
        out[4] = tmp6[4];        \
        out[5] = tmp6[5];        \
        out[6] = tmp6[3];        \
        out[7] = tmp6[4];        \
        out[8] = tmp6[5];        \
    } while(0)

    /* expand single RGB (3-byte) into 9-byte tuple:
     * custom=grad_start=grad_end=RGB
     */
#define CHAR11_EXPAND_3_TO_9()   \
    do {                         \
        out[0] = tmp3[0];        \
        out[1] = tmp3[1];        \
        out[2] = tmp3[2];        \
        out[3] = tmp3[0];        \
        out[4] = tmp3[1];        \
        out[5] = tmp3[2];        \
        out[6] = tmp3[0];        \
        out[7] = tmp3[1];        \
        out[8] = tmp3[2];        \
    } while(0)

    if (len == 0u)
        return -1;

    /* General strategy: sequentially collect hex chars from incoming stream.
     * Length may be variable and payload may contain extra bytes.
     */
    for (i = 0u; i < len && hex_n < 18u; i++)
    {
        if (char11_hex_nibble(p[i]) <= 15u)
            hexbuf[hex_n++] = p[i];
    }
    if (hex_n >= 18u)
    {
        if (char11_try_parse_hexN(hexbuf, 18u, out, 9u) == 0)
            return 0;
    }
    if (hex_n >= 12u)
    {
        if (char11_try_parse_hexN(hexbuf, 12u, tmp6, 6u) == 0)
        {
            CHAR11_EXPAND_6_TO_9();
            return 0;
        }
    }
    if (hex_n >= 6u)
    {
        if (char11_try_parse_hexN(hexbuf, 6u, tmp3, 3u) == 0)
        {
            CHAR11_EXPAND_3_TO_9();
            return 0;
        }
    }
    if (hex_n == 3u)
    {
        /* shorthand RGB nibble text, e.g. "f62" -> FF 66 22 */
        tmp3[0] = (uint8_t)((char11_hex_nibble(hexbuf[0]) << 4) | char11_hex_nibble(hexbuf[0]));
        tmp3[1] = (uint8_t)((char11_hex_nibble(hexbuf[1]) << 4) | char11_hex_nibble(hexbuf[1]));
        tmp3[2] = (uint8_t)((char11_hex_nibble(hexbuf[2]) << 4) | char11_hex_nibble(hexbuf[2]));
        CHAR11_EXPAND_3_TO_9();
        return 0;
    }

    /* Raw fallback: sequential slicing. */
    if (len >= 9u)
    {
        tmos_memcpy(out, p, 9u);
        return 0;
    }
    if (len >= 3u)
    {
        tmos_memcpy(tmp3, p, 3u);
        CHAR11_EXPAND_3_TO_9();
        return 0;
    }

#undef CHAR11_EXPAND_6_TO_9
#undef CHAR11_EXPAND_3_TO_9
    return -1;
}

/* 9 字节 RGB 编码为 18 字符 hex 字符串 */
static void char11_encode_hex18(const uint8_t in9[9], uint8_t out18[18])
{
    static const uint8_t hex_lut[16] = "0123456789abcdef";
    uint8_t i;

    for(i = 0; i < 9u; i++)
    {
        out18[(uint8_t)(i * 2u)] = hex_lut[(uint8_t)(in9[i] >> 4)];
        out18[(uint8_t)(i * 2u + 1u)] = hex_lut[(uint8_t)(in9[i] & 0x0Fu)];
    }
}

/*===========================================================================
 * GATT Change 回调实现（车机写入处理核心逻辑）
 *===========================================================================*/

static void MODEGROUP1ChangeCB(uint8_t paramID, uint8_t *pValue, uint16_t len)
{
    switch(paramID)
    {
        case MODEGROUP1_CHAR1:
        {
            PRINT("MODEGROUP1 ChangeCB CHAR1 (车机自定义名称).. \n");
            PRINT("New name: %s\n", pValue);

            // 同步更新GATT设备名称
            GGS_SetParameter(GGS_DEVICE_NAME_ATT, len, pValue);

            // 同步更新扫描响应数据中的设备名称
            // scanRspData[31]: [0]=len [1]=type [2..27]=name(26B) [28..30]=TxPower(3B)
            uint8_t nameLen = len;
            if(nameLen > 26)
            {
                nameLen = 26;
                while(nameLen > 0 && (pValue[nameLen - 1] & 0xC0) == 0x80)
                    nameLen--;
            }

            scanRspData[0] = nameLen + 1; // 长度字段（含类型字节）
            tmos_memcpy(&scanRspData[2], pValue, nameLen);
            // 恢复 Tx power level（被截断后需要重新填充）
            scanRspData[nameLen + 2] = 0x02;
            scanRspData[nameLen + 3] = GAP_ADTYPE_POWER_LEVEL;
            scanRspData[nameLen + 4] = 4;

            // 更新扫描响应数据
            GAPRole_SetParameter(GAPROLE_SCAN_RSP_DATA, sizeof(scanRspData), scanRspData);
            // schedule_char_echo(MODEGROUP1_CHAR1, pValue, (uint8_t)len);
            PRINT("Device name updated in advertisement\n");

            // 持久化到 DataFlash
            ModeControl_SetCustomName(pValue, (uint8_t)len);
            schedule_deferred_save();
            break;
        }

        case MODEGROUP1_CHAR5: // 0x000F - 氛囲灯模式（常亮/呼吸/拾音/速度）
        {
         uint8_t newValue[OTA_CHAR1_LEN];
        tmos_memcpy(newValue, pValue, len);
        PRINT("MODEGROUP1 ChangeCB CHAR5 (氛囲灯模式).. \n");

        {
            /* 切换运行模式时自动关闭竞速模式 */
            if (frame.payload.race_mode != RACE_MODE_OFF)
            {
                frame.payload.race_mode = RACE_MODE_OFF;
                MODESTATE1_SetParameter(MODESTATE1_CHAR5, 1, &frame.payload.race_mode);
                MODESTATE1_Char5Notify(&frame.payload.race_mode, 1);
                // schedule_char_echo(MODESTATE1_CHAR5 | ECHO_MODESTATE1_FLAG, &frame.payload.race_mode, 1);
                PRINT("race_mode auto-off (run_mode changed)\n");
            }

        frame.payload.run_mode = (AmbientLightMode)(newValue[0] & 0x03);
        if (frame.payload.run_mode > MODE_SOUND_PICKUP)
            frame.payload.run_mode = MODE_CONSTANT_ON;
        MODEGROUP1Char5[0] = frame.payload.run_mode;
        PRINT("frame.payload.run_mode:%d\n", frame.payload.run_mode);
        /* ★ 呼吸相位同步：BLE 单独写入运行模式为呼吸时，重置相位 */
        if(frame.payload.run_mode == MODE_BREATH)
        {
            Effect_Breath_ResetPhase();
        }
        MODEGROUP1_Char5Notify(pValue, len);
        //schedule_char_echo(MODEGROUP1_CHAR5, pValue, (uint8_t)len);

        schedule_deferred_save();
        g_state2DeferredPending = 1u;
        tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);
        break;
        }
        }

        case MODEGROUP1_CHAR7: // 0x0010 - 光效方向（拾音渐变方向）
        {
        uint8_t newValue[OTA_CHAR1_LEN];
        tmos_memcpy(newValue, pValue, len);
        PRINT("MODEGROUP1 ChangeCB CHAR7 (光效方向).. \n");

        {
        frame.payload.light_dir = (uint8_t)(newValue[0] & 0x03);
        MODEGROUP1Char7[0] = frame.payload.light_dir;
        MODEGROUP1_Char7Notify(pValue, len);
        //schedule_char_echo(MODEGROUP1_CHAR7, pValue, (uint8_t)len);
        schedule_deferred_save();
        g_state2DeferredPending = 1u;
        tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);
        break;
        }
        }

    case MODEGROUP1_CHAR9: // 0x0011 - 灯效选择（运动/浪漫/冥想/森系/奇幻/单色/渐变色）
    {
                uint8_t newValue[OTA_CHAR1_LEN];
        tmos_memcpy(newValue, pValue, len);
        PRINT("MODEGROUP1 ChangeCB CHAR9 (灯效选择).. \n");

        {
        frame.payload.color_mode = (LightEffect)(newValue[0] & 0x07);
        MODEGROUP1Char9[0] = frame.payload.color_mode;
        MODEGROUP1_Char9Notify(MODEGROUP1Char9, 1);
        //schedule_char_echo(MODEGROUP1_CHAR9, MODEGROUP1Char9, 1);
        schedule_deferred_save();
        g_state2DeferredPending = 1u;
        tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);
        break;
        }
        }

    case MODEGROUP1_CHAR11: // 0x0012 - 颜色调节（单色 + 渐变色起止）
    {
        uint8_t newValue[OTA_CHAR1_LEN];
        uint8_t rgb9[9];
        uint8_t rgb_hex18[18];

        tmos_memcpy(newValue, pValue, len);
        PRINT("MODEGROUP1 ChangeCB CHAR11 (颜色调节) len=%d\n", len);

        if (char11_parse_color_payload(newValue, len, rgb9) != 0)
        {
            PRINT("CHAR11: unsupported len or bad payload (need 9 raw, 12/13 hex, or 18 utf8/hex)\n");
            break;
        }
        PRINT("[DBG] CHAR11 parsed: custom=[%02X%02X%02X] grad_start=[%02X%02X%02X] grad_end=[%02X%02X%02X]\n",
              rgb9[0], rgb9[1], rgb9[2], rgb9[3], rgb9[4], rgb9[5], rgb9[6], rgb9[7], rgb9[8]);

        frame.payload.custom_rgb[0] = rgb9[0];
        frame.payload.custom_rgb[1] = rgb9[1];
        frame.payload.custom_rgb[2] = rgb9[2];
        frame.payload.grad_start_rgb[0] = rgb9[3];
        frame.payload.grad_start_rgb[1] = rgb9[4];
        frame.payload.grad_start_rgb[2] = rgb9[5];
        frame.payload.grad_end_rgb[0] = rgb9[6];
        frame.payload.grad_end_rgb[1] = rgb9[7];
        frame.payload.grad_end_rgb[2] = rgb9[8];

        PRINT("Color values: custom_rgb=[0x%02X, 0x%02X, 0x%02X], grad_start=[0x%02X, 0x%02X, 0x%02X], grad_end=[0x%02X, 0x%02X, 0x%02X]\n",
              frame.payload.custom_rgb[0], frame.payload.custom_rgb[1], frame.payload.custom_rgb[2],
              frame.payload.grad_start_rgb[0], frame.payload.grad_start_rgb[1], frame.payload.grad_start_rgb[2],
              frame.payload.grad_end_rgb[0], frame.payload.grad_end_rgb[1], frame.payload.grad_end_rgb[2]);

        char11_encode_hex18(rgb9, rgb_hex18);
        tmos_memset(MODEGROUP1Char11, 0, MODEGROUP1_CHAR11_LEN);
        tmos_memcpy(MODEGROUP1Char11, rgb_hex18, 18);
        MODEGROUP1_Char11Notify(MODEGROUP1Char11, 18);
        //schedule_char_echo(MODEGROUP1_CHAR11, MODEGROUP1Char11, 18);
        schedule_deferred_save();
        g_state2DeferredPending = 1u;
        tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);

        break;
    }
    
    case MODEGROUP1_CHAR13: // 0x0013 - 自动/手动亮度切换
    {
        uint8_t newValue[OTA_CHAR1_LEN];
        tmos_memcpy(newValue, pValue, len);
        PRINT("MODEGROUP1 ChangeCB CHAR13 (自动/手动亮度切换).. \n");

        {
        frame.payload.auto_bright_switch = (BrightnessMode)(newValue[0] & 0x01);
        MODEGROUP1Char13[0] = frame.payload.auto_bright_switch;
        PRINT("frame.payload.auto_bright_switch:%d\n", frame.payload.auto_bright_switch);
        MODEGROUP1_Char13Notify(pValue, len);
        //schedule_char_echo(MODEGROUP1_CHAR13, pValue, (uint8_t)len);
        schedule_deferred_save();
        g_state2DeferredPending = 1u;
        tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);
        break;
        }
        }

    case MODEGROUP1_CHAR15: // 0x0014 - 亮度调整（0-100）
    {
        uint8_t newValue[OTA_CHAR1_LEN];
        uint8_t Brightness;
        uint16_t i;
        uint16_t dec = 0;

        tmos_memcpy(newValue, pValue, len);
        PRINT("MODEGROUP1 ChangeCB CHAR15 (亮度调整).. \n");

        if(len == 1)
        {
            Brightness = newValue[0];
        }
        else
        {
            for(i = 0; i < len; i++)
            {
                if(newValue[i] < '0' || newValue[i] > '9')
                {
                    dec = 0;
                    break;
                }
                dec = (uint16_t)(dec * 10u + (uint16_t)(newValue[i] - '0'));
            }
            Brightness = (dec > 255u) ? 255u : (uint8_t)dec;
        }
        if(Brightness > 100u)
            Brightness = 100u;
        PRINT("Brightness parsed=%u (len=%u)\n", (unsigned)Brightness, (unsigned)len);
        frame.payload.manual_bright_val = Brightness;
        MODEGROUP1Char15[0] = frame.payload.manual_bright_val;
        MODEGROUP1_Char15Notify(MODEGROUP1Char15, 1);
        //schedule_char_echo(MODEGROUP1_CHAR15, MODEGROUP1Char15, 1);
        schedule_deferred_save();
        g_state2DeferredPending = 1u;
        tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);

        break;
        
    }

    case MODEGROUP1_CHAR17: // 0x0015 智慧物联控制
    {
        uint8_t newValue[OTA_CHAR1_LEN];
        ALLTouchAction action;

        tmos_memcpy(newValue, pValue, len);
        PRINT("MODEGROUP1 ChangeCB CHAR17 (智慧物联控制).. \n");

        action = (ALLTouchAction)(newValue[0] & 0x01u); /* 0=双击, 1=长按 */
        PRINT("Touch action:%d (0=双击, 1=长按)\n", (int)action);
        ModeControl_SetTouchAction(action);
        MODEGROUP1Char17[0] = action;
        
        // 回复车机 (deferred)
        MODEGROUP1_Char17Notify(pValue, len);
        //schedule_char_echo(MODEGROUP1_CHAR17, pValue, (uint8_t)len);


        break;
    }

    case MODEGROUP1_CHAR19: // 0x0016 智慧物联控制 - 模式切换（单色 + 渐变色起止）/
    {

                uint8_t newValue[OTA_CHAR1_LEN];
        tmos_memcpy(newValue, pValue, len);
            BYD_TLOG_GATT("MODEGROUP1 ChangeCB CHAR19 (模式切换).. \n");

        if(len >= 2)
        {
            uint8_t direction = newValue[0]; // 0=下滑, 1=上滑
            uint8_t steps = newValue[1];     // 1~6
            BYD_TLOG_TOUCH("TouchSlide: direction=%d (0=下滑, 1=上滑), steps=%d\n",direction,steps);
            ModeControl_SetTouchSlide(direction, steps);
            MODEGROUP1Char19[0] = direction;                            
        }
        
        // 回复车机 (deferred)
        MODEGROUP1_Char19Notify(pValue, len);
        //schedule_char_echo(MODEGROUP1_CHAR19, pValue, (uint8_t)len);


        break;
    }

        default:
            // should not reach here!
            break;
    }
}

static void MODESTATE1ChangeCB(uint8_t paramID, uint8_t *pValue, uint16_t len)
{
    switch (paramID)
    {
        case MODESTATE1_CHAR1: // State1 (0x0017) - 虚拟按键
        {
            uint8_t newValue[OTA_CHAR1_LEN];
            tmos_memcpy(newValue, pValue, len);
            BYD_TLOG_GATT("MODESTATE1 ChangeCB CHAR1 (虚拟按键).. \n");
            
            uint8_t action = newValue[0] & 0x01;
            BYD_TLOG_GATT("VirtualButton:%d (0=关闭/休眠灯灭通讯不断, 1=打开恢复亮灯)\n",action);
            
            if(action == 1)
            {
                 frame.payload.sleep_switch =1;
            }
            else
            {
                 frame.payload.sleep_switch =0;
            }

            /* 同步更新 GATT 属性，确保车机 read CHAR1/CHAR2 能拿到最新值 */
            MODESTATE1_SetParameter(MODESTATE1_CHAR1, 1, &frame.payload.sleep_switch);

            // 回复车机 (deferred)
            MODESTATE1_Char1Notify(pValue, len);
            //schedule_char_echo(MODESTATE1_CHAR1 | ECHO_MODESTATE1_FLAG, pValue, (uint8_t)len);
            schedule_deferred_save();
            g_state2DeferredPending = 1u;
            tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);
            break;
        }

        case MODESTATE1_CHAR3: // State2 (0x0018) - 左右灯同步设置项
        {
            uint8_t newValue[MODESTATE1_CHAR3_LEN];
            uint8_t syncPayload[18];
            uint8_t appliedPayload[18];
            uint8_t syncSeq = 0;
            uint8_t hadFrame = 0;
            uint8_t notifyBuf[32];
            uint16_t notifyLen = len;
            tmos_memcpy(newValue, pValue, len);
            BYD_TLOG_GATT("MODESTATE1 ChangeCB CHAR3 (左右灯同步设置).. \n");

            BYD_TLOG_STATE2("SyncData: len=%d\n",len);
            for(int i = 0; i < len; i++)
            {
                BYD_TLOG_STATE2("  [%d]: 0x%02X\n", i, newValue[i]);
            }
            if(len >= 30u && newValue[0] == 0xA9u && newValue[1] == 0xCEu && newValue[2] == 0x31u)
            {
                uint16_t payloadLen = (uint16_t)(((uint16_t)newValue[9] << 8) | newValue[10]);
                uint16_t rxCrc, calcCrc;
                if(payloadLen == 20u && len >= 32u)
                {
                    rxCrc = (uint16_t)(((uint16_t)newValue[29] << 8) | newValue[30]);
                    calcCrc = sync_crc16_payload18(&newValue[11]);
                }
                else
                {
                    rxCrc = (uint16_t)(((uint16_t)newValue[27] << 8) | newValue[28]);
                    calcCrc = sync_crc16_payload16(&newValue[11]);
                }
                BYD_TLOG_STATE2("SyncData frame check: flag=0x%02X seq=%u opcode=0x%02X%02X plen=0x%02X%02X rx_crc=0x%04X calc_crc=0x%04X tail=0x%02X\n",
                      (unsigned)newValue[5], (unsigned)newValue[6],
                      (unsigned)newValue[7], (unsigned)newValue[8],
                      (unsigned)newValue[9], (unsigned)newValue[10],
                      (unsigned)rxCrc, (unsigned)calcCrc, (unsigned)newValue[29]);
            }
            if(!parse_state2_sync_payload(newValue, len, syncPayload, &syncSeq, &hadFrame))
            {
                BYD_TLOG_STATE2("SyncData parse failed: len=%u (need >=16 payload or 30-byte frame)\n", (unsigned)len);
                break;
            }
            if(hadFrame)
            {
                BYD_TLOG_STATE2("SyncData parsed as framed payload, seq=%u\n", (unsigned)syncSeq);
            }
            else
            {
                BYD_TLOG_STATE2("SyncData parsed as raw16 payload (no frame)\n");
            }
//////////////////////////////////// 按照 State2 协议载荷格式解析并同步到本地控制结构 /////////////////////////////////////
            /* Capture old state BEFORE applying — detect no-op sync to break
             * the feedback loop: head unit re-sends same state from other lamp. */
            uint8_t oldPayload[18];
            fill_state2_payload_from_runtime(oldPayload);
				    
				    // ================== 基础控制 ==================
				    frame.payload.sleep_switch        = syncPayload[0]; // 休眠开关
				    MODESTATE1_SetParameter(MODESTATE1_CHAR1, 1, &frame.payload.sleep_switch); /* 同步 GATT 属性 */
				    frame.payload.color_mode          = syncPayload[1]; // 颜色模式
				    frame.payload.run_mode            = syncPayload[2]; // 运行模式（常亮/呼吸/拾音）
				    frame.payload.light_dir           = syncPayload[3]; // 拾音方向
				    
				    frame.payload.auto_bright_switch  = syncPayload[4]; // 自动亮度开关
				    frame.payload.auto_bright_val     = syncPayload[5]; // 自动亮度值
				    frame.payload.manual_bright_val   = syncPayload[6]; // 手动亮度值
				    if(frame.payload.auto_bright_switch > BRIGHTNESS_MODE_AUTO)
				        frame.payload.auto_bright_switch = BRIGHTNESS_MODE_MANUAL;
				    if(frame.payload.auto_bright_val > 100u)
				        frame.payload.auto_bright_val = 100u;
				    if(frame.payload.manual_bright_val > 100u)
				        frame.payload.manual_bright_val = 100u;
				    
				    // 自定义单色
				    frame.payload.custom_rgb[0] 			= syncPayload[7];
				    frame.payload.custom_rgb[1] 			= syncPayload[8];
				    frame.payload.custom_rgb[2] 			= syncPayload[9];
				    
				    // 渐变色起止
				    frame.payload.grad_start_rgb[0]		= syncPayload[10];
				    frame.payload.grad_start_rgb[1]		= syncPayload[11];
				    frame.payload.grad_start_rgb[2]		= syncPayload[12];
				    frame.payload.grad_end_rgb[0] 		= syncPayload[13];
				    frame.payload.grad_end_rgb[1] 		= syncPayload[14];
				    frame.payload.grad_end_rgb[2] 		= syncPayload[15];

				    // 竞速模式
				    frame.payload.race_mode    = syncPayload[16];
				    frame.payload.flicker_freq = syncPayload[17];



				    ModeControl_SyncSettings(&frame, syncSeq);

                    if (hadFrame &&
                        (newValue[5] == 0x01u) && /* State2 flag: 参数变化/车机同步 */
                        (frame.payload.run_mode == MODE_BREATH) &&
                        (frame.payload.race_mode == RACE_MODE_OFF) &&
                        (frame.payload.sleep_switch != 0u))
                    {
                        Effect_Breath_ResetPhase();
                    }
///////////////////////////////////////////////////////////////////////////////////////////				               
            /* Build reply from actual runtime payload to keep car-side state
             * strictly consistent with what this lamp really applied.
             */
            fill_state2_payload_from_runtime(appliedPayload);
            if(memcmp(syncPayload, appliedPayload, 18u) != 0)
            {
                BYD_TLOG_STATE2("State2 applied differs from RX: "
                      "rx[m=%u c=%u d=%u br=%u] -> ap[m=%u c=%u d=%u br=%u]\n",
                      (unsigned)syncPayload[2], (unsigned)syncPayload[1], (unsigned)syncPayload[3], (unsigned)syncPayload[6],
                      (unsigned)appliedPayload[2], (unsigned)appliedPayload[1], (unsigned)appliedPayload[3], (unsigned)appliedPayload[6]);
            }

            /* 同步写入完成后：按需求除了 State2 回包外，还要把 6 个同步特性也 notify 一遍。
             * 这里先把 ModeGroup1 当前值更新到同步后的值，再统一 notify。
             */
            MODEGROUP1Char5[0] = frame.payload.run_mode;
            MODEGROUP1Char7[0] = frame.payload.light_dir;
            MODEGROUP1Char9[0] = frame.payload.color_mode;
            MODEGROUP1Char13[0] = frame.payload.auto_bright_switch;
            {
                uint8_t br = frame.payload.manual_bright_val;
                if(br > 100u)
                    br = 100u;
                MODEGROUP1Char15[0] = br;
            }
            {
                uint8_t rgb9[9];
                rgb9[0] = frame.payload.custom_rgb[0];
                rgb9[1] = frame.payload.custom_rgb[1];
                rgb9[2] = frame.payload.custom_rgb[2];
                rgb9[3] = frame.payload.grad_start_rgb[0];
                rgb9[4] = frame.payload.grad_start_rgb[1];
                rgb9[5] = frame.payload.grad_start_rgb[2];
                rgb9[6] = frame.payload.grad_end_rgb[0];
                rgb9[7] = frame.payload.grad_end_rgb[1];
                rgb9[8] = frame.payload.grad_end_rgb[2];
                char11_encode_hex18(rgb9, MODEGROUP1Char11);
            }

            PRINT("[DBG] State2 RX: mode=%u race=%u flicker=%u custom=[%02X%02X%02X] grad=[%02X%02X%02X]->[%02X%02X%02X]\n",
                  (unsigned)syncPayload[1],
                  (unsigned)syncPayload[16],
                  (unsigned)syncPayload[17],
                  syncPayload[7], syncPayload[8], syncPayload[9],
                  syncPayload[10], syncPayload[11], syncPayload[12],
                  syncPayload[13], syncPayload[14], syncPayload[15]);
            PRINT("[DBG] State2 memcmp(old,rx)=%d\n",
                  memcmp(syncPayload, oldPayload, 18u));
            /* 始终回复车机：State2 回显 + 6参数 fanout + CHAR1。
             * 冷却机制（State2 1000ms / Echo 1000ms / Save 1000ms）已防止回环淹没。 */
            // 回复车机
            if(hadFrame)
            {
                notifyLen = build_state2_sync_response_frame(notifyBuf, syncSeq, appliedPayload);
                MODESTATE1_Char3Notify(notifyBuf, notifyLen);
            }
            else
            {
                MODESTATE1_Char3Notify(appliedPayload, 18);
            }


            notify_modegroup1_sync_params_all();
            /* CHAR1 (sleep_switch) GATT 属性更新 + notify，否则车机 UI 灯效开关不更新 */
            {
                uint8_t vb = frame.payload.sleep_switch & 0x01;
                MODESTATE1_SetParameter(MODESTATE1_CHAR1, 1, &vb);
                MODESTATE1_Char1Notify(&vb, 1);
            }
            /* CHAR5 (race_mode) + CHAR6 (flicker_freq) GATT 属性更新 + notify */
            {
                uint8_t rm = frame.payload.race_mode & 0x01;
                uint8_t ff = frame.payload.flicker_freq & 0x03;
                MODESTATE1_SetParameter(MODESTATE1_CHAR5, 1, &rm);
                MODESTATE1_SetParameter(MODESTATE1_CHAR6, 1, &ff);
                MODESTATE1_Char5Notify(&rm, 1);
                MODESTATE1_Char6Notify(&ff, 1);
            }

            /* 只在状态实际变化时才保存，避免每秒 State2 同步都触发 Flash 擦写 */
            if(memcmp(syncPayload, oldPayload, 18u) != 0)
            {
                schedule_deferred_save();
            }
            break;
        }

        case MODESTATE1_CHAR5: // Race Mode (0x0019) - 竞速开关
        {
            uint8_t newValue = pValue[0] & 0x01;
            BYD_TLOG_GATT("MODESTATE1 ChangeCB CHAR5 (竞速开关): %u\n", (unsigned)newValue);
            frame.payload.race_mode = newValue;
            MODESTATE1_SetParameter(MODESTATE1_CHAR5, 1, &newValue);
            MODESTATE1_Char5Notify(pValue, 1);
            //schedule_char_echo(MODESTATE1_CHAR5 | ECHO_MODESTATE1_FLAG, pValue, 1);
            schedule_deferred_save();
            g_state2DeferredPending = 1u;
            tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);
            /* 协议要求：竞速模式切换时 notify Mode Select 特性 */
            if(newValue == RACE_MODE_OFF)
            {
                MODEGROUP1Char5[0] = (uint8_t)frame.payload.run_mode;
                MODEGROUP1_Char5Notify(MODEGROUP1Char5, 1);
            }
            else
            {
                MODEGROUP1Char5[0] = 0x03;
                MODEGROUP1_Char5Notify(MODEGROUP1Char5, 1);
            }
            break;
        }

        case MODESTATE1_CHAR6: // Flicker Frequency (0x001A) - 闪烁频率
        {
            uint8_t newValue = pValue[0] & 0x03;
            BYD_TLOG_GATT("MODESTATE1 ChangeCB CHAR6 (闪烁频率): %u\n", (unsigned)newValue);
            frame.payload.flicker_freq = newValue;
            MODESTATE1_SetParameter(MODESTATE1_CHAR6, 1, &newValue);
            MODESTATE1_Char6Notify(pValue, 1);
           // schedule_char_echo(MODESTATE1_CHAR6 | ECHO_MODESTATE1_FLAG, pValue, 1);
            schedule_deferred_save();
            g_state2DeferredPending = 1u;
            tmos_start_task(Peripheral_TaskID, STATE2_DEFERRED_SYNC_EVT, STATE2_DEFERRED_SYNC_DELAY_MS);
            break;
        }

        default:
            // should not reach here!
            break;
    }
}

/*********************************************************************
*********************************************************************/
