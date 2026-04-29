/********************************** (C) COPYRIGHT *******************************
 * BYD BLE OTA (FE FE frame format, aligned with host tools and field behavior)
 * Coexists with legacy WCH IAP OTA; see APP/byd_ota.c header for frame/CRC details.
 ********************************************************************************/
#ifndef BYD_OTA_H
#define BYD_OTA_H

#include <stdint.h>

/* Firmware version string (must stay in sync with devInfoFirmwareRev in Profile/devinfo_service.c) */
/* Firmware version: single source of truth is devInfoFirmwareRev[] in Profile/devinfo_service.c
 * Include "Profile/include/devinfo_service.h" to access it. */

/* -------------------------------------------------------------------------- */
/*  Debug print control                                                       */
/* -------------------------------------------------------------------------- */

#ifndef BYD_OTA_DEBUG_PRINT
#define BYD_OTA_DEBUG_PRINT  1   /* Set 0 to disable all OTA debug prints */
#endif

#if BYD_OTA_DEBUG_PRINT
#define OTA_DBG_PRINT(...)  PRINT(__VA_ARGS__)
#else
#define OTA_DBG_PRINT(...)  ((void)0)
#endif

/* -------------------------------------------------------------------------- */
/*  Build switches                                                            */
/* -------------------------------------------------------------------------- */

/* Set to 1 to disable/enable global IRQ around each flash erase block.
 * Default 0 to avoid BLE timing impact caused by long IRQ-off windows. */
#ifndef BYD_OTA_ERASE_DISABLE_IRQ
#define BYD_OTA_ERASE_DISABLE_IRQ  0
#endif

/* When START(0x11) arrives while session is active, auto-recover from stale OTA
 * if no OTA traffic for this timeout (ms). Set 0 to disable stale-timeout recovery. */
#ifndef BYD_OTA_STALE_TIMEOUT_MS
#define BYD_OTA_STALE_TIMEOUT_MS   40000u
#endif

/* Delay before reboot after replying final DATA(0x12) with success.
 * Ensure the last ACK notify has time to be transmitted over BLE. */
#ifndef BYD_OTA_FINAL_ACK_DELAY_MS
#define BYD_OTA_FINAL_ACK_DELAY_MS 50u
#endif

/* Compatibility: after reboot into new APP, some hosts may resend the final
 * DATA(0x12) frame because they missed the last ACK before link reset.
 * When enabled, device replies DATA success once in a short boot window,
 * then clears OTA state to close the session.
 * Set 0 to keep strict legacy behavior (reply 0x80 when session is idle). */
#ifndef BYD_OTA_REPLY_IDLE_DATA_AFTER_BOOT
#define BYD_OTA_REPLY_IDLE_DATA_AFTER_BOOT 1
#endif

/* Boot-time compatibility window (ms) for idle DATA(0x12) retry ACK. */
#ifndef BYD_OTA_IDLE_DATA_BOOT_WINDOW_MS
#define BYD_OTA_IDLE_DATA_BOOT_WINDOW_MS 50000u
#endif

/* -------------------------------------------------------------------------- */
/*  Message IDs (protocol-defined)                                            */
/* -------------------------------------------------------------------------- */

#define BYD_OTA_MSG_START          0x11u  /* Start OTA: target version + chunk/frames + package CRC */
#define BYD_OTA_MSG_DATA           0x12u  /* Data frame: frame index + reserved addr + payload */
#define BYD_OTA_MSG_REPORT         0x13u  /* Query/report: device version and last OTA result */

/* -------------------------------------------------------------------------- */
/*  Result codes (protocol section 5.3 and field mapping)                     */
/* -------------------------------------------------------------------------- */

#define BYD_OTA_RES_OK             0x00u  /* Success */
#define BYD_OTA_RES_BUSY           0x01u  /* Busy */
#define BYD_OTA_RES_SIGNAL_WEAK    0x02u  /* Weak signal */
#define BYD_OTA_RES_LATEST         0x03u  /* Already latest */
#define BYD_OTA_RES_POWER_LOW      0x04u  /* Low battery */
#define BYD_OTA_RES_TIMEOUT        0x05u  /* Timeout */
#define BYD_OTA_RES_PKG_CRC_FAIL   0x06u  /* Package CRC check failed */
#define BYD_OTA_RES_PKG_FORMAT_ERR 0x07u  /* Package format not supported */
#define BYD_OTA_RES_PKG_TYPE_ERR   0x08u  /* Package type mismatch */
#define BYD_OTA_RES_MEM_LOW        0x09u  /* Low memory */
#define BYD_OTA_RES_INSTALL_FAIL   0x0Au  /* Install failed */
#define BYD_OTA_RES_DATA_CRC_ERR   0x0Bu  /* Frame CRC error */
#define BYD_OTA_RES_FRAME_TOO_BIG  0x0Cu  /* Frame too large (exceeds MTU) */
#define BYD_OTA_RES_CRC_BYTE_SHORT 0x0Du  /* CRC bytes insufficient */
#define BYD_OTA_RES_IN_OTA         0x0Fu  /* OTA already in progress */
#define BYD_OTA_RES_REMOTE_LOST    0x10u  /* Remote disconnected */
#define BYD_OTA_RES_REMOTE_LOW_PWR 0x11u  /* Remote low battery */
#define BYD_OTA_RES_DATA_ERR       0x12u  /* Invalid data/length */
#define BYD_OTA_RES_IDENT_ERR      0x13u  /* Identity mismatch */
#define BYD_OTA_RES_INTERNAL       0x7Fu  /* Internal device error */
#define BYD_OTA_RES_TASK_NOT_EXIST 0x80u  /* Session not ready (e.g., DATA before START) */

/* Sends a complete FE FE response frame via GATT Notify. */
typedef void (*byd_ota_notify_fn)(uint8_t *data, uint16_t len);

/* Initialize session state and OTA characteristic defaults. */
void BYD_OTA_Init(void);

/* Register response sender callback (usually CHAR2 notify path). */
void BYD_OTA_RegisterNotify(byd_ota_notify_fn fn);

/* Set Peripheral task ID for erase/parse event posting. */
void BYD_OTA_SetTaskId(uint8_t task_id);

/* Post one erase event; actual erase runs in task context by blocks. */
void BYD_OTA_ArmEraseEvent(void);

/* Erase one block; return 1 if more blocks remain. */
uint8_t BYD_OTA_ProcessEraseEvent(void);

/* Post parse event: assemble/verify/write/reply in task context, not GATT callback. */
void BYD_OTA_ArmParseEvent(void);
void BYD_OTA_ProcessParseEvent(void);

/* Called on OTA CHAR1 write; len may be a fragment of a full frame. */
void BYD_OTA_OnChar1Write(const uint8_t *data, uint16_t len);

/* Called on BLE disconnection to abort in-progress OTA session. */
void BYD_OTA_OnLinkDisconnected(void);

#endif
