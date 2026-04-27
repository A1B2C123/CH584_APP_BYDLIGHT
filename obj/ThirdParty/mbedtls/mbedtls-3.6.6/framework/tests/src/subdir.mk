################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/asn1_helpers.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/bignum_codepath_check.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/bignum_helpers.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/fake_external_rng_for_test.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/fork_helpers.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/helpers.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/pk_helpers.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_crypto_helpers.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_crypto_stubs.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_exercise_key.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_memory_poisoning_wrappers.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/random.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/test_memory.c \
../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/threading_helpers.c 

C_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/asn1_helpers.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/bignum_codepath_check.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/bignum_helpers.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/fake_external_rng_for_test.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/fork_helpers.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/helpers.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/pk_helpers.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_crypto_helpers.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_crypto_stubs.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_exercise_key.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_memory_poisoning_wrappers.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/random.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/test_memory.d \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/threading_helpers.d 

OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/asn1_helpers.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/bignum_codepath_check.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/bignum_helpers.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/fake_external_rng_for_test.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/fork_helpers.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/helpers.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/pk_helpers.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_crypto_helpers.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_crypto_stubs.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_exercise_key.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/psa_memory_poisoning_wrappers.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/random.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/test_memory.o \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/threading_helpers.o 

DIR_OBJS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/*.o \

DIR_DEPS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/*.d \

DIR_EXPANDS += \
./ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/%.o: ../ThirdParty/mbedtls/mbedtls-3.6.6/framework/tests/src/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=0 -DBLE_BUFF_MAX_LEN=251 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00054000 -DMBEDTLS_ALLOW_PRIVATE_ACCESS -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/CH584/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

