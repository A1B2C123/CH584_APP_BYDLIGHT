#ifndef PROTOCOL_H
#define PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>
#include "aes256.h"

#define FRAME_HDR0      0xA9
#define FRAME_HDR1      0xCE
#define FRAME_HDR2      0x31
#define FRAME_TAIL      0x4E
#define PROTO_VER       0x10
#define BIZ_TOUCH       0x03
#define FLAG_ACK_REQ    0x80
#define FLAG_ENC        0x40

// 触摸操作码
#define OP_NONE         0
#define OP_CLICK        1
#define OP_DCLICK       2
#define OP_LONG         3
#define OP_SLIDE        4

// 时间参数 10ms一个tick
#define TICK_MS         10
#define LONG_PRESS_MS       600
#define DCLICK_WAIT_MS      1000
#define RELEASE_CONFIRM     3u
#define LONG_LOCK_TIMEOUT   30u
#define UNLOCK_COOLDOWN     3u
#define SLIDE_DEBOUNCE_TICKS 5u  /* 滑动去抖：50ms冷却，过滤5-10Hz手抖 */
#define PRESS_MOVED_COOLDOWN_TICKS 100u  /* 滑动后双击阻止冷却：500ms（50×10ms） */
#define MIN_SLIDE_DISPLACEMENT 3  /* 增量位移至少3个半步才触发滑动（过滤双击微动） */
#define PRESS_POS_DEBOUNCE   3u  /* ST_PRESS位置变化确认tick数（30ms） */

// 6个按键定义（物理位置 1~6）
#define KEY_1    0x04   /* K2 底部 */
#define KEY_2    0x02   /* K1 */
#define KEY_3    0x01   /* K0 */
#define KEY_4    0x08   /* K3 */
#define KEY_5    0x10   /* K4 */
#define KEY_6    0x20   /* K5 顶部 */

// 触摸状态机状态
typedef enum {
    ST_IDLE = 0,
    ST_DEBOUNCE,
    ST_PRESS,
    ST_RELEASE,
    ST_DEBOUNCE2,  /* 双击窗口内第二次按压消抖 */
    ST_LOCK
} TouchState;

uint16_t crc16_calc(const uint8_t *data, uint16_t len);
void Protocol_Init(const uint8_t *key, const uint8_t *iv);
uint8_t Touch_Process(uint8_t key_val);
uint8_t Touch_GetCurrPos(void);
uint8_t Touch_GetSlideV(void);
uint8_t Touch_GetSlideT(void);
void UART_Send(const uint8_t *buf, uint16_t len);

#endif
