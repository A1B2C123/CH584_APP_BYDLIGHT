#ifndef ACCESS_H
#define ACCESS_H

typedef struct
{
__attribute__((aligned(4))) u8 	freq_band_num;   
__attribute__((aligned(4))) u8  CurrentID_H;
__attribute__((aligned(4))) u8  CurrentID_L;    
__attribute__((aligned(4))) u8 	Pair_ID;    
__attribute__((aligned(4))) u8  Save_Sw;  // 保存开关标志
}Access_data_t;

#define FREQ_ACCESS_ADDR 	(140*1024)
void Access_UserDataSave(Access_data_t *s_data);
void Access_UserDataLoad(Access_data_t *l_data);

#endif
