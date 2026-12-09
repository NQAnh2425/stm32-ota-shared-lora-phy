################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
C:/Users/Admin/Documents/GitHub/DATN/000\ general\ project/Common/OTA_module/OTA_Src/boot/boot_ota.c 

OBJS += \
./OTA_Src/boot/boot_ota.o 

C_DEPS += \
./OTA_Src/boot/boot_ota.d 


# Each subdirectory must supply rules for building sources it contributes
OTA_Src/boot/boot_ota.o: C:/Users/Admin/Documents/GitHub/DATN/000\ general\ project/Common/OTA_module/OTA_Src/boot/boot_ota.c OTA_Src/boot/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -I"C:/Users/Admin/Documents/GitHub/DATN/000 general project/Common/Components/lora/Inc" -I"C:/Users/Admin/Documents/GitHub/DATN/000 general project/Common/OTA_module/Inc" -I"C:/Users/Admin/Documents/GitHub/DATN/000 general project/Common/OTA_module/Inc/app" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-OTA_Src-2f-boot

clean-OTA_Src-2f-boot:
	-$(RM) ./OTA_Src/boot/boot_ota.cyclo ./OTA_Src/boot/boot_ota.d ./OTA_Src/boot/boot_ota.o ./OTA_Src/boot/boot_ota.su

.PHONY: clean-OTA_Src-2f-boot

