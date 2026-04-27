#include "CONFIG.h" 
#include "CH58x_common.h"
#include "access.h"


void Flash_WriteAnyLengthData(uint32_t addr, uint32_t len, uint8_t *u8_data)
{
//    EEPROM_ERASE(addr, len * 4);
//    EEPROM_WRITE(addr, u8_data, len * 4);    

			FLASH_ROM_ERASE(addr, 256); 
			FLASH_ROM_WRITE(addr, (uint8_t *)u8_data, len);
}

void Flash_ReadAnyLengthData(uint32_t addr, uint32_t len, uint8_t *u8_data)
{
//	EEPROM_READ(addr, u8_data, len * 4);	
 		FLASH_ROM_READ(addr, (uint8_t *)u8_data, len);
}

void Access_UserDataSave(Access_data_t *s_data)
{
    if (s_data != 0)
    {
      Flash_WriteAnyLengthData(FREQ_ACCESS_ADDR, sizeof(Access_data_t), (uint8_t *)s_data);  //在地址Save_As_EEPROM_Adrr写入数据
    }
}

void Access_UserDataLoad(Access_data_t *l_data)
{
    if (l_data != 0)
    {
     	Flash_ReadAnyLengthData(FREQ_ACCESS_ADDR, sizeof(Access_data_t), (uint8_t *)l_data);   //读取地址0x3F00所在扇区 
    }
}

