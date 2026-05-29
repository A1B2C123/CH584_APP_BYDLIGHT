################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Enc/aes_decrypt.c \
../Enc/aes_encrypt.c \
../Enc/ble_sm_alg.c \
../Enc/cmac_mode.c \
../Enc/ecc.c \
../Enc/ecc_dh.c \
../Enc/ecc_dsa.c \
../Enc/endian.c \
../Enc/hmac.c \
../Enc/sha256.c \
../Enc/utils.c 

C_DEPS += \
./Enc/aes_decrypt.d \
./Enc/aes_encrypt.d \
./Enc/ble_sm_alg.d \
./Enc/cmac_mode.d \
./Enc/ecc.d \
./Enc/ecc_dh.d \
./Enc/ecc_dsa.d \
./Enc/endian.d \
./Enc/hmac.d \
./Enc/sha256.d \
./Enc/utils.d 

OBJS += \
./Enc/aes_decrypt.o \
./Enc/aes_encrypt.o \
./Enc/ble_sm_alg.o \
./Enc/cmac_mode.o \
./Enc/ecc.o \
./Enc/ecc_dh.o \
./Enc/ecc_dsa.o \
./Enc/endian.o \
./Enc/hmac.o \
./Enc/sha256.o \
./Enc/utils.o 

DIR_OBJS += \
./Enc/*.o \

DIR_DEPS += \
./Enc/*.d \

DIR_EXPANDS += \
./Enc/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
Enc/%.o: ../Enc/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DBLE_BUFF_MAX_LEN=512 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00040000 -DDEBUG=1 -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Enc" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

