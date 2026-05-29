################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Profile/OTAprofile.c \
../Profile/devinfo_service.c \
../Profile/event_service.c \
../Profile/gattprofile.c \
../Profile/modegroup1_service.c \
../Profile/modestate1_service.c \
../Profile/ota_service.c 

C_DEPS += \
./Profile/OTAprofile.d \
./Profile/devinfo_service.d \
./Profile/event_service.d \
./Profile/gattprofile.d \
./Profile/modegroup1_service.d \
./Profile/modestate1_service.d \
./Profile/ota_service.d 

OBJS += \
./Profile/OTAprofile.o \
./Profile/devinfo_service.o \
./Profile/event_service.o \
./Profile/gattprofile.o \
./Profile/modegroup1_service.o \
./Profile/modestate1_service.o \
./Profile/ota_service.o 

DIR_OBJS += \
./Profile/*.o \

DIR_DEPS += \
./Profile/*.d \

DIR_EXPANDS += \
./Profile/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
Profile/%.o: ../Profile/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DBLE_BUFF_MAX_LEN=512 -DCH58xBLE_ROM=1 -DLIB_FLASH_BASE_ADDRESSS=0x00040000 -DDEBUG=1 -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/RVMSIS" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/mbedtls-3.6.6/library" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/ThirdParty/mbedtls/port" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/4_27/CH584_4_27_updata/CH584_APP_BYDLIGHT_V00_SRC/Enc" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

