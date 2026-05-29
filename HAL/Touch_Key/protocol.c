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
static uint8_t     start_pos   = 0;   /* fine pos: 2-12 */
static uint8_t     last_pos    = 0;   /* fine pos: 2-12 */
static uint8_t     max_pos     = 0;
static uint8_t     min_pos     = 0;

static uint8_t     slide_T     = 0;
static uint8_t     slide_V     = 0;
static uint8_t     last_slide_pos = 0;   /* 上次报告滑动时的锚点位置 */
static uint8_t     slide_cooldown = 0;   /* 滑动冷却：防止抖动重复触发 */

static uint8_t     debounce_pos = 0;
static uint8_t     debounce_cnt = 0;
static uint8_t     release_cnt = 0;
static uint8_t     press_moved = 0;   /* 按压期间是否发生过位置变化（排除短滑误触双击） */
static uint8_t     prev_had_slide = 0;   /* 上次交互是否触发过SLIDE，用于ST_IDLE cross-slide阻塞 */
static uint8_t     last_slide_direction = 0; /* 上次SLIDE的实际方向：0x00=DOWN, 0x01=UP */
static uint8_t     last_release_pos = 0;  /* 上次松手时的位置（跨按压SLIDE检测） */
static uint16_t    release_timer = 0;     /* 松手后经过的时间 */
static uint8_t     long_locked = 0;
static uint16_t    lock_timer  = 0;
static uint8_t     cooldown    = 0;
static uint8_t     dclick_pending_release = 0;  /* 双击后阻塞残余按压直到手指抬起 */

/*
 * 位置精度：内部用 fine_pos，2=pos1.0, 3=pos1.5, 4=pos2.0, ... 12=pos6.0
 * 偶数 = 单键，奇数 = 相邻双键中点
 */
static uint8_t KeyToPosFine(uint8_t key)
{
    /* 单键 */
    if(key == KEY_6) return 2;   /* K5 → pos 1.0 (顶部) */
    if(key == KEY_5) return 4;   /* K4 → pos 2.0 */
    if(key == KEY_4) return 6;   /* K3 → pos 3.0 */
    if(key == KEY_3) return 8;   /* K0 → pos 4.0 */
    if(key == KEY_2) return 10;  /* K1 → pos 5.0 */
    if(key == KEY_1) return 12;  /* K2 → pos 6.0 (底部) */

    /* 相邻双键中点 */
    if(key == (KEY_5+KEY_6)) return 3;   /* pos 1.5 */
    if(key == (KEY_4+KEY_5)) return 5;   /* pos 2.5 */
    if(key == (KEY_3+KEY_4)) return 7;   /* pos 3.5 */
    if(key == (KEY_2+KEY_3)) return 9;   /* pos 4.5 */
    if(key == (KEY_1+KEY_2)) return 11;  /* pos 5.5 */

    return 0;  /* 无效 */
}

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

/*
 * Touch_Process — 触摸状态机
 *
 * 状态流转:
 *   ST_IDLE → (检测到稳定单键) → ST_DEBOUNCE
 *   ST_DEBOUNCE → (连续2tick确认) → ST_PRESS
 *   ST_DEBOUNCE → (松手) → ST_IDLE
 *   ST_PRESS → (位移步数变化) → 实时发出 OP_SLIDE
 *   ST_PRESS → (timer>=600ms 且位移≤1) → OP_LONG → ST_LOCK
 *   ST_PRESS → (松手确认) → ST_RELEASE
 *   ST_RELEASE → (120ms内再按) → OP_DCLICK → ST_IDLE
 *   ST_RELEASE → (超时) → ST_IDLE
 *   ST_LOCK → (超时+冷却) → ST_IDLE
 */
