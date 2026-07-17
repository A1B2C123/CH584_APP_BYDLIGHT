/*
 * BYD BLE OTA (BYD OTA)
 *
 * Frame format: 0xFE 0xFE + version + command + CRC16(BE) + length(BE) + payload.
 * During CRC calculation, CRC bytes [4],[5] are treated as zero.
 * On-wire header is 0xFE 0xFE (aligned with byd_ota_gen.ps1 and host tools).
 * Whole-package CRC is chained over DATA payload bytes from init value 0x0000.
 *
 * Task model: CHAR1 write only appends data and posts parse events.
 * Erase/frame-parse/flash-write/notify run in Peripheral task context to keep
 * GATT callbacks short. Dual-bank policy always writes the opposite bank.
 */
#include "CONFIG.h"
#include "CH58x_common.h"
#include "CH585SFR.h"
#include "core_riscv.h"
#include "OTA.h"
#include "byd_ota.h"
#include "devinfo_service.h"
#include "ota_service.h"
#include "peripheral.h"
#include "ota_crc.h"
#include <string.h>

extern void SwitchImageFlag(uint8_t new_flag);
extern void DisableAllIRQ(void);
extern void Peripheral_SetOTAStatus(uint8_t status);
extern uint16_t crc16_calc(const uint8_t *data, uint16_t len);

#ifndef SUCCESS
#define SUCCESS 0
#endif

#define BYD_ASM_SIZE                  768u   /* CHAR1 assembly buffer for fragmented writes */
#define BYD_TX_BUF_SIZE               256u   /* Response frame build buffer */
#define BYD_PROTO_VER                 0x01u  /* Protocol version in frame header */
#define BYD_HDR_HI                    0xFEu  /* Header byte 0 */
#define BYD_HDR_LO                    0xFEu  /* Header byte 1 */
#define BYD_FRAME_OVERHEAD            8u     /* hdr2 + ver1 + cmd1 + crc2 + len2 */
#define BYD_DATA_META_LEN             6u     /* DATA payload meta: frame_no[2] + frame_addr[4] */
#define BYD_MAX_DATA_CHUNK            (OTA_CHAR1_LEN - BYD_FRAME_OVERHEAD - BYD_DATA_META_LEN)
#define BYD_START_PAYLOAD_LEN         22u    /* ver16 + chunk2 + total_frames2 + pkg_crc2 */
#define BYD_START_TARGET_VER_LEN      16u    /* Target version bytes in START payload */
#define BYD_RESULT_PAYLOAD_LEN        1u     /* Generic result-only response payload */
#define BYD_DATA_REPLY_PAYLOAD_LEN    3u     /* DATA response: result + frame_no */
#define BYD_REPORT_REPLY_PAYLOAD_LEN  17u    /* REPORT response: result + local_ver[16] */
#define BYD_OTA_STREAM_SKIP_BYTES     0x4000u/* Ignore leading hole bytes in host bin stream */
/* Version: use devInfoFirmwareRev[] from Profile/devinfo_service.c (single source of truth) */

typedef enum {
    BYD_ST_IDLE = 0,           /* Idle, accepts START */
    BYD_ST_ERASE_PENDING,      /* START accepted, erasing target bank */
    BYD_ST_SESSION,            /* Erase done, accepts DATA frames */
} byd_session_t;

static byd_ota_notify_fn s_notify; /* Notify callback for response frames */
static uint8_t s_asm[BYD_ASM_SIZE];
static uint16_t s_asm_len;         /* Current valid bytes in assembly buffer */

/* OTA session state mapped from START/DATA fields */
static byd_session_t s_sess;
static uint16_t s_total_frames;    /* Total frame count from START */
static uint16_t s_next_frame;      /* Expected next frame index */
static uint16_t s_chunk_limit;     /* Max payload per DATA frame */
static uint16_t s_pkg_crc_expect;  /* Expected package CRC from START */
static uint16_t s_pkg_crc_run;     /* Running package CRC over written payload */
static uint32_t s_write_addr;      /* Next flash write address in target bank */
static uint32_t s_target_start;    /* Target bank start address (A or B) */
static uint32_t s_target_end;      /* Target bank end address (don't write beyond) */
static uint32_t s_recv_bytes;      /* Total payload bytes received */
static uint8_t s_target_ver[BYD_START_TARGET_VER_LEN]; /* Target version from START */
static uint8_t s_last_result;      /* Last OTA result for REPORT */
static uint8_t s_boot_ready;       /* Ready to switch image and reboot */
static uint8_t s_target_image_flag;/* Target image flag (A=1, B=2) */
static uint8_t s_app_task_id = 0xff; /* Peripheral task ID, 0xFF=not set */
static uint32_t s_erase_blk_idx;   /* Current erase block index */
static uint32_t s_erase_blk_total; /* Total erase blocks in target bank */
static uint32_t s_last_activity_clk; /* Last OTA traffic timestamp (TMOS clock, 0.625ms per tick) */
static uint32_t s_flash_write_cnt;  /* Flash write operation counter for debug */
static uint16_t s_frames_done;     /* Count of unique DATA frames successfully processed */

#define BYD_OTA_FRAME_BITMAP_SIZE   64u  /* 64 bytes = 512 bits, supports up to 512 frames */
static uint8_t s_frame_bitmap[BYD_OTA_FRAME_BITMAP_SIZE]; /* Bitmap: bit=1 means frame done */

/* FLASH_ROM_WRITE needs stable RAM source; do not pass s_asm payload directly. */
static uint8_t s_fw_write_buf[OTA_CHAR1_LEN] __attribute__((aligned(4)));
static void session_clear(void); /* Clear session fields to idle defaults */
static void full_reset(void);    /* Reset OTA state and restore watchdog control */

#if (BYD_OTA_STALE_TIMEOUT_MS > 0u)
#define BYD_OTA_STALE_TIMEOUT_CLK ((((uint32_t)BYD_OTA_STALE_TIMEOUT_MS) * 8u + 4u) / 5u)
#endif
#if (BYD_OTA_REPLY_IDLE_DATA_AFTER_BOOT && (BYD_OTA_IDLE_DATA_BOOT_WINDOW_MS > 0u))
#define BYD_OTA_IDLE_DATA_BOOT_WINDOW_CLK ((((uint32_t)BYD_OTA_IDLE_DATA_BOOT_WINDOW_MS) * 8u + 4u) / 5u)
static uint32_t s_idle_data_boot_deadline_clk;
static uint8_t s_idle_data_boot_used;
#endif

/* Refresh CurrImageFlag from DataFlash to avoid stale runtime state. */
static void byd_sync_curr_from_eeprom(void)
{
    OTADataFlashInfo_t info;

    EEPROM_READ(OTA_DATAFLASH_ADD, &info, sizeof(OTADataFlashInfo_t));
    CurrImageFlag = info.ActiveFlag;
    if((CurrImageFlag != PART_FLAG_A) && (CurrImageFlag != PART_FLAG_B))
        CurrImageFlag = PART_FLAG_A;
}

