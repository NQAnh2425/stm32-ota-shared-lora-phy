################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Common/Utilities/logger/uart_log.c 

OBJS += \
./Common/Utilities/logger/uart_log.o 

C_DEPS += \
./Common/Utilities/logger/uart_log.d 


# Each subdirectory must supply rules for building sources it contributes
Common/Utilities/logger/%.o Common/Utilities/logger/%.su Common/Utilities/logger/%.cyclo: ../Common/Utilities/logger/%.c Common/Utilities/logger/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Common-2f-Utilities-2f-logger

clean-Common-2f-Utilities-2f-logger:
	-$(RM) ./Common/Utilities/logger/uart_log.cyclo ./Common/Utilities/logger/uart_log.d ./Common/Utilities/logger/uart_log.o ./Common/Utilities/logger/uart_log.su

.PHONY: clean-Common-2f-Utilities-2f-logger

