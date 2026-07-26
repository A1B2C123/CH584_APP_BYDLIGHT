################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../APP/access.c \
../APP/byd_ota.c \
../APP/main.c \
../APP/mode_control.c \
../APP/ota_crc.c \
../APP/peripheral.c \
../APP/sn_store.c \
../APP/touch_crypto.c \
../APP/touch_proto.c \
../APP/touch_security_proto.c \
../APP/touch_utils.c \
../APP/dut_mode.c \
../APP/RF_dtm.c \
../APP/RingMem.c 

C_DEPS += \
./APP/access.d \
./APP/byd_ota.d \
./APP/main.d \
./APP/mode_control.d \
./APP/ota_crc.d \
./APP/peripheral.d \
./APP/sn_store.d \
./APP/touch_crypto.d \
./APP/touch_proto.d \
./APP/touch_security_proto.d \
./APP/touch_utils.d \
./APP/dut_mode.d \
./APP/RF_dtm.d \
./APP/RingMem.d 

OBJS += \
./APP/access.o \
./APP/byd_ota.o \
./APP/main.o \
./APP/mode_control.o \
./APP/ota_crc.o \
./APP/peripheral.o \
./APP/sn_store.o \
./APP/touch_crypto.o \
./APP/touch_proto.o \
./APP/touch_security_proto.o \
./APP/touch_utils.o \
./APP/dut_mode.o \
./APP/RF_dtm.o \
./APP/RingMem.o 

DIR_OBJS += \
./APP/*.o \

DIR_DEPS += \
./APP/*.d \

DIR_EXPANDS += \
./APP/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
APP/%.o: ../APP/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DBLE_BUFF_MAX_LEN=512 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00040000 -DDEBUG=1 -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Enc" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