/* If only APP is reflashed, EEPROM flag may stay stale.
 * Use first word validity in A/B banks to reconcile CurrImageFlag. */
static void byd_reconcile_curr_with_flash(void)
{
    uint32_t va = *(volatile uint32_t *)(unsigned long)IMAGE_A_START_ADD;
    uint32_t vb = *(volatile uint32_t *)(unsigned long)IMAGE_B_START_ADD;
    int      a_ok = (va != 0xFFFFFFFFu) && (va != 0u);
    int      b_ok = (vb != 0xFFFFFFFFu) && (vb != 0u);

    if((CurrImageFlag == PART_FLAG_B) && !b_ok && a_ok)
    {
        OTA_DBG_PRINT("BYD OTA: reconcile EEPROM=B but B empty, A valid -> curr=A\n");
        CurrImageFlag = PART_FLAG_A;
    }
    else if((CurrImageFlag == PART_FLAG_A) && !a_ok && b_ok)
    {
        OTA_DBG_PRINT("BYD OTA: reconcile EEPROM=A but A empty, B valid -> curr=B\n");
        CurrImageFlag = PART_FLAG_B;
    }
}

static uint8_t s_wdog_ctrl_saved; /* Saved watchdog control before suspend */
static uint8_t s_wdog_ctrl_valid; /* Guard flag for one-time suspend/resume */

/* Read big-endian uint16 */
static uint16_t get_be16(const uint8_t *p)
{
    return (uint16_t)(((uint16_t)p[0] << 8) | (uint16_t)p[1]);
}

static void frame_bitmap_clear(void)
{
    uint16_t i;
    for(i = 0; i < BYD_OTA_FRAME_BITMAP_SIZE; i++)
        s_frame_bitmap[i] = 0u;
}


/* Write big-endian uint16 */
static void put_be16(uint8_t *p, uint16_t v)
{
    p[0] = (uint8_t)(v >> 8);
    p[1] = (uint8_t)v;
}

/* CRC16 lookup table used by BYD OTA protocol */
static const uint16_t s_crc16_table[256] = {
    0x0000, 0x1021, 0x2042, 0x3063, 0x4084, 0x50A5, 0x60C6, 0x70E7,
    0x8108, 0x9129, 0xA14A, 0xB16B, 0xC18C, 0xD1AD, 0xE1CE, 0xF1EF,
    0x1231, 0x0210, 0x3273, 0x2252, 0x52B5, 0x4294, 0x72F7, 0x62D6,
    0x9339, 0x8318, 0xB37B, 0xA35A, 0xD3BD, 0xC39C, 0xF3FF, 0xE3DE,
    0x2462, 0x3443, 0x0420, 0x1401, 0x64E6, 0x74C7, 0x44A4, 0x5485,
    0xA56A, 0xB54B, 0x8528, 0x9509, 0xE5EE, 0xF5CF, 0xC5AC, 0xD58D,
    0x3653, 0x2672, 0x1611, 0x0630, 0x76D7, 0x66F6, 0x5695, 0x46B4,
    0xB75B, 0xA77A, 0x9719, 0x8738, 0xF7DF, 0xE7FE, 0xD79D, 0xC7BC,
    0x48C4, 0x58E5, 0x6886, 0x78A7, 0x0840, 0x1861, 0x2802, 0x3823,
    0xC9CC, 0xD9ED, 0xE98E, 0xF9AF, 0x8948, 0x9969, 0xA90A, 0xB92B,
    0x5AF5, 0x4AD4, 0x7AB7, 0x6A96, 0x1A71, 0x0A50, 0x3A33, 0x2A12,
    0xDBFD, 0xCBDC, 0xFBBF, 0xEB9E, 0x9B79, 0x8B58, 0xBB3B, 0xAB1A,
    0x6CA6, 0x7C87, 0x4CE4, 0x5CC5, 0x2C22, 0x3C03, 0x0C60, 0x1C41,
    0xEDAE, 0xFD8F, 0xCDEC, 0xDDCD, 0xAD2A, 0xBD0B, 0x8D68, 0x9D49,
    0x7E97, 0x6EB6, 0x5ED5, 0x4EF4, 0x3E13, 0x2E32, 0x1E51, 0x0E70,
    0xFF9F, 0xEFBE, 0xDFDD, 0xCFFC, 0xBF1B, 0xAF3A, 0x9F59, 0x8F78,
    0x9188, 0x81A9, 0xB1CA, 0xA1EB, 0xD10C, 0xC12D, 0xF14E, 0xE16F,
    0x1080, 0x00A1, 0x30C2, 0x20E3, 0x5004, 0x4025, 0x7046, 0x6067,
    0x83B9, 0x9398, 0xA3FB, 0xB3DA, 0xC33D, 0xD31C, 0xE37F, 0xF35E,
    0x02B1, 0x1290, 0x22F3, 0x32D2, 0x4235, 0x5214, 0x6277, 0x7256,
    0xB5EA, 0xA5CB, 0x95A8, 0x8589, 0xF56E, 0xE54F, 0xD52C, 0xC50D,
    0x34E2, 0x24C3, 0x14A0, 0x0481, 0x7466, 0x6447, 0x5424, 0x4405,
    0xA7DB, 0xB7FA, 0x8799, 0x97B8, 0xE75F, 0xF77E, 0xC71D, 0xD73C,
    0x26D3, 0x36F2, 0x0691, 0x16B0, 0x6657, 0x7676, 0x4615, 0x5634,
    0xD94C, 0xC96D, 0xF90E, 0xE92F, 0x99C8, 0x89E9, 0xB98A, 0xA9AB,
    0x5844, 0x4865, 0x7806, 0x6827, 0x18C0, 0x08E1, 0x3882, 0x28A3,
    0xCB7D, 0xDB5C, 0xEB3F, 0xFB1E, 0x8BF9, 0x9BD8, 0xABBB, 0xBB9A,
    0x4A75, 0x5A54, 0x6A37, 0x7A16, 0x0AF1, 0x1AD0, 0x2AB3, 0x3A92,
    0xFD2E, 0xED0F, 0xDD6C, 0xCD4D, 0xBDAA, 0xAD8B, 0x9DE8, 0x8DC9,
    0x7C26, 0x6C07, 0x5C64, 0x4C45, 0x3CA2, 0x2C83, 0x1CE0, 0x0CC1,
    0xEF1F, 0xFF3E, 0xCF5D, 0xDF7C, 0xAF9B, 0xBFBA, 0x8FD9, 0x9FF8,
    0x6E17, 0x7E36, 0x4E55, 0x5E74, 0x2E93, 0x3EB2, 0x0ED1, 0x1EF0
};

