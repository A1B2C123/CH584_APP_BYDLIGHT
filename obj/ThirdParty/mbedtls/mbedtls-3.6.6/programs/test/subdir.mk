################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/benchmark.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/dlopen.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/query_config.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/selftest.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/udp_proxy.c 

C_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/benchmark.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/dlopen.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/query_config.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/selftest.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/udp_proxy.d 

OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/benchmark.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/dlopen.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/query_config.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/selftest.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/udp_proxy.o 

DIR_OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/*.o \

DIR_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/*.d \

DIR_EXPANDS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/%.o: ../ThirdParty/mbedtls/mbedtls-3.6.6/programs/test/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=0 -DBLE_BUFF_MAX_LEN=251 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00054000 -DMBEDTLS_ALLOW_PRIVATE_ACCESS -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

