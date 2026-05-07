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
    if(key == KEY_1) 							return 1;
    else if(key == KEY_2) 				return 2;
    else if(key == KEY_3) 				return 3;
    else if(key == KEY_4) 				return 4;
    else if(key == KEY_5) 				return 5;
    else if(key == KEY_6) 				return 6;
    else if(key == (KEY_1+KEY_2)) return (KEY_1+KEY_2);   	
    else if(key == (KEY_2+KEY_3))	return (KEY_2+KEY_3);   	
    else if(key == (KEY_3+KEY_4))	return (KEY_3+KEY_4);
    else if(key == (KEY_4+KEY_5))	return (KEY_4+KEY_5);  	
    else if(key == (KEY_5+KEY_6))	return (KEY_5+KEY_6);
   	
    return 0;
}

static uint8_t KeyToPosSlide(uint8_t key)
{
    if(key == KEY_1) return 1;
    else if(key == KEY_2) return 2;
    else if(key == KEY_3) return 3;
    else if(key == KEY_4) return 4;
    else if(key == KEY_5) return 5;
    else if(key == KEY_6) return 6;
   	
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
        // ==================== 空闲 ====================
        case ST_IDLE:
            if (key_val != 0)
            {
                uint8_t pos = KeyToPos(key_val);
                if(pos != 0)
                {
                    state = ST_PRESS;
                    if((pos==1)||(pos==2)||(pos==3)||(pos==4)||(pos==5)||(pos==6))
                    {
	                    start_pos = pos;
	                    last_pos  = pos;                     	
                    }                   	
                    timer = 0;
                }
            }
            break;

        // ==================== 按下中 ====================
        case ST_PRESS:
        {
            // 真正松手
            if(key_val == 0)
            {
                state = ST_WAIT_CLICK;
                press_cnt++;
                timer = 0;
            }
            // 过滤2：相邻按键相加 → 直接忽略
            if(IsAdjacentSum(key_val))
            {
                break;
            }

            // 有效按键
            uint8_t curr_pos = KeyToPosSlide(key_val);
            if(curr_pos == 0)
            {
                break;
            }

            // 更新最后位置
            last_pos = curr_pos;   
            
            // 长按
            if(timer >= LONG_PRESS_MS)
            {
                op = OP_LONG;
                state = ST_IDLE;
                press_cnt++;
                printf("long press\n");
                break;
            }

            break;
        }

        // ==================== 等待单击/双击 ====================
        case ST_WAIT_CLICK:
            if((key_val != 0 && KeyToPos(key_val) != 0))
            {
                op = OP_DCLICK;
                state = ST_IDLE;
                press_cnt++;
                printf("double click\n");
            }
            // 500ms内滑动判断
            else if(timer <= SLIDE_WINDOW_MS)
            {
                int8_t delta = last_pos - start_pos;
                int8_t abs_delta = (delta < 0) ? (int8_t)(-delta) : delta;
                if(abs_delta >= 2)
                {
                	  press_cnt++;
                    if(delta < 0)
                    {
                        slide_T = 0x00;
                        slide_V = -delta;
                    }
                    else
                    {
                        slide_T = 0x01;
                        slide_V = delta;
                    }

                    if(slide_V > 6) slide_V = 6;
                    if(slide_V < 1) slide_V = 1;

                    op = OP_SLIDE;
                    state = ST_IDLE;
                    printf("start pos:%d last pos:%d delta=%d slide T=%02x V=%02d\n", start_pos, last_pos, delta, slide_T, slide_V);
                    break;
                }
            }            
            else if(timer >= CLICK_WAIT_MS)
            {
                if(press_cnt <= 1)
                {
                    op = OP_CLICK;
                    printf("single click\n");
                }
                state = ST_IDLE;
                press_cnt = 0;
            }
            break;

        default:
            start_pos = 0;
            last_pos  = 0;        	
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
//	uint8_t Current_flag,curr_pos;
//	static uint8_t xxxxxxx;
	
//	Current_flag=Touch_Word_Read(0xA7);
//	if(xxxxxxx!=Current_flag)
//	{
//		printf("Current_flag: 0x%x\n",Current_flag); 
//		xxxxxxx=Current_flag;
//	}
//	switch(Current_flag)
//	{
//		case 0x04:
//			curr_pos=1;
//			break;
//			
//		case 0x02:
//			curr_pos=2;			
//			break;	
//			
//		case 0x01:
//			curr_pos=3;				
//			break;	
//			
//		case 0x08:
//			curr_pos=4;				
//			break;		
//			
//		case 0x10:
//			curr_pos=5;				
//			break;	
//			
//		case 0x20:
//			curr_pos=6;				
//			break;	
//			
//		default:
//			if(Current_flag==0)
//			{
//				curr_pos=0;					
//			}			
//			break;																		
//	}	
    return Touch_Word_Read(0xA7);
}

void UART_Send(const uint8_t *buf, uint16_t len) {
    // 在这里实现你的串口发送
    // HAL_UART_Transmit(&huart1, buf, len, 100);
}