/* Byte-wise chained CRC16 for package payload accumulation */
static uint16_t crc16_manual(const uint8_t *data, uint16_t len, uint16_t init)
{
    uint16_t crc = init;
    uint16_t i;

    for(i = 0; i < len; i++)
        crc = (uint16_t)((crc >> 8) ^ s_crc16_table[(uint8_t)(crc ^ data[i])]);
    return crc;
}

/* Full-frame CRC with bytes [4],[5] (CRC field) virtually set to zero */
static uint16_t frame_crc16(const uint8_t *frm, uint16_t total_len)
{
    uint16_t crc = 0x0000u;
    uint16_t i;
    uint8_t b;


    /* Calculate directly on source buffer and virtually zero CRC bytes [4],[5].
     * This avoids fixed temp-buffer limits when incoming data frame is large.
     */
    for(i = 0; i < total_len; i++)
    {
        if(i == 4u || i == 5u)
            b = 0u;
        else
            b = frm[i];
        crc = (uint16_t)((crc >> 8) ^ s_crc16_table[(uint8_t)(crc ^ b)]);
    }
    return crc;
}

/* Send one raw response frame through registered notify callback */
static void notify_raw(const uint8_t *buf, uint16_t len)
{
    if (s_notify && len > 0u)
        s_notify((uint8_t *)buf, len);
}

/* Build and notify one FE FE response frame */
static void send_frame(uint8_t msg, const uint8_t *payload, uint16_t plen)
{
    uint8_t out[BYD_TX_BUF_SIZE];
    uint16_t total = (uint16_t)(BYD_FRAME_OVERHEAD + plen);
    uint16_t crc;

    if(total > sizeof(out))
    {
        OTA_DBG_PRINT("BYD OTA: send_frame too large total=%u max=%u msg=0x%02X\n",
              (unsigned)total, (unsigned)sizeof(out), msg);

        return;
    }

    out[0] = BYD_HDR_HI;
    out[1] = BYD_HDR_LO;
    out[2] = BYD_PROTO_VER;
    out[3] = msg;
    out[4] = 0;
    out[5] = 0;
    put_be16(&out[6], plen);
    if(plen > 0u && payload)
        tmos_memcpy(&out[8], payload, plen);

    crc = frame_crc16(out, total);
    put_be16(&out[4], crc);
    notify_raw(out, total);
}

/* Send result-only response (1-byte payload) */
static void send_result_only(uint8_t msg, uint8_t result)
{
    uint8_t p[1];
    p[0] = result;
    send_frame(msg, p, 1u);
}

/* Print one flash write operation with full payload bytes. */
static void byd_log_flash_write(uint32_t addr, const uint8_t *buf, uint16_t len)
{
    uint16_t i;
    OTA_DBG_PRINT("BYD OTA: FLASH_WRITE#%lu addr=0x%08lX len=%u\n",
          (unsigned long)s_flash_write_cnt,
          (unsigned long)addr,
          (unsigned)len);
#if 0  /* 数据 dump 日志，调试时打开 */
    for(i = 0; i < len; i++)
    {
        if((i % 16u) == 0u)
            PRINT("\n  +%04X:", (unsigned)i);
        PRINT(" %02X", (unsigned)buf[i]);
    }
    PRINT("\n");
#endif
}


/* DATA response: result code + current frame number (big-endian) */
static void send_data_reply(uint8_t result, uint16_t frame_no)
{
    uint8_t p[BYD_DATA_REPLY_PAYLOAD_LEN];

    p[0] = result;
    put_be16(&p[1], frame_no);
    send_frame(BYD_OTA_MSG_DATA, p, sizeof(p));
}

/* REPORT response: last result + devInfoFirmwareRev (zero-padded to 16 bytes) */
static void send_report_reply(void)
{
    uint8_t p[BYD_REPORT_REPLY_PAYLOAD_LEN];
    uint8_t i;
    const char *v = (const char *)devInfoFirmwareRev;
    uint8_t vlen = (uint8_t)strlen(v);

    p[0] = s_last_result;
    for(i = 0; i < BYD_START_TARGET_VER_LEN; i++)
    {
        if(i < vlen)
            p[1u + i] = (uint8_t)v[i];
        else
            p[1u + i] = 0;
    }
    send_frame(BYD_OTA_MSG_REPORT, p, sizeof(p));
}

/* Restore session fields to defaults (watchdog is handled by full_reset) */
static void session_clear(void)
{
    s_sess = BYD_ST_IDLE;
    s_total_frames = 0;
    s_next_frame = 0;
    s_chunk_limit = 0;
    s_pkg_crc_expect = 0;
    s_pkg_crc_run = 0x0000u;
    s_target_start = IMAGE_B_START_ADD;
    s_target_end = s_target_start + (uint32_t)IMAGE_SIZE;
    s_write_addr = s_target_start;
    s_recv_bytes = 0;
    s_frames_done = 0;
    s_target_image_flag = PART_FLAG_B;
    s_flash_write_cnt = 0;
    tmos_memset(s_target_ver, 0, sizeof(s_target_ver));
    frame_bitmap_clear();
    s_last_activity_clk = TMOS_GetSystemClock();
}

/* Safe-access signature sequence for protected register writes */
static void safe_access_enable_local(void)
{
    R8_SAFE_ACCESS_SIG = SAFE_ACCESS_SIG1;
    R8_SAFE_ACCESS_SIG = SAFE_ACCESS_SIG2;
}

static void safe_access_disable_local(void)
{
    R8_SAFE_ACCESS_SIG = SAFE_ACCESS_SIG0;
}

/* Suspend watchdog reset during long erase operations */
static void wdog_suspend_reset_local(void)
{
    if(s_wdog_ctrl_valid)
        return;

    s_wdog_ctrl_saved = R8_RST_WDOG_CTRL;
    s_wdog_ctrl_valid = 1u;

    if((s_wdog_ctrl_saved & RB_WDOG_RST_EN) != 0u)
    {
        safe_access_enable_local();
        R8_RST_WDOG_CTRL = (uint8_t)(s_wdog_ctrl_saved & (uint8_t)(~RB_WDOG_RST_EN));
        safe_access_disable_local();
    }
}

/* Restore watchdog control register saved before OTA */
static void wdog_resume_reset_local(void)
{
    if(!s_wdog_ctrl_valid)
        return;

    safe_access_enable_local();
    R8_RST_WDOG_CTRL = s_wdog_ctrl_saved;
    safe_access_disable_local();

    s_wdog_ctrl_valid = 0u;
}

/* Abort OTA: clear session state and restore watchdog behavior */
static void full_reset(void)
{
    session_clear();
    s_boot_ready = 0;
    s_last_result = BYD_OTA_RES_OK;
    wdog_resume_reset_local();
}


