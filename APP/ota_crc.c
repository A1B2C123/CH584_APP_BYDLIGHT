/******************************************************************************
 * @file    ota_crc.c
 * @brief   OTA CRC32 校验：post-build 嵌入 + Flash 回读验证
 *
 * 流程：
 *   1. 编译后 post-build 脚本计算固件 CRC32，写入 bin 文件偏移 0x4008
 *   2. OTA 接收完成后，回读 Flash 整个 Image 区域计算 CRC32
 *   3. 与 Flash 中嵌入的预期 CRC32 对比，不匹配则拒绝 reboot
 ******************************************************************************/

#include <stdint.h>
#include "CONFIG.h"
#include "CH58x_common.h"
#include "ota.h"
#include "ota_crc.h"
#include "byd_ota.h"

/* CRC32 查表法（标准多项式 0x04C11DB7，反射）
 * 表在 .rodata (Flash)，不占 RAM。大小 1024 字节。 */
static const uint32_t crc32_table[256] = {
    0x00000000u, 0x77073096u, 0xEE0E612Cu, 0x990951BAu,
    0x076DC419u, 0x706AF48Fu, 0xE963A535u, 0x9E6495A3u,
    0x0EDB8832u, 0x79DCB8A4u, 0xE0D5E91Eu, 0x97D2D988u,
    0x09B64C2Bu, 0x7EB17CBDu, 0xE7B82D07u, 0x90BF1D91u,
    0x1DB71064u, 0x6AB020F2u, 0xF3B97148u, 0x84BE41DEu,
    0x1ADAD47Du, 0x6DDDE4EBu, 0xF4D4B551u, 0x83D385C7u,
    0x136C9856u, 0x646BA8C0u, 0xFD62F97Au, 0x8A65C9ECu,
    0x14015C4Fu, 0x63066CD9u, 0xFA0F3D63u, 0x8D080DF5u,
    0x3B6E20C8u, 0x4C69105Eu, 0xD56041E4u, 0xA2677172u,
    0x3C03E4D1u, 0x4B04D447u, 0xD20D85FDu, 0xA50AB56Bu,
    0x35B5A8FAu, 0x42B2986Cu, 0xDBBBC9D6u, 0xACBCF940u,
    0x32D86CE3u, 0x45DF5C75u, 0xDCD60DCFu, 0xABD13D59u,
    0x26D930ACu, 0x51DE003Au, 0xC8D75180u, 0xBFD06116u,
    0x21B4F4B5u, 0x56B3C423u, 0xCFBA9599u, 0xB8BDA50Fu,
    0x2802B89Eu, 0x5F058808u, 0xC60CD9B2u, 0xB10BE924u,
    0x2F6F7C87u, 0x58684C11u, 0xC1611DABu, 0xB6662D3Du,
    0x76DC4190u, 0x01DB7106u, 0x98D220BCu, 0xEFD5102Au,
    0x71B18589u, 0x06B6B51Fu, 0x9FBFE4A5u, 0xE8B8D433u,
    0x7807C9A2u, 0x0F00F934u, 0x9609A88Eu, 0xE10E9818u,
    0x7F6A0DBBu, 0x086D3D2Du, 0x91646C97u, 0xE6635C01u,
    0x6B6B51F4u, 0x1C6C6162u, 0x856530D8u, 0xF262004Eu,
    0x6C0695EDu, 0x1B01A57Bu, 0x8208F4C1u, 0xF50FC457u,
    0x65B0D9C6u, 0x12B7E950u, 0x8BBEB8EAu, 0xFCB9887Cu,
    0x62DD1DDFu, 0x15DA2D49u, 0x8CD37CF3u, 0xFBD44C65u,
    0x4DB26158u, 0x3AB551CEu, 0xA3BC0074u, 0xD4BB30E2u,
    0x4ADFA541u, 0x3DD895D7u, 0xA4D1C46Du, 0xD3D6F4FBu,
    0x4369E96Au, 0x346ED9FCu, 0xAD678846u, 0xDA60B8D0u,
    0x44042D73u, 0x33031DE5u, 0xAA0A4C5Fu, 0xDD0D7CC9u,
    0x5005713Cu, 0x270241AAu, 0xBE0B1010u, 0xC90C2086u,
    0x5768B525u, 0x206F85B3u, 0xB966D409u, 0xCE61E49Fu,
    0x5EDEF90Eu, 0x29D9C998u, 0xB0D09822u, 0xC7D7A8B4u,
    0x59B33D17u, 0x2EB40D81u, 0xB7BD5C3Bu, 0xC0BA6CADu,
    0xEDB88320u, 0x9ABFB3B6u, 0x03B6E20Cu, 0x74B1D29Au,
    0xEAD54739u, 0x9DD277AFu, 0x04DB2615u, 0x73DC1683u,
    0xE3630B12u, 0x94643B84u, 0x0D6D6A3Eu, 0x7A6A5AA8u,
    0xE40ECF0Bu, 0x9309FF9Du, 0x0A00AE27u, 0x7D079EB1u,
    0xF00F9344u, 0x8708A3D2u, 0x1E01F268u, 0x6906C2FEu,
    0xF762575Du, 0x806567CBu, 0x196C3671u, 0x6E6B06E7u,
    0xFED41B76u, 0x89D32BE0u, 0x10DA7A5Au, 0x67DD4ACCu,
    0xF9B9DF6Fu, 0x8EBEEFF9u, 0x17B7BE43u, 0x60B08ED5u,
    0xD6D6A3E8u, 0xA1D1937Eu, 0x38D8C2C4u, 0x4FDFF252u,
    0xD1BB67F1u, 0xA6BC5767u, 0x3FB506DDu, 0x48B2364Bu,
    0xD80D2BDAu, 0xAF0A1B4Cu, 0x36034AF6u, 0x41047A60u,
    0xDF60EFC3u, 0xA867DF55u, 0x316E8EEFu, 0x4669BE79u,
    0xCB61B38Cu, 0xBC66831Au, 0x256FD2A0u, 0x5268E236u,
    0xCC0C7795u, 0xBB0B4703u, 0x220216B9u, 0x5505262Fu,
    0xC5BA3BBEu, 0xB2BD0B28u, 0x2BB45A92u, 0x5CB36A04u,
    0xC2D7FFA7u, 0xB5D0CF31u, 0x2CD99E8Bu, 0x5BDEAE1Du,
    0x9B64C2B0u, 0xEC63F226u, 0x756AA39Cu, 0x026D930Au,
    0x9C0906A9u, 0xEB0E363Fu, 0x72076785u, 0x05005713u,
    0x95BF4A82u, 0xE2B87A14u, 0x7BB12BAEu, 0x0CB61B38u,
    0x92D28E9Bu, 0xE5D5BE0Du, 0x7CDCEFB7u, 0x0BDBDF21u,
    0x86D3D2D4u, 0xF1D4E242u, 0x68DDB3F8u, 0x1FDA836Eu,
    0x81BE16CDu, 0xF6B9265Bu, 0x6FB077E1u, 0x18B74777u,
    0x88085AE6u, 0xFF0F6A70u, 0x66063BCAu, 0x11010B5Cu,
    0x8F659EFFu, 0xF862AE69u, 0x616BFFD3u, 0x166CCF45u,
    0xA00AE278u, 0xD70DD2EEu, 0x4E048354u, 0x3903B3C2u,
    0xA7672661u, 0xD06016F7u, 0x4969474Du, 0x3E6E77DBu,
    0xAED16A4Au, 0xD9D65ADCu, 0x40DF0B66u, 0x37D83BF0u,
    0xA9BCAE53u, 0xDEBB9EC5u, 0x47B2CF7Fu, 0x30B5FFE9u,
    0xBDBDF21Cu, 0xCABAC28Au, 0x53B39330u, 0x24B4A3A6u,
    0xBAD03605u, 0xCDD70693u, 0x54DE5729u, 0x23D967BFu,
    0xB3667A2Eu, 0xC4614AB8u, 0x5D681B02u, 0x2A6F2B94u,
    0xB40BBE37u, 0xC30C8EA1u, 0x5A05DF1Bu, 0x2D02EF8Du,
};

