################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../sdk_ch584f/src/Main.c 

C_DEPS += \
./sdk_ch584f/src/Main.d 

OBJS += \
./sdk_ch584f/src/Main.o 

DIR_OBJS += \
./sdk_ch584f/src/*.o \

DIR_DEPS += \
./sdk_ch584f/src/*.d \

DIR_EXPANDS += \
./sdk_ch584f/src/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
sdk_ch584f/src/%.o: ../sdk_ch584f/src/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=0 -DBLE_BUFF_MAX_LEN=251 -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/RVMSIS" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

