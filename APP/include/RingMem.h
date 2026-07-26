#ifndef RINGMEM_H
#define RINGMEM_H

#include <stdint.h>

#ifndef SUCCESS
#define SUCCESS  0
#endif

/* 缓冲区结构体 */
typedef struct {
    uint8_t  *pData;
    uint8_t  *pWrite;
    uint8_t  *pRead;
    uint8_t  *pEnd;
    volatile uint32_t  RemanentLen;
    volatile uint32_t  CurrentLen;
    volatile uint32_t  MaxLen;
} RingMemParm;

void     RingMemInit(RingMemParm *Parm, uint8_t *StartAddr, uint32_t MaxLen);
uint8_t  RingMemWrite(RingMemParm *Parm, uint8_t *pData, uint32_t len);
uint8_t  RingMemRead(RingMemParm *Parm, uint8_t *pData, uint32_t len);
uint8_t  RingMemCopy(RingMemParm *Parm, uint8_t *pData, uint32_t len);
uint8_t  RingMemDelete(RingMemParm *Parm, uint32_t len);
uint8_t  RingAddInStart(RingMemParm *Parm, uint8_t *pData, uint32_t len);
uint8_t  RingReturnSingleData(RingMemParm *Parm, uint32_t Num);

int      __wrap_memcmp(void *src, const void *dst, size_t size);
void    *__wrap_memset(void *src, int value, size_t size);

#endif /* RINGMEM_H */