static uint8_t frame_bitmap_test(uint16_t frame_no)
{
    uint16_t byte_idx = (uint16_t)(frame_no >> 3u);
    uint16_t bit_idx  = (uint16_t)frame_no & 0x07u;
    if(byte_idx >= BYD_OTA_FRAME_BITMAP_SIZE)
        return 0u;
    return (uint8_t)((s_frame_bitmap[byte_idx] >> bit_idx) & 1u);
}

static void frame_bitmap_set(uint16_t frame_no)
{
    uint16_t byte_idx = (uint16_t)(frame_no >> 3u);
    uint16_t bit_idx  = (uint16_t)frame_no & 0x07u;
    if(byte_idx < BYD_OTA_FRAME_BITMAP_SIZE)
        s_frame_bitmap[byte_idx] |= (1u << bit_idx);
}

/* Validate erase range covers exactly one A/B image bank and stays below IAP */
static uint8_t byd_erase_range_ok(uint32_t start, uint32_t blk_total)
{
    uint32_t end_excl;

    if(start != IMAGE_A_START_ADD && start != IMAGE_B_START_ADD)
        return 0u;
    if((IMAGE_SIZE % FLASH_BLOCK_SIZE) != 0u)
        return 0u;
    if(blk_total != (IMAGE_SIZE / FLASH_BLOCK_SIZE))
        return 0u;

    end_excl = start + blk_total * FLASH_BLOCK_SIZE;
    if(end_excl < start)
        return 0u;
    if(end_excl != (start + IMAGE_SIZE))
        return 0u;
    if(end_excl > IMAGE_ROM_START_ADD)
        return 0u;
    return 1u;
}

/* Ensure target bank is the opposite of the current running bank */
static uint8_t byd_target_matches_curr(uint32_t start, uint8_t target_flag)
{
    if(CurrImageFlag == PART_FLAG_B)
    {
        if(start != IMAGE_A_START_ADD || target_flag != PART_FLAG_A)
            return 0u;
        return 1u;
    }
    if(CurrImageFlag == PART_FLAG_A)
    {
        if(start != IMAGE_B_START_ADD || target_flag != PART_FLAG_B)
            return 0u;
        return 1u;
    }
    return 0u;
}

/* Safety guard: never erase the bank that currently executes this APP code.
 * If CurrImageFlag is stale, this runtime-address check still prevents self-erase reset loops. */
static uint8_t byd_target_hits_running_code(uint32_t target_start)
{
    uint32_t running_addr = (uint32_t)(unsigned long)&BYD_OTA_OnChar1Write;
    uint32_t running_bank_start;
    uint32_t running_bank_end;
    uint32_t target_end = target_start + IMAGE_SIZE;

    if(running_addr >= IMAGE_B_START_ADD)
    {
        running_bank_start = IMAGE_B_START_ADD;
        running_bank_end = IMAGE_B_START_ADD + IMAGE_SIZE;
    }
    else
    {
        running_bank_start = IMAGE_A_START_ADD;
        running_bank_end = IMAGE_A_START_ADD + IMAGE_SIZE;
    }

    OTA_DBG_PRINT("BYD OTA: runtime addr=0x%08lX bank=[0x%08lX,0x%08lX) target=[0x%08lX,0x%08lX)\n",
          (unsigned long)running_addr,
          (unsigned long)running_bank_start, (unsigned long)running_bank_end,
          (unsigned long)target_start, (unsigned long)target_end);

    if(target_start >= running_bank_start && target_start < running_bank_end)
        return 1u;
    return 0u;
}

/* Post BYD_OTA_ERASE_EVT to Peripheral task */
void BYD_OTA_ArmEraseEvent(void)
{
    bStatus_t rs;

    if(s_app_task_id == 0xff)
    {
        OTA_DBG_PRINT("BYD OTA: erase evt post failed (task_id=0xFF)\n");
        return;
    }

    rs = tmos_set_event(s_app_task_id, BYD_OTA_ERASE_EVT);
    if(rs != SUCCESS)
    {
        OTA_DBG_PRINT("BYD OTA: tmos_set_event erase failed rs=%u, fallback start_task\n", (unsigned)rs);
        (void)tmos_start_task(s_app_task_id, BYD_OTA_ERASE_EVT, 1);
    }
}

/* Post BYD_OTA_PARSE_EVT to Peripheral task for parse/write flow */
void BYD_OTA_ArmParseEvent(void)
{
    bStatus_t rs;

    if(s_app_task_id == 0xff)
    {
        OTA_DBG_PRINT("BYD OTA: parse evt post failed (task_id=0xFF)\n");
        return;
    }

    rs = tmos_set_event(s_app_task_id, BYD_OTA_PARSE_EVT);
    if(rs != SUCCESS)
    {
        OTA_DBG_PRINT("BYD OTA: tmos_set_event parse failed rs=%u, fallback start_task\n", (unsigned)rs);
        (void)tmos_start_task(s_app_task_id, BYD_OTA_PARSE_EVT, 1);
    }
}

void BYD_OTA_SetTaskId(uint8_t task_id)
{
    s_app_task_id = task_id; /* Used by tmos_set_event for erase/parse events */
}

/* Erase one flash block per invocation; return 1 if more blocks remain */
uint8_t BYD_OTA_ProcessEraseEvent(void)
{
    uint8_t st;
    uint32_t addr;

    if(s_sess != BYD_ST_ERASE_PENDING)
        return 0u;
    if(s_erase_blk_idx >= s_erase_blk_total)
        return 0u;

    addr = s_target_start + s_erase_blk_idx * FLASH_BLOCK_SIZE;
    if(s_erase_blk_idx == 0u)
    {
        OTA_DBG_PRINT("BYD OTA: erase enter total=%lu start=0x%08lX reset_flag=%u wdog_ctrl=0x%02X\n",
              (unsigned long)s_erase_blk_total,
              (unsigned long)s_target_start,
              (unsigned)(R8_RESET_STATUS & RB_RESET_FLAG),
              (unsigned)R8_RST_WDOG_CTRL);
    }

    /* Debug option: disable global IRQ only around erase call */
#if (BYD_OTA_ERASE_DISABLE_IRQ)
    PFIC_DisableAllIRQ();
#endif
    st = FLASH_ROM_ERASE(addr, FLASH_BLOCK_SIZE);
#if (BYD_OTA_ERASE_DISABLE_IRQ)
    PFIC_EnableAllIRQ();
#endif
    OTA_DBG_PRINT("BYD OTA: erase blk=%lu addr=0x%08lX st=%u\n",
          (unsigned long)(s_erase_blk_idx + 1u),
          (unsigned long)addr,
          (unsigned)st);
    if(st != SUCCESS)
    {
        s_last_result = BYD_OTA_RES_INTERNAL;
        send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_INTERNAL);
        full_reset();
        return 0u;
    }

    s_erase_blk_idx++;
    if((s_erase_blk_idx & 0x0Fu) == 0u || s_erase_blk_idx == 1u)
        OTA_DBG_PRINT("BYD OTA: erase %lu/%lu\n", (unsigned long)s_erase_blk_idx, (unsigned long)s_erase_blk_total);

    if(s_erase_blk_idx >= s_erase_blk_total)
    {
        s_pkg_crc_run = 0x0000u;
        s_next_frame = 0;
        s_write_addr = s_target_start;
        s_recv_bytes = 0;
        s_boot_ready = 0;
        s_sess = BYD_ST_SESSION;
        s_last_result = BYD_OTA_RES_OK;
        Peripheral_SetOTAStatus(1);
        send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_OK);
        OTA_DBG_PRINT("BYD OTA: erase done, session ready\n");
        return 0u;
    }

    /* More blocks remain; caller should re-arm BYD_OTA_ERASE_EVT */
    return 1u;
}

