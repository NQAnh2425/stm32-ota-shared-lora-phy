################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../LoRa_PHY/Src/lora_phy_api.c 

OBJS += \
./LoRa_PHY/Src/lora_phy_api.o 

C_DEPS += \
./LoRa_PHY/Src/lora_phy_api.d 


# Each subdirectory must supply rules for building sources it contributes
LoRa_PHY/Src/%.o LoRa_PHY/Src/%.su LoRa_PHY/Src/%.cyclo: ../LoRa_PHY/Src/%.c LoRa_PHY/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DSTM32 -DSTM32F1 -DSTM32F103C8Tx -DSTM32F103xB -c -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Config" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Core" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/LoRa_PHY/Peripherals/Inc" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/LoRa_PHY/Inc" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/CMSIS" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Core/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-LoRa_PHY-2f-Src

clean-LoRa_PHY-2f-Src:
	-$(RM) ./LoRa_PHY/Src/lora_phy_api.cyclo ./LoRa_PHY/Src/lora_phy_api.d ./LoRa_PHY/Src/lora_phy_api.o ./LoRa_PHY/Src/lora_phy_api.su

.PHONY: clean-LoRa_PHY-2f-Src

