/********************************** (C) COPYRIGHT *******************************
 * File Name          : RingMem.C
 * Author             : WCH (transplanted)
 * Version            : V1.0
 * Description        : Ring buffer for UART DTM command reception
 *******************************************************************************/

#include "rf_test.h"
#include "RingMem.h"

/*********************************************************************
 * PUBLIC FUNCTIONS
 */

__HIGH_CODE
void RingMemInit(RingMemParm *Parm, uint8_t *StartAddr, uint32_t MaxLen)
{
    Parm->pData       = StartAddr;
    Parm->pWrite      = StartAddr;
    Parm->pRead       = StartAddr;
    Parm->RemanentLen = MaxLen;
    Parm->CurrentLen  = 0;
    Parm->pEnd        = StartAddr + MaxLen;
    Parm->MaxLen      = MaxLen;
}

__HIGH_CODE
uint8_t RingMemWrite(RingMemParm *Parm, uint8_t *pData, uint32_t len)
{
    uint32_t i, edgelen;

    if(len > Parm->RemanentLen)
        return 1;

    edgelen = Parm->pEnd - Parm->pWrite;

    if(len > edgelen)
    {
        for(i = 0; i < edgelen; i++)
            *Parm->pWrite++ = *pData++;
        Parm->pWrite = Parm->pData;
        for(i = 0; i < (len - edgelen); i++)
            *Parm->pWrite++ = *pData++;
    }
    else
    {
        for(i = 0; i < len; i++)
            *Parm->pWrite++ = *pData++;
    }

    Parm->RemanentLen -= len;
    Parm->CurrentLen  += len;
    return 0;
}

__HIGH_CODE
uint8_t RingMemRead(RingMemParm *Parm, uint8_t *pData, uint32_t len)
{
    uint32_t i, edgelen;

    if(len > Parm->CurrentLen)
        return 1;

    edgelen = Parm->pEnd - Parm->pRead;

    if(len > edgelen)
    {
        for(i = 0; i < edgelen; i++)
            *pData++ = *Parm->pRead++;
        Parm->pRead = Parm->pData;
        for(i = 0; i < (len - edgelen); i++)
            *pData++ = *Parm->pRead++;
    }
    else
    {
        for(i = 0; i < len; i++)
            *pData++ = *Parm->pRead++;
    }

    Parm->RemanentLen += len;
    Parm->CurrentLen  -= len;
    return 0;
}

__HIGH_CODE
uint8_t RingMemCopy(RingMemParm *Parm, uint8_t *pData, uint32_t len)
{
    uint32_t i, edgelen;
    uint8_t *pRead = Parm->pRead;

    if(len > Parm->CurrentLen)
        return 1;

    edgelen = Parm->pEnd - Parm->pRead;

    if(len > edgelen)
    {
        for(i = 0; i < edgelen; i++)
            *pData++ = *pRead++;
        pRead = Parm->pData;
        for(i = 0; i < (len - edgelen); i++)
            *pData++ = *pRead++;
    }
    else
    {
        for(i = 0; i < len; i++)
            *pData++ = *pRead++;
    }
    return 0;
}

__HIGH_CODE
uint8_t RingMemDelete(RingMemParm *Parm, uint32_t len)
{
    uint32_t edgelen;

    if(len > Parm->CurrentLen)
        return 1;

    edgelen = Parm->pEnd - Parm->pRead;

    if(len > edgelen)
    {
        Parm->pRead += edgelen;
        Parm->pRead  = Parm->pData;
        Parm->pRead += (len - edgelen);
    }
    else
    {
        Parm->pRead += len;
    }

    Parm->RemanentLen += len;
    Parm->CurrentLen  -= len;
    return 0;
}

__HIGH_CODE
uint8_t RingAddInStart(RingMemParm *Parm, uint8_t *pData, uint32_t len)
{
    uint32_t i, edgelen;

    if(len > Parm->RemanentLen)
        return 1;

    edgelen = Parm->pRead - Parm->pData;

    if(len > edgelen)
    {
        for(i = 0; i < edgelen; i++)
            *Parm->pRead-- = *pData++;
        Parm->pRead = Parm->pData + Parm->MaxLen;
        for(i = 0; i < (len - edgelen); i++)
            *Parm->pRead-- = *pData++;
    }
    else
    {
        for(i = 0; i < len; i++)
            *Parm->pRead-- = *pData++;
    }

    Parm->RemanentLen -= len;
    Parm->CurrentLen  += len;
    return 0;
}

__HIGH_CODE
uint8_t RingReturnSingleData(RingMemParm *Parm, uint32_t Num)
{
    uint32_t edgelen;

    if(Parm->RemanentLen < Parm->MaxLen)
    {
        edgelen = Parm->pEnd - Parm->pRead;
        if(Num >= edgelen)
            return Parm->pData[Num - edgelen];
        else
            return Parm->pRead[Num];
    }
    else
        return 0;
}

__HIGH_CODE
void *__wrap_memset(void *src, int value, size_t size)
{
    char *p = src;
    while(size--)
        *p++ = value;
    return src;
}

__HIGH_CODE
int __wrap_memcmp(void *src, const void *dst, size_t size)
{
    const char *p1 = src;
    const char *p2 = dst;
    while(size--)
    {
        if(*p1 != *p2)
            return *p1 - *p2;
        p1++;
        p2++;
    }
    return 0;
}