/**
 * @brief  CRC32 计算（查表法，标准多项式 0x04C11DB7）
 */
uint32_t CRC32_Calc(const uint8_t *data, uint32_t len)
{
    uint32_t crc = 0xFFFFFFFFu;
    uint32_t i;
    for(i = 0u; i < len; i++)
    {
        crc = crc32_table[(crc ^ data[i]) & 0xFFu] ^ (crc >> 8);
    }
    return crc ^ 0xFFFFFFFFu;
}

/**
 * @brief  从 Flash 回读固件区域，计算 CRC32，与嵌入的预期值对比
 *
 * 校验范围：固件实际大小（从 Flash 中读取），不含 OTA 垃圾填充
 * 预期值来源：Flash 中 image_start + OTA_CRC32_OFFSET 处嵌入的 CRC32
 * 固件大小来源：Flash 中 image_start + OTA_FW_SIZE_OFFSET 处嵌入的 uint32_t
 *
 * @param  image_start  Image 起始地址
 * @return 0=校验通过, 1=校验失败
 */
uint8_t OTA_VerifyCRC32(uint32_t image_start)
{
    uint32_t fw_size;
    uint32_t expected;
    uint32_t addr = image_start;
    uint32_t remain;
    uint32_t crc = 0xFFFFFFFFu;
    uint8_t buf[256];
    uint32_t i;

    /* 从 Flash 读取固件大小和预期 CRC32 */
    FLASH_ROM_READ(image_start + (uint32_t)OTA_FW_SIZE_OFFSET,
                   (uint8_t *)&fw_size, 4u);
    FLASH_ROM_READ(image_start + (uint32_t)OTA_CRC32_OFFSET,
                   (uint8_t *)&expected, 4u);

    /* 调试：打印 Flash 关键位置数据 */
    {
        uint8_t hdr[16];
        FLASH_ROM_READ(image_start, hdr, 16u);
        OTA_DBG_PRINT("BYD OTA: CRC32 dbg[0]: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n",
              hdr[0], hdr[1], hdr[2], hdr[3], hdr[4], hdr[5], hdr[6], hdr[7],
              hdr[8], hdr[9], hdr[10], hdr[11], hdr[12], hdr[13], hdr[14], hdr[15]);
        FLASH_ROM_READ(image_start + 0x10u, hdr, 16u);
        OTA_DBG_PRINT("BYD OTA: CRC32 dbg[10]: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n",
              hdr[0], hdr[1], hdr[2], hdr[3], hdr[4], hdr[5], hdr[6], hdr[7],
              hdr[8], hdr[9], hdr[10], hdr[11], hdr[12], hdr[13], hdr[14], hdr[15]);
        FLASH_ROM_READ(image_start + fw_size - 16u, hdr, 16u);
        OTA_DBG_PRINT("BYD OTA: CRC32 dbg[end-16]: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n",
              hdr[0], hdr[1], hdr[2], hdr[3], hdr[4], hdr[5], hdr[6], hdr[7],
              hdr[8], hdr[9], hdr[10], hdr[11], hdr[12], hdr[13], hdr[14], hdr[15]);
        OTA_DBG_PRINT("BYD OTA: CRC32 dbg start=0x%08lX fw=%lu exp=0x%08lX\n",
              (unsigned long)image_start, (unsigned long)fw_size, (unsigned long)expected);
    }

    /* 固件大小合理性检查 */
    if(fw_size == 0u || fw_size > (uint32_t)IMAGE_SIZE)
    {
        OTA_DBG_PRINT("BYD OTA: CRC32 FAIL invalid fw_size=%lu\n",
              (unsigned long)fw_size);
        return 1u;
    }

    /* 按固件实际大小计算 CRC32，跳过 CRC/size 区域（offset 8-15，视为 0） */
    {
        uint32_t dbg_crc_at_256 = 0xFFFFFFFFu;
        uint32_t dbg_crc_at_1000 = 0xFFFFFFFFu;
        uint32_t chunk_idx = 0u;
        /* 逐位 CRC（不依赖表）用于交叉验证 */
        uint32_t crc_bitwise = 0xFFFFFFFFu;
        uint32_t bit_idx = 0u;
        remain = fw_size;
        while(remain > 0u)
        {
            uint32_t chunk = (remain > 256u) ? 256u : remain;
            FLASH_ROM_READ(addr, buf, (uint16_t)chunk);

            for(i = 0u; i < chunk; i++)
            {
                uint32_t abs_offset = addr + i - image_start;
                uint8_t val;
                if(abs_offset >= (uint32_t)OTA_FW_SIZE_OFFSET &&
                   abs_offset < (uint32_t)OTA_CRC32_OFFSET + 4u)
                {
                    val = 0u;
                }
                else
                {
                    val = buf[i];
                }
                /* 查表法 */
                crc = crc32_table[(crc ^ val) & 0xFFu] ^ (crc >> 8);
                /* 逐位法（交叉验证） */
                crc_bitwise ^= (uint32_t)val;
                {
                    uint32_t b;
                    for(b = 0u; b < 8u; b++)
                    {
                        crc_bitwise = (crc_bitwise >> 1) ^ (0xEDB88320u & (0u - (crc_bitwise & 1u)));
                    }
                }
                bit_idx++;
            }
            addr += chunk;
            remain -= chunk;
            chunk_idx++;
            if(chunk_idx == 1u) dbg_crc_at_256 = crc;
            if(chunk_idx == 4u) dbg_crc_at_1000 = crc;
        }
        crc ^= 0xFFFFFFFFu;
        crc_bitwise ^= 0xFFFFFFFFu;
        OTA_DBG_PRINT("BYD OTA: CRC32 dbg crc@256=0x%08lX crc@1000=0x%08lX\n",
              (unsigned long)(dbg_crc_at_256 ^ 0xFFFFFFFFu),
              (unsigned long)(dbg_crc_at_1000 ^ 0xFFFFFFFFu));
        OTA_DBG_PRINT("BYD OTA: CRC32 dbg table=0x%08lX bitwise=0x%08lX match=%u\n",
              (unsigned long)crc, (unsigned long)crc_bitwise,
              (unsigned)(crc == crc_bitwise));
        if(crc != crc_bitwise)
        {
            OTA_DBG_PRINT("BYD OTA: CRC32 TABLE BUG! table!=bitwise\n");
            crc = crc_bitwise; /* 用逐位法结果 */
        }
    }

    if(crc != expected)
    {
        OTA_DBG_PRINT("BYD OTA: CRC32 FAIL flash=0x%08lX expect=0x%08lX fw=%lu\n",
              (unsigned long)crc, (unsigned long)expected, (unsigned long)fw_size);
        return 1u;
    }
    return 0u;
}

