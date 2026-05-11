/********************************** (C) COPYRIGHT *******************************
 * File Name          : protocol.c
 * Author             : WCH
 * Version            : V1.2
 * Date               : 2022/01/18
 * Description        :
 *********************************************************************************
 * Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
 * Attention: This software (modified or not) and binary are used for 
 * microcontroller manufactured by Nanjing Qinheng Microelectronics.
 *******************************************************************************/

/******************************************************************************/
#include "CONFIG.h"
#include "HAL.h"
#include "protocol.h"

static AES256_CTX aes_ctx;
static uint8_t aes_iv[16];
static uint8_t seq_id = 0;

static TouchState  state       = ST_IDLE;
static uint16_t    timer       = 0;
static uint8_t     press_cnt   = 0;
static uint8_t     start_pos   = 0;
static uint8_t     last_pos    = 0;

static uint8_t     slide_T     = 0;
static uint8_t     slide_V     = 0;
static uint16_t    press_dur   = 0;
static uint8_t     debounce_pos = 0;
static uint8_t     debounce_cnt = 0;
static uint8_t     release_cnt = 0;
static uint8_t     long_locked = 0;
static uint8_t     max_pos     = 0;
static uint8_t     min_pos     = 0;
static uint16_t    lock_timer  = 0;
static uint8_t     cooldown    = 0;  /* long_locked解锁冷却期计数器 */  /* long_locked超时计数器 */

uint16_t crc16_calc(const uint8_t *data, uint16_t len)
{
    uint16_t crc = 0xFFFF;
    for(uint16_t i=0; i<len; i++){
        crc ^= data[i];
        for(uint8_t j=0; j<8; j++){
            if(crc & 1) crc = (crc>>1) ^ 0xA001;
            else crc >>= 1;
        }
    }
    return crc;
}

static uint16_t aes_enc(const uint8_t *in, uint8_t *out, uint16_t l) {
    uint8_t tmp[64]; memcpy(tmp, in, l);
    uint16_t pl = l;
    while (pl%16) pl++;
    uint8_t pad = pl-l;
    memset(tmp+l, pad, pad);
    aes256_cbc_encrypt(&aes_ctx, aes_iv, tmp, out, pl);
    return pl;
}

static uint16_t aes_dec(const uint8_t *in, uint8_t *out, uint16_t l) {
    aes256_cbc_decrypt(&aes_ctx, aes_iv, in, out, l);
    return pkcs7_unpad(out, l);
}

void Car_Send(uint16_t op, const uint8_t *pay, uint16_t pay_len) {
    uint8_t buf[128], enc[64];
    uint16_t enc_len = 0;
    if (pay_len > 0) enc_len = aes_enc(pay, enc, pay_len);
    uint16_t crc = crc16_calc(enc, enc_len);

    buf[0] = FRAME_HDR0; 
    buf[1] = FRAME_HDR1; 
    buf[2] = FRAME_HDR2;
    buf[3] = PROTO_VER;
    buf[4] = BIZ_TOUCH;
    buf[5] = FLAG_ACK_REQ | FLAG_ENC;
    buf[6] = seq_id++;
    buf[7] = (op>>8)&0xFF; 
    buf[8] = op&0xFF;
    buf[9] = (enc_len>>8)&0xFF; 
    buf[10] = enc_len&0xFF;
    memcpy(&buf[11], enc, enc_len);
    buf[11+enc_len] = (crc>>8)&0xFF;
    buf[11+enc_len+1] = crc&0xFF;
    buf[11+enc_len+2] = FRAME_TAIL;

    UART_Send(buf, 11+enc_len+3);
}