/* Module init: clear state and publish OTA capability/status/partition */
void BYD_OTA_Init(void)
{
    uint8_t capability = 1;
    uint8_t status = 0;
    uint8_t partition = 0;
    /* Expose current running partition to OTA CHAR5: 0=A, 1=B */
    if(CurrImageFlag == PART_FLAG_B)
        partition = 1;
    else
        partition = 0;


    s_notify = NULL;
    s_asm_len = 0;
    full_reset();
#if (BYD_OTA_REPLY_IDLE_DATA_AFTER_BOOT && (BYD_OTA_IDLE_DATA_BOOT_WINDOW_MS > 0u))
    s_idle_data_boot_deadline_clk = TMOS_GetSystemClock() + BYD_OTA_IDLE_DATA_BOOT_WINDOW_CLK;
    s_idle_data_boot_used = 0u;
    OTA_DBG_PRINT("BYD OTA: idle DATA boot-compat enabled window=%u ms\n",
          (unsigned)BYD_OTA_IDLE_DATA_BOOT_WINDOW_MS);
#endif
    OTA_SetParameter(OTA_CHAR3, 1, &capability);
    OTA_SetParameter(OTA_CHAR4, 1, &status);
    OTA_SetParameter(OTA_CHAR5, 1, &partition);
    OTA_DBG_PRINT("BYD OTA: protocol FEFE init OK\n");
}

/* Register response output callback (typically forwarded by CHAR2 Notify) */
void BYD_OTA_RegisterNotify(byd_ota_notify_fn fn)
{
    s_notify = fn;
}

/* Append one GATT write fragment into assembly buffer */
static void asm_append(const uint8_t *d, uint16_t len)
{
    if (len == 0u)
        return;
    if ((uint32_t)s_asm_len + len > BYD_ASM_SIZE)
    {
        s_asm_len = 0;
        OTA_DBG_PRINT("BYD OTA: asm overflow, reset\n");
    }
    tmos_memcpy(&s_asm[s_asm_len], d, len);
    s_asm_len = (uint16_t)(s_asm_len + len);
}

/* Consume n bytes from assembly buffer head */
static void asm_consume(uint16_t n)
{
    if (n >= s_asm_len)
    {
        s_asm_len = 0;
        return;
    }
    memmove(s_asm, &s_asm[n], (size_t)(s_asm_len - n));
    s_asm_len = (uint16_t)(s_asm_len - n);
}