uint8_t Touch_Process(uint8_t key_val)
{
    uint8_t op = OP_NONE;
    timer += TICK_MS;
    if(timer > 65000u) timer = 65000u;  /* 防止uint16_t溢出回绕 */

    switch (state)
    {
        /* ============================================================
         * ST_IDLE: 等待初始触摸
         * ============================================================ */
        case ST_IDLE:
        {
            if(cooldown > 0)
            {
                cooldown--;
            }

            /* 双击后阻塞残余按压：直到手指完全抬起才恢复正常检测 */
            if(dclick_pending_release)
            {
                if(key_val == 0)
                {
                    dclick_pending_release = 0;  /* 手指已抬起，恢复 */
                }
                break;  /* 阻塞期间忽略所有按键 */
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
                uint8_t pos = KeyToPosFine(key_val);
                if(pos != 0)
                {
                    /* 进入消抖态 */
                    state = ST_DEBOUNCE;
                    debounce_pos  = pos;
                    debounce_cnt  = 1;
                    start_pos     = pos;
                    last_pos      = pos;
                    max_pos       = pos;
                    min_pos       = pos;
                    press_moved   = 0;
                    timer         = 0;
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

        /* ============================================================
         * ST_DEBOUNCE: 初次按压消抖
         * 连续2tick读到相同有效位置才确认进入按态
         * ============================================================ */
        case ST_DEBOUNCE:
        {
            if(key_val != 0)
            {
                uint8_t pos = KeyToPosFine(key_val);
                if(pos != 0)
                {
                    if(pos == debounce_pos)
                    {
                        debounce_cnt++;
                        if(debounce_cnt >= 2u)
                        {
                            /* 确认按压 */
                            state = ST_PRESS;
                            start_pos = pos;
                            last_pos  = pos;
                            max_pos   = pos;
                            min_pos   = pos;
                            last_slide_pos = pos;
                            printf("press at fine=%d\n", pos);
                        }
                    }
                    else
                    {
                        /* 位置变化，重新消抖 */
                        debounce_pos = pos;
                        debounce_cnt = 1;
                        start_pos    = pos;
                        last_pos     = pos;
                        max_pos      = pos;
                        min_pos      = pos;
                    }
                }
            }
            else
            {
                /* 消抖中松手 */
                state = ST_IDLE;
            }
            break;
        }

        /* ============================================================
         * ST_PRESS: 按压中，实时追踪滑动和长按
         * ============================================================ */
        case ST_PRESS:
        {
            /* --- 位置追踪：所有有效key（含相邻双键）都接受 --- */
            if(key_val != 0)
            {
                uint8_t pos = KeyToPosFine(key_val);
                if(pos != 0)
                {
                    last_pos = pos;  /* 立即更新，slide检测需要实时位置 */
                    if(pos > max_pos) max_pos = pos;
                    if(pos < min_pos) min_pos = pos;

                    /* 位置去抖计数（slide检测用） */
                    if(pos == debounce_pos)
                    {
                        debounce_cnt++;
                    }
                    else
                    {
                        debounce_pos = pos;
                        debounce_cnt = 1;
                    }

                    /* press_moved：任何位置变化即标记（用于阻断DCLICK，不需要debounce） */
                    if(pos != start_pos) press_moved = 1;
                }
            }

            /* --- 滑动冷却计数器 --- */
            if(slide_cooldown > 0)
            {
                slide_cooldown--;
            }

            /* --- 滑动检测：相对于上次锚点的增量触发 ---
             * slide_cooldown(50ms) + MIN_SLIDE_DISPLACEMENT(2半步) 已提供足够过滤
             * timer<550ms: 防止长按期间噪声触发SLIDE */
            if(timer < 550u)
            {
                int8_t diff = (int8_t)last_pos - (int8_t)last_slide_pos;
                int8_t abs_diff = (diff >= 0) ? diff : (int8_t)(-diff);

                /* 增量达到阈值 + 冷却已过：确认滑动 */
                if(abs_diff >= MIN_SLIDE_DISPLACEMENT && slide_cooldown == 0)
                {
                    slide_cooldown = SLIDE_DEBOUNCE_TICKS;
                    last_slide_pos = last_pos;  /* 更新锚点 */
                    press_moved = 1;            /* SLIDE触发即标记有位移，阻止后续DCLICK */
                    prev_had_slide = 1;         /* 标记本次交互有SLIDE，阻止下次cross-slide */

                    {
                        /* 缩放半步差值到 1-5 范围：(abs_diff+1)/2, clamp [1,5] */
                        uint8_t scaled = (uint8_t)((abs_diff + 1) / 2);
                        if(scaled > 5u) scaled = 5u;
                        if(scaled < 1u) scaled = 1u;
                        slide_V = scaled;
                    }
                    if(diff > 0)
                    {
                        slide_T = 0x01;  /* fine_pos增大=物理下滑 */
                        op = OP_SLIDE;
                        last_slide_direction = 0x01;
                        printf("slide down pos=%d diff=%d V=%d\n", last_pos, diff, slide_V);
                    }
                    else
                    {
                        slide_T = 0x00;  /* fine_pos减小=物理上滑 */
                        op = OP_SLIDE;
                        last_slide_direction = 0x00;
                        printf("slide up pos=%d diff=%d V=%d\n", last_pos, diff, slide_V);
                    }
                }
            }

            /* --- 长按检测 --- */
            if((timer >= LONG_PRESS_MS) && key_val != 0)
            {
                int16_t disp = (int16_t)max_pos - (int16_t)min_pos;
                if(disp < 2u)    /* 位移<1个物理键，避免与实时SLIDE冲突 */
                {
                    op = OP_LONG;
                    state = ST_LOCK;
                    long_locked = 1;
                    lock_timer  = 0;
                    press_cnt++;
                    printf("long press\n");
                    break;
                }
            }

            /* --- 松手检测 --- */
            if(key_val == 0)
            {
                release_cnt++;
                if(release_cnt >= RELEASE_CONFIRM)
                {
                    state = ST_RELEASE;
                    press_cnt++;
                    timer = 0;
                    release_cnt = 0;
                    last_release_pos = last_pos;  /* 记录松手位置，用于cross-slide检测 */
                    release_timer = 0;             /* 重置松手计时 */
                    last_slide_pos = 0;   /* 复位滑动锚点 */
                    slide_cooldown = 0;   /* 复位滑动冷却 */
                    printf("release\n");
                }
            }
            else
            {
                release_cnt = 0;
            }

            break;
        }

        /* ============================================================
         * ST_RELEASE: 松手，等待双击窗口
         * ============================================================ */
        case ST_RELEASE:
        {
            release_timer += TICK_MS;

            if(key_val != 0)
            {
                uint8_t pos2 = KeyToPosFine(key_val);
                if(pos2 != 0)
                {
                    /* 跨按压SLIDE检测：上次松手位置 → 本次按压位置
                     * 阈值=5(2.5个物理键)：大位移才是跨按压滑动
                     * 上次交互有SLIDE时跳过，防止连续下滑误触发cross-slide */
                    if(last_release_pos != 0 && release_timer <= 300u && !prev_had_slide)
                    {
                        int8_t cross_diff = (int8_t)pos2 - (int8_t)last_release_pos;
                        int8_t cross_abs = (cross_diff >= 0) ? cross_diff : (int8_t)(-cross_diff);
                        if(cross_abs >= 5 && slide_cooldown == 0)
                        {
                            slide_cooldown = SLIDE_DEBOUNCE_TICKS;
                            press_moved = 1;
                            prev_had_slide = 1;
                            last_slide_pos = pos2;
                            {
                                uint8_t scaled = (uint8_t)((cross_abs + 1) / 2);
                                if(scaled > 5u) scaled = 5u;
                                if(scaled < 1u) scaled = 1u;
                                slide_V = scaled;
                            }
                            if(cross_diff > 0) { slide_T = 0x01; op = OP_SLIDE; }  /* fine_pos增大=物理下滑 */
                            else               { slide_T = 0x00; op = OP_SLIDE; }  /* fine_pos减小=物理上滑 */
                            /* 直接进入消抖态继续追踪，不等双击窗口 */
                            state = ST_DEBOUNCE;
                            debounce_pos  = pos2;
                            debounce_cnt  = 1;
                            start_pos     = pos2;
                            last_pos      = pos2;
                            max_pos       = pos2;
                            min_pos       = pos2;
                            timer         = 0;
                            printf("cross-slide: %d->%d V=%d\n", last_release_pos, pos2, slide_V);
                            break;
                        }
                    }

                    /* 双击检测：偏差≤1个半步（同键区域）且第一次按压无位移 */
                    int8_t  diff  = (int8_t)pos2 - (int8_t)start_pos;
                    uint8_t adiff = (diff < 0) ? (uint8_t)(-diff) : (uint8_t)diff;
                    if(adiff <= 1u && !press_moved)
                    {
                        op = OP_DCLICK;
                        state = ST_IDLE;
                        dclick_pending_release = 1;
                        press_cnt++;
                        printf("double click\n");
                        break;
                    }
                }
            }

            if(timer >= DCLICK_WAIT_MS)
            {
                state = ST_IDLE;
                press_cnt = 0;
                prev_had_slide = 0;  /* 完全闲置后才重置 */
            }
            break;
        }

        /* ============================================================
         * ST_LOCK: 长按后锁定期
         * ============================================================ */
        case ST_LOCK:
        {
            if(key_val == 0)
            {
                long_locked = 0;
                lock_timer  = 0;
                cooldown    = UNLOCK_COOLDOWN;
                state = ST_IDLE;
                prev_had_slide = 0;
            }
            else
            {
                lock_timer++;
                if(lock_timer >= LONG_LOCK_TIMEOUT)
                {
                    long_locked = 0;
                    lock_timer  = 0;
                    cooldown    = UNLOCK_COOLDOWN;
                    state = ST_IDLE;
                    prev_had_slide = 0;
                }
            }
            break;
        }

        default:
            state = ST_IDLE;
            break;
    }

    return op;
}

uint8_t Touch_GetSlideT(void)
{
    return slide_T;
}

uint8_t Touch_GetSlideV(void)
{
    return slide_V;
}

uint8_t Touch_GetCurrPos(void)
{
    return Touch_Word_Read(0xA7);
}

void UART_Send(const uint8_t *buf, uint16_t len) {
    // 在这里实现你的串口发送
    // HAL_UART_Transmit(&huart1, buf, len, 100);
}
