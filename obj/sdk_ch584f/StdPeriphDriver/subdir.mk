################################################################################
# MRS Version: 2.4.0
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../sdk_ch584f/StdPeriphDriver/CH58x_adc.c \
../sdk_ch584f/StdPeriphDriver/CH58x_clk.c \
../sdk_ch584f/StdPeriphDriver/CH58x_flash.c \
../sdk_ch584f/StdPeriphDriver/CH58x_gpio.c \
../sdk_ch584f/StdPeriphDriver/CH58x_i2c.c \
../sdk_ch584f/StdPeriphDriver/CH58x_lcd.c \
../sdk_ch584f/StdPeriphDriver/CH58x_pwm.c \
../sdk_ch584f/StdPeriphDriver/CH58x_pwr.c \
../sdk_ch584f/StdPeriphDriver/CH58x_spi0.c \
../sdk_ch584f/StdPeriphDriver/CH58x_spi1.c \
../sdk_ch584f/StdPeriphDriver/CH58x_sys.c \
../sdk_ch584f/StdPeriphDriver/CH58x_timer0.c \
../sdk_ch584f/StdPeriphDriver/CH58x_timer1.c \
../sdk_ch584f/StdPeriphDriver/CH58x_timer2.c \
../sdk_ch584f/StdPeriphDriver/CH58x_timer3.c \
../sdk_ch584f/StdPeriphDriver/CH58x_uart0.c \
../sdk_ch584f/StdPeriphDriver/CH58x_uart1.c \
../sdk_ch584f/StdPeriphDriver/CH58x_uart2.c \
../sdk_ch584f/StdPeriphDriver/CH58x_uart3.c \
../sdk_ch584f/StdPeriphDriver/CH58x_usbdev.c \
../sdk_ch584f/StdPeriphDriver/CH58x_usbhostBase.c \
../sdk_ch584f/StdPeriphDriver/CH58x_usbhostClass.c 

C_DEPS += \
./sdk_ch584f/StdPeriphDriver/CH58x_adc.d \
./sdk_ch584f/StdPeriphDriver/CH58x_clk.d \
./sdk_ch584f/StdPeriphDriver/CH58x_flash.d \
./sdk_ch584f/StdPeriphDriver/CH58x_gpio.d \
./sdk_ch584f/StdPeriphDriver/CH58x_i2c.d \
./sdk_ch584f/StdPeriphDriver/CH58x_lcd.d \
./sdk_ch584f/StdPeriphDriver/CH58x_pwm.d \
./sdk_ch584f/StdPeriphDriver/CH58x_pwr.d \
./sdk_ch584f/StdPeriphDriver/CH58x_spi0.d \
./sdk_ch584f/StdPeriphDriver/CH58x_spi1.d \
./sdk_ch584f/StdPeriphDriver/CH58x_sys.d \
./sdk_ch584f/StdPeriphDriver/CH58x_timer0.d \
./sdk_ch584f/StdPeriphDriver/CH58x_timer1.d \
./sdk_ch584f/StdPeriphDriver/CH58x_timer2.d \
./sdk_ch584f/StdPeriphDriver/CH58x_timer3.d \
./sdk_ch584f/StdPeriphDriver/CH58x_uart0.d \
./sdk_ch584f/StdPeriphDriver/CH58x_uart1.d \
./sdk_ch584f/StdPeriphDriver/CH58x_uart2.d \
./sdk_ch584f/StdPeriphDriver/CH58x_uart3.d \
./sdk_ch584f/StdPeriphDriver/CH58x_usbdev.d \
./sdk_ch584f/StdPeriphDriver/CH58x_usbhostBase.d \
./sdk_ch584f/StdPeriphDriver/CH58x_usbhostClass.d 

OBJS += \
./sdk_ch584f/StdPeriphDriver/CH58x_adc.o \
./sdk_ch584f/StdPeriphDriver/CH58x_clk.o \
./sdk_ch584f/StdPeriphDriver/CH58x_flash.o \
./sdk_ch584f/StdPeriphDriver/CH58x_gpio.o \
./sdk_ch584f/StdPeriphDriver/CH58x_i2c.o \
./sdk_ch584f/StdPeriphDriver/CH58x_lcd.o \
./sdk_ch584f/StdPeriphDriver/CH58x_pwm.o \
./sdk_ch584f/StdPeriphDriver/CH58x_pwr.o \
./sdk_ch584f/StdPeriphDriver/CH58x_spi0.o \
./sdk_ch584f/StdPeriphDriver/CH58x_spi1.o \
./sdk_ch584f/StdPeriphDriver/CH58x_sys.o \
./sdk_ch584f/StdPeriphDriver/CH58x_timer0.o \
./sdk_ch584f/StdPeriphDriver/CH58x_timer1.o \
./sdk_ch584f/StdPeriphDriver/CH58x_timer2.o \
./sdk_ch584f/StdPeriphDriver/CH58x_timer3.o \
./sdk_ch584f/StdPeriphDriver/CH58x_uart0.o \
./sdk_ch584f/StdPeriphDriver/CH58x_uart1.o \
./sdk_ch584f/StdPeriphDriver/CH58x_uart2.o \
./sdk_ch584f/StdPeriphDriver/CH58x_uart3.o \
./sdk_ch584f/StdPeriphDriver/CH58x_usbdev.o \
./sdk_ch584f/StdPeriphDriver/CH58x_usbhostBase.o \
./sdk_ch584f/StdPeriphDriver/CH58x_usbhostClass.o 

DIR_OBJS += \
./sdk_ch584f/StdPeriphDriver/*.o \

DIR_DEPS += \
./sdk_ch584f/StdPeriphDriver/*.d \

DIR_EXPANDS += \
./sdk_ch584f/StdPeriphDriver/*.253r.expand \


# Each subdirectory must supply rules for building sources it contributes
sdk_ch584f/StdPeriphDriver/%.o: ../sdk_ch584f/StdPeriphDriver/%.c
	@	riscv-wch-elf-gcc -march=rv32imc_zba_zbb_zbc_zbs_xw -mabi=ilp32 -mcmodel=medany -msmall-data-limit=8 -mno-save-restore -fmax-errors=20 -Os -fmessage-length=0 -fsigned-char -ffunction-sections -fdata-sections -fno-common --param=highcode-gen-section-name=1 -g -DDEBUG=0 -DBLE_BUFF_MAX_LEN=251 -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/Startup" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/APP/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/Profile/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/StdPeriphDriver/inc" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/HAL/include" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/Ld" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/LIB" -I"d:/AAA_DY/my_project/BYD_LED/AAA_project_OK/4.14/PORT_CH584/RVMSIS" -std=gnu99 -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@)" -c -o "$@" "$<"

