#!/bin/bash
# build_B.sh — 用 Link_B.ld 编译 B 分区镜像
# 用法: cd obj && bash build_B.sh
# 前提: 先在 MRS 中正常 Build（Ctrl+B），确保 .o 文件和 APP_A.bin 已生成

set -e

cd "$(dirname "$0")"

PROJ_ROOT=".."
ELF_B="BackupUpgrade_OTA_B.elf"
MAP_B="BackupUpgrade_OTA_B.map"
BIN_TMP="APP_B.bin.tmp"
BIN_OTA="APP_B.bin"
LINK_B="$PROJ_ROOT/Ld/Link_B.ld"

# 检查 .o 文件
if [ ! -f "APP/peripheral.o" ]; then
    echo "错误: 找不到 .o 文件，请先在 MRS 中 Build（Ctrl+B）"
    exit 1
fi

# 收集所有 .o 文件（与 MRS Makefile 一致）
OBJS=$(find . -name "*.o" -not -name "BackupUpgrade_OTA*.o" | sort)

echo "=== Step 1: Link B (Link_B.ld, FLASH=0x22000) ==="
riscv-wch-elf-gcc \
    -march=rv32imc_zba_zbb_zbc_zbs_xw \
    -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore \
    -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char \
    -ffunction-sections -fdata-sections -fno-common \
    --param=highcode-gen-section-name=1 -g \
    -T "$LINK_B" \
    -nostartfiles -Xlinker --gc-sections \
    -L"$PROJ_ROOT" -L"$PROJ_ROOT/LIB" -L"$PROJ_ROOT/StdPeriphDriver" \
    -Xlinker --print-memory-usage \
    -Wl,-Map,"$MAP_B" \
    --specs=nano.specs --specs=nosys.specs \
    -o "$ELF_B" $OBJS -lISP585 -lm

echo "=== Step 2: objcopy (offset -0x22000) ==="
riscv-wch-elf-objcopy -O binary --change-addresses -0x22000 "$ELF_B" "$BIN_TMP"

echo "=== Step 3: Patch raw header/CRC32 ==="
python "$PROJ_ROOT/tools/patch_crc32.py" "$BIN_TMP" --link-base 0x22000

echo "=== Step 4: Generate OTA image ==="
python "$PROJ_ROOT/tools/make_ota_image.py" "$BIN_TMP" "$BIN_OTA" --prefix-size 0x4000

echo ""
echo "=== Done ==="
echo "  裸镜像: $BIN_TMP (烧到 0x22000)"
echo "  OTA镜像: $BIN_OTA"
echo ""
FIRST_BYTE=$(xxd -l 1 -p "$BIN_TMP")
echo "  验证: 首字节=$FIRST_BYTE (应为 6f)"
