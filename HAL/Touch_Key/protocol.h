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

// 操作类型
#define OP_NONE         0
#define OP_CLICK        1
#define OP_DCLICK       2
#define OP_LONG         3
#define OP_SLIDE        4

// 时间配置 10ms调用一次
#define TICK_MS         10
#define CLICK_WAIT_MS   500
#define LONG_PRESS_MS   1000
#define SLIDE_WINDOW_MS 500

// 6个按键定义（从上到下 1~6）
#define KEY_1    0x04
#define KEY_2    0x02
#define KEY_3    0x01
#define KEY_4    0x08
#define KEY_5    0x10
#define KEY_6    0x20

// 状态机
typedef enum {
    ST_IDLE,
    ST_PRESS,
    ST_WAIT_CLICK
} TouchState;

uint16_t crc16_calc(const uint8_t *data, uint16_t len);
void Protocol_Init(const uint8_t *key, const uint8_t *iv);
uint8_t Touch_Process(uint8_t key_val);
uint8_t Touch_GetCurrPos(void);
uint8_t Touch_GetSlideV(void);
uint8_t Touch_GetSlideT(void);
void UART_Send(const uint8_t *buf, uint16_t len);

#endif