################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Common/Components/lora/Src/lora.c 

OBJS += \
./Common/Components/lora/Src/lora.o 

C_DEPS += \
./Common/Components/lora/Src/lora.d 


# Each subdirectory must supply rules for building sources it contributes
Common/Components/lora/Src/%.o Common/Components/lora/Src/%.su Common/Components/lora/Src/%.cyclo: ../Common/Components/lora/Src/%.c Common/Components/lora/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Common-2f-Components-2f-lora-2f-Src

clean-Common-2f-Components-2f-lora-2f-Src:
	-$(RM) ./Common/Components/lora/Src/lora.cyclo ./Common/Components/lora/Src/lora.d ./Common/Components/lora/Src/lora.o ./Common/Components/lora/Src/lora.su

.PHONY: clean-Common-2f-Components-2f-lora-2f-Src

