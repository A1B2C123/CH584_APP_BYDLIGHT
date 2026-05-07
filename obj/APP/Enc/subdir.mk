################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../APP/Enc/aes_decrypt.c \
../APP/Enc/aes_encrypt.c \
../APP/Enc/ble_sm_alg.c \
../APP/Enc/cmac_mode.c \
../APP/Enc/ecc.c \
../APP/Enc/ecc_dh.c \
../APP/Enc/endian.c \
../APP/Enc/utils.c 

C_DEPS += \
./APP/Enc/aes_decrypt.d \
./APP/Enc/aes_encrypt.d \
./APP/Enc/ble_sm_alg.d \
./APP/Enc/cmac_mode.d \
./APP/Enc/ecc.d \
./APP/Enc/ecc_dh.d \
./APP/Enc/endian.d \
./APP/Enc/utils.d 

OBJS += \
./APP/Enc/aes_decrypt.o \
./APP/Enc/aes_encrypt.o \
./APP/Enc/ble_sm_alg.o \
./APP/Enc/cmac_mode.o \
./APP/Enc/ecc.o \
./APP/Enc/ecc_dh.o \
./APP/Enc/endian.o \
./APP/Enc/utils.o 

DIR_OBJS += \
./APP/Enc/*.o \

DIR_DEPS += \
./APP/Enc/*.d \

DIR_EXPANDS += \
./APP/Enc/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
APP/Enc/%.o: ../APP/Enc/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=1 -DBLE_BUFF_MAX_LEN=512 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00040000 -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/APP/Enc" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

