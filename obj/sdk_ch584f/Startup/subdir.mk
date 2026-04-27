################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
S_UPPER_SRCS += \
../sdk_ch584f/Startup/startup_CH585.S 

S_UPPER_DEPS += \
./sdk_ch584f/Startup/startup_CH585.d 

OBJS += \
./sdk_ch584f/Startup/startup_CH585.o 

DIR_OBJS += \
./sdk_ch584f/Startup/*.o \

DIR_DEPS += \
./sdk_ch584f/Startup/*.d \

DIR_EXPANDS += \
./sdk_ch584f/Startup/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
sdk_ch584f/Startup/%.o: ../sdk_ch584f/Startup/%.S
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -x assembler-with-cpp -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

