#ifndef __OTA_CRC_H
#define __OTA_CRC_H

#include <stdint.h>

/*==========================================================================
 * .ota_crc section 头部结构体（packed，布局固定）
 *
 * 偏移   字段        大小   说明
 * 0x08   fw_size     4B     固件大小（patch_crc32 填入）
 * 0x0C   crc32       4B     CRC32 校验值（patch_crc32 填入）
 * 0x10   magic       4B     0x42594441 ("BYDA")
 * 0x14   link_base   4B     链接基址 0x4000 或 0x22000
 * 0x18   reserved    4B     保留
 *
 * 布局由 packed struct 保证，不依赖编译器排列顺序。
 * magic/link_base/reserved 参与 CRC32 计算。
 * CRC32 仅跳过 fw_size + crc32 自身（offset 0x08~0x0F）。
 *========================================================================*/
typedef struct __attribute__((packed, aligned(4))) {
    volatile uint32_t fw_size;    /* 0x08 */
    volatile uint32_t crc32;      /* 0x0C */
    volatile uint32_t magic;      /* 0x10 */
    volatile uint32_t link_base;  /* 0x14 */
    volatile uint32_t reserved;   /* 0x18 */
} OTA_CrcHeader_t;

/* 偏移常量（相对于 Image 起始地址） */
#define OTA_FW_SIZE_OFFSET      0x0008u
#define OTA_CRC32_OFFSET        0x000Cu
#define OTA_MAGIC_OFFSET        0x0010u
#define OTA_LINK_BASE_OFFSET    0x0014u
#define OTA_RESERVED_OFFSET     0x0018u

/* 镜像分区绑定 magic */
#define OTA_MAGIC_VALUE         0x42594441u   /* "BYDA" */

/**
 * @brief  从 Flash 回读固件区域，计算 CRC32，与嵌入的预期值对比
 * @param  image_start  Image 起始地址（IMAGE_A_START_ADD 或 IMAGE_B_START_ADD）
 * @return 0=校验通过, 1=校验失败
 */
uint8_t OTA_VerifyCRC32(uint32_t image_start);

/**
 * @brief  校验镜像 link_base 是否匹配目标分区
 * @param  image_start  分区起始地址 (IMAGE_A_START_ADD 或 IMAGE_B_START_ADD)
 * @return 1=匹配, 0=不匹配或 magic 错误
 */
uint8_t verify_link_base(uint32_t image_start);

#endif /* __OTA_CRC_H */
