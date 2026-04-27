################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/common.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_client.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_dtlsclient.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_dtlsserver.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_pkcs7.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_privkey.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_pubkey.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_server.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509crl.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509crt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509csr.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/onefile.c 

C_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/common.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_client.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_dtlsclient.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_dtlsserver.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_pkcs7.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_privkey.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_pubkey.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_server.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509crl.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509crt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509csr.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/onefile.d 

OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/common.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_client.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_dtlsclient.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_dtlsserver.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_pkcs7.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_privkey.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_pubkey.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_server.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509crl.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509crt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/fuzz_x509csr.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/onefile.o 

DIR_OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/*.o \

DIR_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/*.d \

DIR_EXPANDS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/%.o: ../ThirdParty/mbedtls/mbedtls-3.6.6/programs/fuzz/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=0 -DBLE_BUFF_MAX_LEN=251 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00054000 -DMBEDTLS_ALLOW_PRIVATE_ACCESS -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

