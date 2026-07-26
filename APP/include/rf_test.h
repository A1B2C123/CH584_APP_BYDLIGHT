#ifndef RF_TEST_H
#define RF_TEST_H

#ifdef __cplusplus
extern "C" {
#endif

#include "wchrf.h"
#include "CH58x_common.h"
#include "RingMem.h"

#define RF_START_RX_EVENT        (1<<1)

extern uint8_t uartRingMemBuff[1024];
extern RingMemParm uartRingParm;

void RFRole_Init(void);
uint8_t Choose_CH(uint8_t cch);
void UART_Process_Data(void);
void PRBS9_Get(uint8_t *pData, uint16_t len);
void PRBS15_Get(uint8_t *pData, uint16_t len);
void TX_DATA(uint8_t *buf, uint8_t len);
void DtmProcess(void);

#ifdef __cplusplus
}
#endif

#endif /* RF_TEST_H */
