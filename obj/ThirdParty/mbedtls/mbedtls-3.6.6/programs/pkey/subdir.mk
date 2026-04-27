################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_client.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_genprime.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_server.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/ecdh_curve25519.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/ecdsa.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/gen_key.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/key_app.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/key_app_writer.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/mpi_demo.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_decrypt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_encrypt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_sign.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_verify.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_decrypt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_encrypt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_genkey.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_sign.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_sign_pss.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_verify.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_verify_pss.c 

C_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_client.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_genprime.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_server.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/ecdh_curve25519.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/ecdsa.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/gen_key.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/key_app.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/key_app_writer.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/mpi_demo.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_decrypt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_encrypt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_sign.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_verify.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_decrypt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_encrypt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_genkey.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_sign.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_sign_pss.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_verify.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_verify_pss.d 

OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_client.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_genprime.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/dh_server.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/ecdh_curve25519.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/ecdsa.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/gen_key.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/key_app.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/key_app_writer.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/mpi_demo.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_decrypt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_encrypt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_sign.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/pk_verify.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_decrypt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_encrypt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_genkey.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_sign.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_sign_pss.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_verify.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/rsa_verify_pss.o 

DIR_OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/*.o \

DIR_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/*.d \

DIR_EXPANDS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/%.o: ../ThirdParty/mbedtls/mbedtls-3.6.6/programs/pkey/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=0 -DBLE_BUFF_MAX_LEN=251 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00054000 -DMBEDTLS_ALLOW_PRIVATE_ACCESS -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