/**
 * @brief  校验镜像 link_base 是否匹配目标分区
 *
 * 读取 Flash 中 image_start + OTA_MAGIC_OFFSET 处的 magic 和 link_base：
 *   magic     必须等于 OTA_MAGIC_VALUE (0x42594441)
 *   link_base 必须等于 image_start
 *
 * @param  image_start  分区起始地址 (IMAGE_A_START_ADD 或 IMAGE_B_START_ADD)
 * @return 1=匹配, 0=不匹配或 magic 错误
 */
uint8_t verify_link_base(uint32_t image_start)
{
    uint8_t buf[8];
    uint32_t magic, link_base;

    FLASH_ROM_READ(image_start + (uint32_t)OTA_MAGIC_OFFSET, buf, 8u);
    magic     = (uint32_t)buf[0] | ((uint32_t)buf[1] << 8)
              | ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 24);
    link_base = (uint32_t)buf[4] | ((uint32_t)buf[5] << 8)
              | ((uint32_t)buf[6] << 16) | ((uint32_t)buf[7] << 24);

    if(magic != (uint32_t)OTA_MAGIC_VALUE)
    {
        OTA_DBG_PRINT("  link_base: magic=0x%08lX (expected 0x%08lX)\n",
              (unsigned long)magic, (unsigned long)OTA_MAGIC_VALUE);
        return 0u;
    }
    if(link_base != image_start)
    {
        OTA_DBG_PRINT("  link_base: 0x%08lX != target 0x%08lX\n",
              (unsigned long)link_base, (unsigned long)image_start);
        return 0u;
    }
    OTA_DBG_PRINT("  link_base: OK (0x%08lX)\n", (unsigned long)link_base);
    return 1u;
}