/* Handle one validated command frame (START / DATA / REPORT) */
static void handle_cmd(uint8_t cmd, const uint8_t *data, uint16_t dlen)
{
    uint8_t st;
    uint16_t frame_no;
    uint16_t payload_len;
    const uint8_t *payload;

    switch (cmd)
    {
    case BYD_OTA_MSG_START:
        /* Start frame payload:
         * ver[16] + chunk_limit[2] + total_frames[2] + package_crc16[2]
         */
        if(s_sess == BYD_ST_SESSION || s_sess == BYD_ST_ERASE_PENDING)
        {
#if (BYD_OTA_STALE_TIMEOUT_MS > 0u)
            uint32_t now = TMOS_GetSystemClock();
            uint32_t idle_clk = now - s_last_activity_clk;
            if(idle_clk >= BYD_OTA_STALE_TIMEOUT_CLK)
            {
                OTA_DBG_PRINT("BYD OTA: stale session auto-reset before START (sess=%u idle_clk=%lu timeout_clk=%lu)\n",
                      (unsigned)s_sess, (unsigned long)idle_clk, (unsigned long)BYD_OTA_STALE_TIMEOUT_CLK);
                full_reset();
            }
            else
            {
                send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_IN_OTA);
                return;
            }
#else
            send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_IN_OTA);
            return;
#endif
        }
        if(dlen != BYD_START_PAYLOAD_LEN)
        {
            send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_DATA_ERR);
            return;
        }

        byd_sync_curr_from_eeprom();
        byd_reconcile_curr_with_flash();

        tmos_memcpy(s_target_ver, data, BYD_START_TARGET_VER_LEN);
        s_chunk_limit = get_be16(&data[16]);
        s_total_frames = get_be16(&data[18]);
        s_pkg_crc_expect = get_be16(&data[20]);

        if((s_chunk_limit == 0u) || (s_chunk_limit > BYD_MAX_DATA_CHUNK))
        {
            OTA_DBG_PRINT("BYD OTA: chunk_limit=%u exceeds max=%u (char1=%u, frame_ovh=%u, data_meta=%u)\n",
                  (unsigned)s_chunk_limit, (unsigned)BYD_MAX_DATA_CHUNK,
                  (unsigned)OTA_CHAR1_LEN, (unsigned)BYD_FRAME_OVERHEAD, (unsigned)BYD_DATA_META_LEN);
            send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_FRAME_TOO_BIG);
            return;
        }
        {
            uint32_t total_bytes;

            if(s_total_frames == 0u)
            {
                send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_DATA_ERR);
                return;
            }
            /* 帧去重位图只支持 512 帧，超过则拒绝 */
            if(s_total_frames > (BYD_OTA_FRAME_BITMAP_SIZE * 8u))
            {
                OTA_DBG_PRINT("BYD OTA: total_frames=%u exceeds bitmap capacity=%u\n",
                              (unsigned)s_total_frames, (unsigned)(BYD_OTA_FRAME_BITMAP_SIZE * 8u));
                send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_DATA_ERR);
                return;
            }
            total_bytes = (uint32_t)s_total_frames * (uint32_t)s_chunk_limit;
            /* Ignore leading hole bytes in stream; remaining payload must fit one image slot.
             * Keep one-chunk slack since last frame may be shorter than chunk_limit.
             */
            if(total_bytes > (uint32_t)IMAGE_SIZE + BYD_OTA_STREAM_SKIP_BYTES + (uint32_t)s_chunk_limit - 1u)
            {
                send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_INSTALL_FAIL);
                return;
            }
        }

        /* 版本防回滚：数字段比较（X.Y.Z.BUILD 格式）
         * 示例：1.7.9.20260713 → [1, 7, 9, 20260713]
         * strcmp 会误判 1.10.0 < 1.9.9，所以必须解析为数字段 */
        {
            const char *curr_ver = (const char *)devInfoFirmwareRev;
            char target_ver_str[BYD_START_TARGET_VER_LEN + 1];
            uint32_t t_fields[4] = {0, 0, 0, 0};
            uint32_t c_fields[4] = {0, 0, 0, 0};
            uint8_t i;
            int cmp = 0;

            tmos_memcpy(target_ver_str, s_target_ver, BYD_START_TARGET_VER_LEN);
            target_ver_str[BYD_START_TARGET_VER_LEN] = '\0';

            /* 解析目标版本 "X.Y.Z.BUILD" */
            {
                const char *p = target_ver_str;
                for(i = 0; i < 4 && *p; i++)
                {
                    t_fields[i] = 0;
                    while(*p >= '0' && *p <= '9')
                        t_fields[i] = t_fields[i] * 10 + (*p++ - '0');
                    if(*p == '.') p++;
                }
            }

            /* 解析当前版本 */
            {
                const char *p = curr_ver;
                for(i = 0; i < 4 && *p; i++)
                {
                    c_fields[i] = 0;
                    while(*p >= '0' && *p <= '9')
                        c_fields[i] = c_fields[i] * 10 + (*p++ - '0');
                    if(*p == '.') p++;
                }
            }

            /* 逐字段比较 */
            for(i = 0; i < 4; i++)
            {
                if(t_fields[i] > c_fields[i]) { cmp = 1; break; }
                if(t_fields[i] < c_fields[i]) { cmp = -1; break; }
            }

            OTA_DBG_PRINT("BYD OTA: ver target=%u.%u.%u.%u curr=%u.%u.%u.%u cmp=%d\n",
                          (unsigned)t_fields[0], (unsigned)t_fields[1],
                          (unsigned)t_fields[2], (unsigned)t_fields[3],
                          (unsigned)c_fields[0], (unsigned)c_fields[1],
                          (unsigned)c_fields[2], (unsigned)c_fields[3], cmp);

            /* 目标版本低于当前版本，拒绝升级（同版本允许重刷） */
            if(cmp < 0)
            {
                OTA_DBG_PRINT("BYD OTA: REJECT downgrade\n");
                send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_INSTALL_FAIL);
                return;
            }
        }

        /* A/B safety: always write to the opposite partition. */
        if(CurrImageFlag == PART_FLAG_B)
        {
            s_target_image_flag = PART_FLAG_A;
            s_target_start = IMAGE_A_START_ADD;
        }
        else
        {
            s_target_image_flag = PART_FLAG_B;
            s_target_start = IMAGE_B_START_ADD;
        }
        s_target_end = s_target_start + (uint32_t)IMAGE_SIZE;

        if(!byd_target_matches_curr(s_target_start, s_target_image_flag))
        {
            OTA_DBG_PRINT("BYD OTA: target mismatch curr=%u start=0x%08lX flag=%u\n",
                  (unsigned)CurrImageFlag, (unsigned long)s_target_start, (unsigned)s_target_image_flag);
            send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_INTERNAL);
            return;
        }
        if(byd_target_hits_running_code(s_target_start))
        {
            OTA_DBG_PRINT("BYD OTA: reject START, target overlaps running bank (prevent self-erase reset loop)\n");
            send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_INTERNAL);
            return;
        }

        OTA_DBG_PRINT("BYD OTA: START ver=%.16s chunk=%u frames=%u pkg_crc=0x%04X\n",
              s_target_ver, s_chunk_limit, s_total_frames, s_pkg_crc_expect);
        OTA_DBG_PRINT("BYD OTA: curr=%u target=%u target_start=0x%08lX\n",
              (unsigned)CurrImageFlag, (unsigned)s_target_image_flag, (unsigned long)s_target_start);
        OTA_DBG_PRINT("BYD OTA: START nominal_bytes=%lu (=frames*chunk; last frame may be shorter)\n",
              (unsigned long)((uint32_t)s_total_frames * (uint32_t)s_chunk_limit));
        OTA_DBG_PRINT("BYD OTA: erasing target image (async)...\n");

        /* Flash erase can take long time; avoid watchdog reset during OTA. */
        wdog_suspend_reset_local();

        s_erase_blk_total = (IMAGE_SIZE + FLASH_BLOCK_SIZE - 1u) / FLASH_BLOCK_SIZE;
        s_erase_blk_idx = 0u;
        if(!byd_erase_range_ok(s_target_start, s_erase_blk_total))
        {
            OTA_DBG_PRINT("BYD OTA: erase layout invalid start=0x%08lX blks=%lu\n",
                  (unsigned long)s_target_start, (unsigned long)s_erase_blk_total);
            send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_INTERNAL);
            full_reset();
            return;
        }
        s_sess = BYD_ST_ERASE_PENDING;

        if(s_app_task_id == 0xff)
        {
            send_result_only(BYD_OTA_MSG_START, BYD_OTA_RES_INTERNAL);
            full_reset();
            return;
        }
        BYD_OTA_ArmEraseEvent();
        break;

    case BYD_OTA_MSG_DATA:
        {
            uint32_t frame_stream_start;

            if (s_sess != BYD_ST_SESSION)
            {
#if (BYD_OTA_REPLY_IDLE_DATA_AFTER_BOOT && (BYD_OTA_IDLE_DATA_BOOT_WINDOW_MS > 0u))
                uint32_t now = TMOS_GetSystemClock();
                if(!s_idle_data_boot_used && dlen >= 6u &&
                   ((int32_t)(s_idle_data_boot_deadline_clk - now) >= 0))
                {
                    frame_no = get_be16(&data[0]);
                    OTA_DBG_PRINT("BYD OTA: idle DATA retry in boot window, ack frame=%u then close session\n",
                          (unsigned)frame_no);
                    send_data_reply(BYD_OTA_RES_OK, frame_no);
                    s_idle_data_boot_used = 1u;
                    full_reset();
                    return;
                }
#endif
                send_data_reply(BYD_OTA_RES_TASK_NOT_EXIST, 0u);
                return;
            }
            if(dlen < 6u)
            {
                send_data_reply(BYD_OTA_RES_DATA_ERR, 0u);
                return;
            }

            frame_no = get_be16(&data[0]);
            payload = &data[6];
            payload_len = (uint16_t)(dlen - 6u);
            if(payload_len > s_chunk_limit)
            {
                send_data_reply(BYD_OTA_RES_FRAME_TOO_BIG, frame_no);
                return;
            }
            if(frame_no >= s_total_frames)
            {
                send_data_reply(BYD_OTA_RES_DATA_ERR, frame_no);
                return;
            }

            if(frame_bitmap_test(frame_no))
            {
                OTA_DBG_PRINT("BYD OTA: DUP frame=%u already done, ack skip\n", (unsigned)frame_no);
                send_data_reply(BYD_OTA_RES_OK, frame_no);
                return;
            }

            frame_stream_start = (uint32_t)frame_no * (uint32_t)s_chunk_limit;

            if(frame_no == 0u && payload_len > 0u)
            {
                uint16_t n = payload_len > 16u ? 16u : payload_len;
                uint16_t j;

                OTA_DBG_PRINT("BYD OTA: DATA#%u len=%u head:", (unsigned)frame_no, (unsigned)payload_len);
                for(j = 0; j < n; j++)
                    PRINT(" %02X", payload[j]);
                PRINT("\n");
            }
            if(payload_len > 0u)
            {
                uint32_t frame_stream_end = frame_stream_start + (uint32_t)payload_len;
                uint16_t skip_len = 0u;
                uint16_t write_len = 0u;
                const uint8_t *write_ptr = payload;
                uint32_t calc_write_addr;

                if(frame_stream_end <= (uint32_t)BYD_OTA_STREAM_SKIP_BYTES)
                {
                    skip_len = payload_len;
                    write_len = 0;
                    if((frame_no % 32u) == 0u)
                        OTA_DBG_PRINT("BYD OTA: stream-skip frame=%u (fully skipped)\n", (unsigned)frame_no);
                }
                else if(frame_stream_start >= (uint32_t)BYD_OTA_STREAM_SKIP_BYTES)
                {
                    skip_len = 0;
                    write_len = payload_len;
                    calc_write_addr = s_target_start + (frame_stream_start - (uint32_t)BYD_OTA_STREAM_SKIP_BYTES);
                }
                else
                {
                    skip_len = (uint16_t)((uint32_t)BYD_OTA_STREAM_SKIP_BYTES - frame_stream_start);
                    write_len = (uint16_t)(payload_len - skip_len);
                    calc_write_addr = s_target_start;
                    OTA_DBG_PRINT("BYD OTA: stream-skip boundary frame=%u skip=%u write=%u addr=0x%08lX\n",
                          (unsigned)frame_no,
                          (unsigned)skip_len,
                          (unsigned)write_len,
                          (unsigned long)calc_write_addr);
                    {
                        uint16_t dj;
                        OTA_DBG_PRINT("BYD OTA: DATA#%u raw_payload[%u]:", (unsigned)frame_no, (unsigned)payload_len);
                        for(dj = 0; dj < payload_len && dj < 64u; dj++)
                            PRINT(" %02X", payload[dj]);
                        if(payload_len > 64u)
                            PRINT(" ..(%u)", (unsigned)(payload_len - 64u));
                        PRINT("\n");
                    }
                }

                if(write_len > 0u)
                {
                    if(payload_len > (uint16_t)sizeof(s_fw_write_buf))
                    {
                        OTA_DBG_PRINT("BYD OTA: payload_len %u > buf\n", (unsigned)payload_len);
                        send_data_reply(BYD_OTA_RES_FRAME_TOO_BIG, frame_no);
                        return;
                    }
                    /* 截断：不写入超出 Image 分区的数据（OTA 工具可能多发垃圾字节） */
                    if(calc_write_addr >= s_target_end)
                    {
                        OTA_DBG_PRINT("BYD OTA: skip write beyond image end\n");
                        send_data_reply(BYD_OTA_RES_OK, frame_no);
                        return;
                    }
                    if((calc_write_addr + write_len) > s_target_end)
                    {
                        write_len = (uint16_t)(s_target_end - calc_write_addr);
                        OTA_DBG_PRINT("BYD OTA: write truncated to %u (near image end)\n", (unsigned)write_len);
                    }

                    write_ptr = &payload[skip_len];
                    tmos_memcpy(s_fw_write_buf, write_ptr, write_len);
                    s_flash_write_cnt++;
                    byd_log_flash_write(calc_write_addr, s_fw_write_buf, write_len);
                    st = FLASH_ROM_WRITE(calc_write_addr, s_fw_write_buf, write_len);
                    if (st != SUCCESS)
                    {
                        OTA_DBG_PRINT("BYD OTA: FLASH_ROM_WRITE err st=%u addr=0x%08lX len=%u\n",
                              (unsigned)st, (unsigned long)calc_write_addr, (unsigned)write_len);
                        send_data_reply(BYD_OTA_RES_INTERNAL, frame_no);
                        Peripheral_SetOTAStatus(0);
                        full_reset();
                        return;
                    }
                    /* 写入后硬件回读校验（参考 WCH BackupUpgrade_OTA Rec_OTA_IAP_DataDeal CMD_IAP_VERIFY） */
                    st = FLASH_ROM_VERIFY(calc_write_addr, s_fw_write_buf, write_len);
                    if (st != SUCCESS)
                    {
                        OTA_DBG_PRINT("BYD OTA: FLASH_ROM_VERIFY err st=%u addr=0x%08lX len=%u\n",
                              (unsigned)st, (unsigned long)calc_write_addr, (unsigned)write_len);
                        send_data_reply(BYD_OTA_RES_INTERNAL, frame_no);
                        Peripheral_SetOTAStatus(0);
                        full_reset();
                        return;
                    }
                }
                /* CRC16 accumulates over raw DATA payload (including stream-skip bytes),
                 * matching host-side whole-package CRC calculation. */
                s_pkg_crc_run = crc16_manual(payload, payload_len, s_pkg_crc_run);
                s_recv_bytes += payload_len;
            }

            if(payload_len > 0u)
            {
                frame_bitmap_set(frame_no);
                s_frames_done++;
            }
            /* Update expected next frame index (used for gap detection / progress logging). */
            s_next_frame = (uint16_t)(frame_no + 1u);

            if(s_frames_done >= s_total_frames)
            {
                if(s_pkg_crc_run != s_pkg_crc_expect)
                {
                    OTA_DBG_PRINT("BYD OTA: pkg crc mismatch got=0x%04X expect=0x%04X\n",
                          s_pkg_crc_run, s_pkg_crc_expect);
                    s_last_result = BYD_OTA_RES_PKG_CRC_FAIL;
                    send_data_reply(BYD_OTA_RES_PKG_CRC_FAIL, frame_no);
                    Peripheral_SetOTAStatus(0);
                    full_reset();
                    return;
                }

                s_last_result = BYD_OTA_RES_OK;
                send_data_reply(BYD_OTA_RES_OK, frame_no);
                Peripheral_SetOTAStatus(0);
                s_boot_ready = 1;
                {
                    uint8_t report_flag = s_target_image_flag;
                    uint8_t boot_flag = IMAGE_IAP_FLAG;

                    OTA_DBG_PRINT("BYD OTA: all frames done bytes=%lu/%u frames=%u report_target=%u reboot_flag=%u\n",
                          (unsigned long)s_recv_bytes, (unsigned)s_frames_done,
                          (unsigned)s_total_frames, (unsigned)report_flag, (unsigned)boot_flag);
                    if(OTA_VerifyCRC32(s_target_start))
                    {
                        OTA_DBG_PRINT("BYD OTA: CRC32 verify FAIL, abort reboot\n");
                        s_last_result = BYD_OTA_RES_INSTALL_FAIL;
                        send_report_reply();
                        full_reset();
                        return;
                    }
                    OTA_DBG_PRINT("BYD OTA: CRC32 OK\n");
                    /* 镜像分区绑定：校验 link_base 是否匹配目标分区 */
                    if(!verify_link_base(s_target_start))
                    {
                        OTA_DBG_PRINT("BYD OTA: link_base mismatch (target=0x%08lX), reject\n",
                              (unsigned long)s_target_start);
                        s_last_result = BYD_OTA_RES_INSTALL_FAIL;
                        send_report_reply();
                        full_reset();
                        return;
                    }
                    OTA_DBG_PRINT("BYD OTA: CRC32 + link_base OK\n");
                    s_last_result = BYD_OTA_RES_OK;
                    s_boot_ready = 1;
                    OTA_DBG_PRINT("BYD OTA: all done, wait for REPORT(0x13) to reboot\n");
                }
                return;
            }

            send_data_reply(BYD_OTA_RES_OK, frame_no);
        }
        break;

    case BYD_OTA_MSG_REPORT:
