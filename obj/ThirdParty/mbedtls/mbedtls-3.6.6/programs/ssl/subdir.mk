################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/dtls_client.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/dtls_server.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/mini_client.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_client1.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_client2.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_context_info.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_fork_server.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_mail_client.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_pthread_server.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_server.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_server2.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_test_common_source.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_test_lib.c 

C_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/dtls_client.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/dtls_server.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/mini_client.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_client1.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_client2.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_context_info.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_fork_server.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_mail_client.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_pthread_server.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_server.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_server2.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_test_common_source.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_test_lib.d 

OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/dtls_client.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/dtls_server.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/mini_client.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_client1.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_client2.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_context_info.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_fork_server.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_mail_client.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_pthread_server.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_server.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_server2.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_test_common_source.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/ssl_test_lib.o 

DIR_OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/*.o \

DIR_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/*.d \

DIR_EXPANDS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/%.o: ../ThirdParty/mbedtls/mbedtls-3.6.6/programs/ssl/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=0 -DBLE_BUFF_MAX_LEN=251 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00054000 -DMBEDTLS_ALLOW_PRIVATE_ACCESS -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

