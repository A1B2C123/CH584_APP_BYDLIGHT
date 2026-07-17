#!/bin/bash
# build_AB.sh — 双构建脚本，产出 APP_A + APP_B 全套产物
#
# 流程：
#   A: objcopy → APP_A.bin.tmp → patch_crc32 → APP_A.hex → APP_A.bin
#   B: link → objcopy → APP_B.bin.tmp → patch_crc32 → APP_B.hex → APP_B.bin
#
# 产物（A/B 各 3 个，内容一致）：
#   .bin.tmp = 已 patch 裸镜像（手工烧录 / IAP 校验）
#   .hex     = 从 bin.tmp 导出（WCH-LinkE 烧录）
#   .bin     = 16KB 零 + bin.tmp（OTA 传输 / stream-skip）

set -e
cd "$(dirname "$0")"

PROJ_ROOT=".."
LINK_B="$PROJ_ROOT/Ld/Link_B.ld"
LIBS="-lISP585 -lm"
LIB_DIRS="-L$PROJ_ROOT -L$PROJ_ROOT/LIB -L$PROJ_ROOT/StdPeriphDriver"
ARCH_FLAGS="-march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore"
COMMON_FLAGS="-fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -nostartfiles -Xlinker --gc-sections --specs=nano.specs --specs=nosys.specs"

OBJS=$(find . -name "*.o" -not -name "BackupUpgrade_OTA*.o" | sort)

# === APP_A ===
echo "=== A: objcopy ==="
riscv-wch-elf-objcopy -O binary --change-addresses -0x4000 BackupUpgrade_OTA.elf APP_A.bin.tmp

echo "=== A: patch bare image (link-base=0x4000) ==="
python "$PROJ_ROOT/tools/patch_crc32.py" APP_A.bin.tmp --link-base 0x4000

echo "=== A: generate hex from patched bin ==="
riscv-wch-elf-objcopy -I binary -O ihex --change-addresses 0x4000 APP_A.bin.tmp APP_A.hex

echo "=== A: generate OTA image ==="
python "$PROJ_ROOT/tools/make_ota_image.py" APP_A.bin.tmp APP_A.bin --prefix-size 0x4000

# === APP_B ===
echo "=== B: link with Link_B.ld ==="
riscv-wch-elf-gcc $ARCH_FLAGS $COMMON_FLAGS \
    -T "$LINK_B" $LIB_DIRS \
    -Xlinker --print-memory-usage \
    -Wl,-Map,"BackupUpgrade_OTA_B.map" \
    -o "BackupUpgrade_OTA_B.elf" $OBJS $LIBS

echo "=== B: objcopy ==="
riscv-wch-elf-objcopy -O binary --change-addresses -0x22000 BackupUpgrade_OTA_B.elf APP_B.bin.tmp

echo "=== B: patch bare image (link-base=0x22000) ==="
python "$PROJ_ROOT/tools/patch_crc32.py" APP_B.bin.tmp --link-base 0x22000

echo "=== B: generate hex from patched bin ==="
riscv-wch-elf-objcopy -I binary -O ihex --change-addresses 0x22000 APP_B.bin.tmp APP_B.hex

echo "=== B: generate OTA image ==="
python "$PROJ_ROOT/tools/make_ota_image.py" APP_B.bin.tmp APP_B.bin --prefix-size 0x4000

echo ""
echo "=== Done ==="
echo "  A: APP_A.bin.tmp / APP_A.hex / APP_A.bin"
echo "  B: APP_B.bin.tmp / APP_B.hex / APP_B.bin"
