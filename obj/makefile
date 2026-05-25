################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################
-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include ThirdParty/mbedtls/mbedtls-3.6.6/library/subdir.mk
-include StdPeriphDriver/subdir.mk
-include Startup/subdir.mk
-include Profile/subdir.mk
-include LIB/subdir.mk
-include HAL/Touch_Key/subdir.mk
-include HAL/subdir.mk
-include Enc/subdir.mk
-include APP/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(S_DEPS)),)
-include $(S_DEPS)
endif
ifneq ($(strip $(S_UPPER_DEPS)),)
-include $(S_UPPER_DEPS)
endif
ifneq ($(strip $(ASM_DEPS)),)
-include $(ASM_DEPS)
endif
ifneq ($(strip $(ASM_UPPER_DEPS)),)
-include $(ASM_UPPER_DEPS)
endif
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 
SECONDARY_FLASH += \
BackupUpgrade_OTA.hex \

SECONDARY_LIST += \
BackupUpgrade_OTA.lst \

SECONDARY_SIZE += \
BackupUpgrade_OTA.siz \


# All Target
all: 
	$(MAKE) --no-print-directory main-build 
	$(MAKE) --no-print-directory post-build 

main-build: BackupUpgrade_OTA.elf secondary-outputs

post-build: 
	riscv-wch-elf-objcopy -O binary --change-addresses -0x4000 BackupUpgrade_OTA.elf BackupUpgrade_OTA.bin.tmp && dd if=/dev/zero bs=16384 count=1 of=BackupUpgrade_OTA.bin 2>/dev/null && dd if=BackupUpgrade_OTA.bin.tmp of=BackupUpgrade_OTA.bin bs=1 seek=16384 conv=notrunc 2>/dev/null && rm -f BackupUpgrade_OTA.bin.tmp

# Tool invocations
BackupUpgrade_OTA.elf: $(OBJS) $(USER_OBJS_ESCAPE)
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -T "d:\AAA_DY\my_project\BYD_LED\AAA_project_OK\4.14\4_27\CH584_4_27_updata\CH584_APP_BYDLIGHT_V00_SRC\Ld\Link.ld" -nostartfiles -Xlinker --gc-sections -L"d:\AAA_DY\my_project\BYD_LED\AAA_project_OK\4.14\4_27\CH584_4_27_updata\CH584_APP_BYDLIGHT_V00_SRC" -L"d:\AAA_DY\my_project\BYD_LED\AAA_project_OK\4.14\4_27\CH584_4_27_updata\CH584_APP_BYDLIGHT_V00_SRC\LIB" -L"d:\AAA_DY\my_project\BYD_LED\AAA_project_OK\4.14\4_27\CH584_4_27_updata\CH584_APP_BYDLIGHT_V00_SRC\StdPeriphDriver" -Xlinker --print-memory-usage -Wl,-Map,"BackupUpgrade_OTA.map" --specs=nano.specs --specs=nosys.specs -o "BackupUpgrade_OTA.elf" $(OBJS) $(LIBS)
BackupUpgrade_OTA.hex: BackupUpgrade_OTA.elf
	@	riscv-wch-elf-objcopy -O ihex "BackupUpgrade_OTA.elf" "BackupUpgrade_OTA.hex"
BackupUpgrade_OTA.lst: BackupUpgrade_OTA.elf
	@	riscv-wch-elf-objdump --source --all-headers --demangle -M xw --line-numbers --wide "BackupUpgrade_OTA.elf" > "BackupUpgrade_OTA.lst"
BackupUpgrade_OTA.siz: BackupUpgrade_OTA.elf
	riscv-wch-elf-size --format=berkeley "BackupUpgrade_OTA.elf"

# Other Targets
clean:
	-$(RM) $(DIR_OBJS) $(SECONDARY_FLASH)$(SECONDARY_LIST)$(SECONDARY_SIZE) BackupUpgrade_OTA.elf
	-$(RM) $(DIR_EXPANDS) $(CALLGRAPH_DOT)
	-$(RM) $(DIR_DEPS)
secondary-outputs: $(SECONDARY_FLASH) $(SECONDARY_LIST) $(SECONDARY_SIZE)

.PHONY: all clean dependents

-include ../makefile.targets