void Protocol_Init(const uint8_t *key, const uint8_t *iv) {
    aes256_init(&aes_ctx, key);
    memcpy(aes_iv, iv, 16);
    seq_id = 0;
}
/////////////////////////////////////////////////////////////////////////////////////////
// 按键值转位置 1~6
static uint8_t KeyToPos(uint8_t key)
{
    /* PCB 物理顺序: K5(Pin1/顶部) → K4 → K3 → K0 → K1 → K2(Pin4/底部)
     * 修正映射: pos 1=物理顶部, pos 6=物理底部 */
    if(key == KEY_6)              return 1;   // K5(0x20) → pos 1 (物理顶部)
    else if(key == KEY_5)         return 2;   // K4(0x10) → pos 2
    else if(key == KEY_4)         return 3;   // K3(0x08) → pos 3
    else if(key == KEY_3)         return 4;   // K0(0x01) → pos 4
    else if(key == KEY_2)         return 5;   // K1(0x02) → pos 5
    else if(key == KEY_1)         return 6;   // K2(0x04) → pos 6 (物理底部)

    /* 相邻两键：返回中间位置（手指覆盖两个键时的主位置） */
    else if(key == (KEY_5+KEY_6)) return 1;   // K5+K6 → pos 1
    else if(key == (KEY_4+KEY_5)) return 2;   // K4+K5 → pos 2
    else if(key == (KEY_3+KEY_4)) return 3;   // K3+K4 → pos 3
    else if(key == (KEY_2+KEY_3)) return 4;   // K2+K3 → pos 4
    else if(key == (KEY_1+KEY_2)) return 5;   // K1+K2 → pos 5

    /* 三键及以上或不相邻组合：返回无效 */
    return 0;
}

static uint8_t KeyToPosSlide(uint8_t key)
{
    /* PCB 物理顺序: K5(顶部) → K4 → K3 → K0 → K1 → K2(底部)
     * 修正映射: pos 1=物理顶部, pos 6=物理底部 */
    if(key == KEY_6)   return 1;   // K5(0x20) → pos 1 (物理顶部)
    else if(key == KEY_5)  return 2;
    else if(key == KEY_4)  return 3;
    else if(key == KEY_3)  return 4;
    else if(key == KEY_2)  return 5;
    else if(key == KEY_1)  return 6;  // K2(0x04) → pos 6 (物理底部)

    return 0;
}

// 判断是否是相邻按键相加 → 是则过滤
static bool IsAdjacentSum(uint8_t key)
{
    if( key == (KEY_1+KEY_2)
     || key == (KEY_2+KEY_3)
     || key == (KEY_3+KEY_4)
     || key == (KEY_4+KEY_5)
     || key == (KEY_5+KEY_6) )
    {
        return true;
    }
    return false;
}

