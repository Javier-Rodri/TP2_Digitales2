################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../source/MEF_acelerometro.c \
../source/SD2_I2C.c \
../source/SD2_board.c \
../source/font5x7.c \
../source/key.c \
../source/main.c \
../source/mma8451.c \
../source/mtb.c \
../source/oled.c \
../source/power_management.c \
../source/semihost_hardfault.c 

C_DEPS += \
./source/MEF_acelerometro.d \
./source/SD2_I2C.d \
./source/SD2_board.d \
./source/font5x7.d \
./source/key.d \
./source/main.d \
./source/mma8451.d \
./source/mtb.d \
./source/oled.d \
./source/power_management.d \
./source/semihost_hardfault.d 

OBJS += \
./source/MEF_acelerometro.o \
./source/SD2_I2C.o \
./source/SD2_board.o \
./source/font5x7.o \
./source/key.o \
./source/main.o \
./source/mma8451.o \
./source/mtb.o \
./source/oled.o \
./source/power_management.o \
./source/semihost_hardfault.o 


# Each subdirectory must supply rules for building sources it contributes
source/%.o: ../source/%.c source/subdir.mk
	@echo 'Building file: $<'
	@echo 'Invoking: MCU C Compiler'
	arm-none-eabi-gcc -D__REDLIB__ -DCPU_MKL46Z256VLL4 -DCPU_MKL46Z256VLL4_cm0plus -DFSL_RTOS_BM -DSDK_OS_BAREMETAL -DSDK_DEBUGCONSOLE=0 -DCR_INTEGER_PRINTF -DPRINTF_FLOAT_ENABLE=0 -D__MCUXPRESSO -D__USE_CMSIS -DDEBUG -I"C:\nxp\default_workspace\SD2_TP2_v2.0\board" -I"C:\nxp\default_workspace\SD2_TP2_v2.0\source" -I"C:\nxp\default_workspace\SD2_TP2_v2.0" -I"C:\nxp\default_workspace\SD2_TP2_v2.0\drivers" -I"C:\nxp\default_workspace\SD2_TP2_v2.0\utilities" -I"C:\nxp\default_workspace\SD2_TP2_v2.0\startup" -I"C:\nxp\default_workspace\SD2_TP2_v2.0\CMSIS" -O0 -fno-common -g3 -Wall -c -ffunction-sections -fdata-sections -ffreestanding -fno-builtin -fmerge-constants -fmacro-prefix-map="$(<D)/"= -mcpu=cortex-m0plus -mthumb -D__REDLIB__ -fstack-usage -specs=redlib.specs -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.o)" -MT"$(@:%.o=%.d)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


clean: clean-source

clean-source:
	-$(RM) ./source/MEF_acelerometro.d ./source/MEF_acelerometro.o ./source/SD2_I2C.d ./source/SD2_I2C.o ./source/SD2_board.d ./source/SD2_board.o ./source/font5x7.d ./source/font5x7.o ./source/key.d ./source/key.o ./source/main.d ./source/main.o ./source/mma8451.d ./source/mma8451.o ./source/mtb.d ./source/mtb.o ./source/oled.d ./source/oled.o ./source/power_management.d ./source/power_management.o ./source/semihost_hardfault.d ./source/semihost_hardfault.o

.PHONY: clean-source

