################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../OTA_module/Src/app_ota.c \
../OTA_module/Src/boot_ota.c \
../OTA_module/Src/ota_common.c 

OBJS += \
./OTA_module/Src/app_ota.o \
./OTA_module/Src/boot_ota.o \
./OTA_module/Src/ota_common.o 

C_DEPS += \
./OTA_module/Src/app_ota.d \
./OTA_module/Src/boot_ota.d \
./OTA_module/Src/ota_common.d 


# Each subdirectory must supply rules for building sources it contributes
OTA_module/Src/%.o OTA_module/Src/%.su OTA_module/Src/%.cyclo: ../OTA_module/Src/%.c OTA_module/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32F103xB -c -I../Core/Inc -I"C:/Users/Admin/Documents/GitHub/DATN/000 bootloader/OTA_module/Inc" -I../Drivers/STM32F1xx_HAL_Driver/Inc/Legacy -I../Drivers/STM32F1xx_HAL_Driver/Inc -I../Drivers/CMSIS/Device/ST/STM32F1xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-OTA_module-2f-Src

clean-OTA_module-2f-Src:
	-$(RM) ./OTA_module/Src/app_ota.cyclo ./OTA_module/Src/app_ota.d ./OTA_module/Src/app_ota.o ./OTA_module/Src/app_ota.su ./OTA_module/Src/boot_ota.cyclo ./OTA_module/Src/boot_ota.d ./OTA_module/Src/boot_ota.o ./OTA_module/Src/boot_ota.su ./OTA_module/Src/ota_common.cyclo ./OTA_module/Src/ota_common.d ./OTA_module/Src/ota_common.o ./OTA_module/Src/ota_common.su

.PHONY: clean-OTA_module-2f-Src