uint8_t Touch_Process(uint8_t key_val)
{
    uint8_t op = OP_NONE;
    timer += TICK_MS;

    switch (state)
    {
        case ST_IDLE:
        {
            if(cooldown > 0)
            {
                cooldown--;
            }

            if (key_val == 0)
            {
                if(long_locked)
                {
                    long_locked = 0;
                    lock_timer  = 0;
                    cooldown    = UNLOCK_COOLDOWN;
                }
            }
            else if (!long_locked && cooldown == 0)
            {
                uint8_t pos = KeyToPos(key_val);
                if(pos != 0)
                {
                    state = ST_PRESS;
                    start_pos   = pos;
                    last_pos    = pos;
                    max_pos     = pos;
                    min_pos     = pos;
                    debounce_pos = pos;
                    debounce_cnt = 0;
                    release_cnt  = 0;
                    timer = 0;
                }
            }
            else if(long_locked)
            {
                lock_timer++;
                if(lock_timer >= LONG_LOCK_TIMEOUT)
                {
                    long_locked = 0;
                    lock_timer  = 0;
                    cooldown    = UNLOCK_COOLDOWN;
                }
            }
            break;
        }

        case ST_PRESS:
        {
            if(key_val != 0 && !IsAdjacentSum(key_val))
            {
                uint8_t curr_pos = KeyToPosSlide(key_val);
                if(curr_pos != 0)
                {
                    if(curr_pos == debounce_pos)
                    {
                        debounce_cnt++;
                        if(debounce_cnt >= 2u)
                        {
                            last_pos = curr_pos;
                            if(curr_pos > max_pos) max_pos = curr_pos;
                            if(curr_pos < min_pos) min_pos = curr_pos;
                        }
                    }
                    else
                    {
                        debounce_pos = curr_pos;
                        debounce_cnt = 1u;
                    }
                }
            }

            if((timer >= LONG_PRESS_MS) && key_val != 0)
            {
                int8_t diff_max = (int8_t)max_pos - (int8_t)start_pos;
                int8_t diff_min = (int8_t)min_pos - (int8_t)start_pos;
                uint8_t abs_max = (diff_max < 0) ? (uint8_t)(-diff_max) : (uint8_t)diff_max;
                uint8_t abs_min = (diff_min < 0) ? (uint8_t)(-diff_min) : (uint8_t)diff_min;
                uint8_t abs_disp = (abs_max > abs_min) ? abs_max : abs_min;

                if(abs_disp <= 1u)
                {
                    op = OP_LONG;
                    state = ST_IDLE;
                    long_locked = 1;
                    lock_timer  = 0;
                    press_cnt++;
                    printf("long press\n");
                    break;
                }
            }

            if(key_val == 0)
            {
                release_cnt++;
                if(release_cnt >= RELEASE_CONFIRM)
                {
                    state = ST_WAIT_CLICK;
                    press_dur = timer;
                    press_cnt++;
                    timer = 0;
                    release_cnt = 0;
                    if(debounce_cnt > 0 && debounce_pos != last_pos)
                    {
                        last_pos = debounce_pos;
                        if(debounce_pos > max_pos) max_pos = debounce_pos;
                        if(debounce_pos < min_pos) min_pos = debounce_pos;
                    }
                }
            }
            else
            {
                release_cnt = 0;
            }

            break;
        }

        case ST_WAIT_CLICK:
        {
            if((key_val != 0 && KeyToPos(key_val) != 0))
            {
                uint8_t pos2 = KeyToPos(key_val);
                int8_t  diff = (int8_t)pos2 - (int8_t)start_pos;
                uint8_t adiff = (diff < 0) ? (uint8_t)(-diff) : (uint8_t)diff;

                if(pos2 <= 6u && adiff <= 2u)
                {
                    op = OP_DCLICK;
                    state = ST_IDLE;
                    press_cnt++;
                    printf("double click\n");
                }
            }
            else
            {
                int8_t delta_max = (int8_t)max_pos - (int8_t)start_pos;
                int8_t delta_min = (int8_t)min_pos - (int8_t)start_pos;
                int8_t abs_delta = (delta_max < 0) ? (int8_t)(-delta_max) : delta_max;
                int8_t abs_delta2 = (delta_min < 0) ? (int8_t)(-delta_min) : delta_min;
                if(abs_delta2 > abs_delta) abs_delta = abs_delta2;

                if(abs_delta >= 1 && press_dur < SLIDE_MAX_PRESS_MS)
                {
                    int8_t slide_delta = (int8_t)last_pos - (int8_t)start_pos;
                    if(slide_delta < 0)
                    {
                        slide_T = 0x00;
                        slide_V = (uint8_t)(-slide_delta);
                    }
                    else
                    {
                        slide_T = 0x01;
                        slide_V = (uint8_t)slide_delta;
                    }

                    if(slide_V > 6) slide_V = 6;
                    if(slide_V < 1) slide_V = 1;

                    op = OP_SLIDE;
                    state = ST_IDLE;
                    printf("slide start=%d last=%d max=%d min=%d delta=%d T=%02x V=%02d\n",
                           start_pos, last_pos, max_pos, min_pos, slide_delta, slide_T, slide_V);
                }
                else if(timer >= DCLICK_WAIT_MS)
                {
                    state = ST_IDLE;
                    press_cnt = 0;
                }
            }
            break;
        }

        default:
            start_pos = 0;
            last_pos  = 0;
            max_pos   = 0;
            min_pos   = 0;
            debounce_pos = 0;
            debounce_cnt = 0;
            long_locked  = 0;
            lock_timer  = 0;
            cooldown    = 0;
            state = ST_IDLE;
            press_cnt = 0;
            break;
    }

    return op;
}

// 获取滑动方向 00/01
uint8_t Touch_GetSlideT(void)
{
    return slide_T;
}

// 获取滑动格数 1~6
uint8_t Touch_GetSlideV(void)
{
    return slide_V;
}

/**
 * @brief  获取当前触摸位置
 */
uint8_t Touch_GetCurrPos(void)
{
    return Touch_Word_Read(0xA7);
}

void UART_Send(const uint8_t *buf, uint16_t len) {
    // 在这里实现你的串口发送
    // HAL_UART_Transmit(&huart1, buf, len, 100);
}


