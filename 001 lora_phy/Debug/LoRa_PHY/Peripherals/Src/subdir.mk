################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../LoRa_PHY/Peripherals/Src/gpio.c \
../LoRa_PHY/Peripherals/Src/rcc.c \
../LoRa_PHY/Peripherals/Src/spi.c \
../LoRa_PHY/Peripherals/Src/tim.c 

OBJS += \
./LoRa_PHY/Peripherals/Src/gpio.o \
./LoRa_PHY/Peripherals/Src/rcc.o \
./LoRa_PHY/Peripherals/Src/spi.o \
./LoRa_PHY/Peripherals/Src/tim.o 

C_DEPS += \
./LoRa_PHY/Peripherals/Src/gpio.d \
./LoRa_PHY/Peripherals/Src/rcc.d \
./LoRa_PHY/Peripherals/Src/spi.d \
./LoRa_PHY/Peripherals/Src/tim.d 


# Each subdirectory must supply rules for building sources it contributes
LoRa_PHY/Peripherals/Src/%.o LoRa_PHY/Peripherals/Src/%.su LoRa_PHY/Peripherals/Src/%.cyclo: ../LoRa_PHY/Peripherals/Src/%.c LoRa_PHY/Peripherals/Src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DSTM32 -DSTM32F1 -DSTM32F103C8Tx -DSTM32F103xB -c -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Config" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Core" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/LoRa_PHY/Peripherals/Inc" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/LoRa_PHY/Inc" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/CMSIS" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Core/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-LoRa_PHY-2f-Peripherals-2f-Src

clean-LoRa_PHY-2f-Peripherals-2f-Src:
	-$(RM) ./LoRa_PHY/Peripherals/Src/gpio.cyclo ./LoRa_PHY/Peripherals/Src/gpio.d ./LoRa_PHY/Peripherals/Src/gpio.o ./LoRa_PHY/Peripherals/Src/gpio.su ./LoRa_PHY/Peripherals/Src/rcc.cyclo ./LoRa_PHY/Peripherals/Src/rcc.d ./LoRa_PHY/Peripherals/Src/rcc.o ./LoRa_PHY/Peripherals/Src/rcc.su ./LoRa_PHY/Peripherals/Src/spi.cyclo ./LoRa_PHY/Peripherals/Src/spi.d ./LoRa_PHY/Peripherals/Src/spi.o ./LoRa_PHY/Peripherals/Src/spi.su ./LoRa_PHY/Peripherals/Src/tim.cyclo ./LoRa_PHY/Peripherals/Src/tim.d ./LoRa_PHY/Peripherals/Src/tim.o ./LoRa_PHY/Peripherals/Src/tim.su

.PHONY: clean-LoRa_PHY-2f-Peripherals-2f-Src

