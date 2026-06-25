#ifndef __OTA_CRC_H
#define __OTA_CRC_H

#include <stdint.h>

/* CRC32 校验值在 Image 中的偏移地址（相对于 Image 起始） */
/* .ota_crc section 在 .init 中的实际布局（编译器可能重排变量顺序）：
 *   0x08: g_ota_fw_size (固件大小)
 *   0x0C: g_ota_crc32   (CRC32 校验值)
 * 以下偏移与 .map 文件中的实际地址一致 */
#define OTA_FW_SIZE_OFFSET      0x0008u  /* 固件大小 */
#define OTA_CRC32_OFFSET        0x000Cu  /* CRC32 校验值 */

/**
 * @brief  从 Flash 回读固件区域，计算 CRC32，与嵌入的预期值对比
 * @param  image_start  Image 起始地址（IMAGE_A_START_ADD 或 IMAGE_B_START_ADD）
 * @return 0=校验通过, 1=校验失败
 */
uint8_t OTA_VerifyCRC32(uint32_t image_start);

#endif /* __OTA_CRC_H */