#if (BYD_OTA_REPORT_TRIGGER_REBOOT)
        if(s_boot_ready)
        {
            OTA_DBG_PRINT("BYD OTA: REPORT(0x13) received while boot_ready -> reboot now (no reply)\n");

            /* A/B 双分区回滚：设置验证状态，让 IAP 跳新分区验证
             * 注意：DataFlash 擦写约 280ms，必须在看门狗恢复前完成
             * 使用 s_target_image_flag（START 阶段已计算），不依赖 EEPROM 翻转
             * 新状态模型：bootable=1, successful=0, BootCount=0 */
            {
                OTADataFlashInfo_t info;
                uint8_t target_flag = s_target_image_flag;

                EEPROM_READ(OTA_DATAFLASH_ADD, &info, sizeof(OTADataFlashInfo_t));

                /* 直接使用 START 阶段计算的目标分区 */
                info.ActiveFlag = target_flag;
                /* 标记目标分区可启动，但尚未验证通过 */
                info.Bootable |= target_flag;
                info.Successful &= ~target_flag;
                info.BootCount = 0;  /* 清零计数器 */

                /* 读-改-写 DataFlash（不破坏同页其他数据，含 CRC16） */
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

                OTA_DBG_PRINT("BYD OTA: set Active=0x%02X Boot=0x%02X OK=0x%02X (target=0x%02X), reboot\n",
                              info.ActiveFlag, info.Bootable, info.Successful, target_flag);
            }

            /* DataFlash 写入完成，现在可以清理状态并重启 */
            session_clear();
            s_boot_ready = 0;
            DisableAllIRQ();
            mDelaymS(10);
            SYS_ResetExecute();
            return;
        }
