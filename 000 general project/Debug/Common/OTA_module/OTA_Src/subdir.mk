################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Common/OTA_module/OTA_Src/ota_common.c 

OBJS += \
./Common/OTA_module/OTA_Src/ota_common.o 

C_DEPS += \
./Common/OTA_module/OTA_Src/ota_common.d 


# Each subdirectory must supply rules for building sources it contributes
Common/OTA_module/OTA_Src/%.o Common/OTA_module/OTA_Src/%.su Common/OTA_module/OTA_Src/%.cyclo: ../Common/OTA_module/OTA_Src/%.c Common/OTA_module/OTA_Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Common-2f-OTA_module-2f-OTA_Src

clean-Common-2f-OTA_module-2f-OTA_Src:
	-$(RM) ./Common/OTA_module/OTA_Src/ota_common.cyclo ./Common/OTA_module/OTA_Src/ota_common.d ./Common/OTA_module/OTA_Src/ota_common.o ./Common/OTA_module/OTA_Src/ota_common.su

.PHONY: clean-Common-2f-OTA_module-2f-OTA_Src

