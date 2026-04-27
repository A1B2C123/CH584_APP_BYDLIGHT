################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_main.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_aead_encrypt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_aead_encrypt_decrypt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_asymmetric_encrypt_decrypt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_cipher_encrypt_decrypt.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hash.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hash_compute.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hkdf.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_key_agreement.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_mac.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_random.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_sign_verify.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/client.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/psa_ff_client.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/psa_ff_server.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/server.c 

C_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_main.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_aead_encrypt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_aead_encrypt_decrypt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_asymmetric_encrypt_decrypt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_cipher_encrypt_decrypt.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hash.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hash_compute.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hkdf.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_key_agreement.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_mac.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_random.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_sign_verify.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/client.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/psa_ff_client.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/psa_ff_server.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/server.d 

OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_main.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_aead_encrypt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_aead_encrypt_decrypt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_asymmetric_encrypt_decrypt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_cipher_encrypt_decrypt.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hash.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hash_compute.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_hkdf.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_key_agreement.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_mac.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_random.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/aut_psa_sign_verify.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/client.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/psa_ff_client.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/psa_ff_server.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/server.o 

DIR_OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/*.o \

DIR_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/*.d \

DIR_EXPANDS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/%.o: ../ThirdParty/mbedtls/mbedtls-3.6.6/framework/psasim/src/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=0 -DBLE_BUFF_MAX_LEN=251 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00054000 -DMBEDTLS_ALLOW_PRIVATE_ACCESS -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