#endif
        send_report_reply();
        break;

    default:
        send_result_only(cmd, BYD_OTA_RES_INTERNAL);
        break;
    }
}

/* Scan FE FE sync in s_asm, validate length/CRC, then dispatch commands */
static void try_parse_frames(void)
{
    uint16_t i = 0;
    uint16_t need;
    uint16_t len;
    uint16_t got_crc;
    uint16_t calc_crc;
    uint8_t ver;
    uint8_t msg;

    while ((uint16_t)(s_asm_len - i) >= BYD_FRAME_OVERHEAD)
    {
        if (s_asm[i] != BYD_HDR_HI || s_asm[i + 1] != BYD_HDR_LO)
        {
            i++;
            continue;
        }

        ver = s_asm[i + 2];
        msg = s_asm[i + 3];
        got_crc = get_be16(&s_asm[i + 4]);
        len = get_be16(&s_asm[i + 6]);
        if(len > (uint16_t)(BYD_ASM_SIZE - BYD_FRAME_OVERHEAD))
        {
            /* Invalid length field: skip one byte to resync. */
            OTA_DBG_PRINT("BYD OTA: invalid len=%u, resync\n", (unsigned)len);
            i++;
            continue;
        }

        need = (uint16_t)(BYD_FRAME_OVERHEAD + len);

        if ((uint16_t)(s_asm_len - i) < need)
            break;

        if(ver != BYD_PROTO_VER)
        {
            OTA_DBG_PRINT("BYD OTA: ver mismatch 0x%02X\n", ver);
            i = (uint16_t)(i + need);
            continue;
        }

        /* Verify CRC for full frame (CRC field treated as 0 during calc) */
        calc_crc = frame_crc16(&s_asm[i], need);
        if (got_crc != calc_crc)
        {
            OTA_DBG_PRINT("BYD OTA: frame crc err msg=0x%02X got=0x%04X calc=0x%04X len=%u\n",
                  msg, got_crc, calc_crc, (unsigned)len);
            send_result_only(msg, BYD_OTA_RES_DATA_CRC_ERR);
            i = (uint16_t)(i + need);
            continue;
        }

        handle_cmd(msg, &s_asm[i + 8], len);
        i = (uint16_t)(i + need);
    }
    if (i > 0u)
        asm_consume(i);
}

/* Task entry: parse as many complete frames as possible from s_asm */
void BYD_OTA_ProcessParseEvent(void)
{
    try_parse_frames();
}

/* GATT CHAR1 callback: buffer data and post parse event only */
void BYD_OTA_OnChar1Write(const uint8_t *data, uint16_t len)
{
    uint16_t n;

    OTA_DBG_PRINT("BYD OTA: CHAR1 rx len=%u head:", (unsigned)len);
    for (n = 0; n < len && n < 16u; n++)
        PRINT(" %02X", data[n]);
    PRINT("\n");
    if(len <= 40u)
    {
        OTA_DBG_PRINT("BYD OTA: CHAR1 bytes:");
        for (n = 0; n < len; n++)
            PRINT(" %02X", data[n]);
        PRINT("\n");
    }
    asm_append(data, len);
    s_last_activity_clk = TMOS_GetSystemClock();
    /* Do not parse/FLASH/notify here — GATT write callback must stay short */
    BYD_OTA_ArmParseEvent();
}

void BYD_OTA_OnLinkDisconnected(void)
{
    if(s_sess == BYD_ST_SESSION || s_sess == BYD_ST_ERASE_PENDING)
    {
        OTA_DBG_PRINT("BYD OTA: link disconnected, abort session (sess=%u next=%u/%u recv_bytes=%lu)\n",
              (unsigned)s_sess, (unsigned)s_next_frame, (unsigned)s_total_frames, (unsigned long)s_recv_bytes);
        s_last_result = BYD_OTA_RES_REMOTE_LOST;
        full_reset();
    }
    s_asm_len = 0u;
}
