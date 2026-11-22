################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (11.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Core/main.c \
../Core/Core/syscalls.c \
../Core/Core/sysmem.c 

OBJS += \
./Core/Core/main.o \
./Core/Core/syscalls.o \
./Core/Core/sysmem.o 

C_DEPS += \
./Core/Core/main.d \
./Core/Core/syscalls.d \
./Core/Core/sysmem.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Core/%.o Core/Core/%.su Core/Core/%.cyclo: ../Core/Core/%.c Core/Core/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DSTM32 -DSTM32F1 -DSTM32F103C8Tx -DSTM32F103xB -c -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Config" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Core" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/CMSIS" -I"C:/Users/Admin/Documents/GitHub/DATN/001 lora_phy/Core/Inc" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-Core-2f-Core

clean-Core-2f-Core:
	-$(RM) ./Core/Core/main.cyclo ./Core/Core/main.d ./Core/Core/main.o ./Core/Core/main.su ./Core/Core/syscalls.cyclo ./Core/Core/syscalls.d ./Core/Core/syscalls.o ./Core/Core/syscalls.su ./Core/Core/sysmem.cyclo ./Core/Core/sysmem.d ./Core/Core/sysmem.o ./Core/Core/sysmem.su

.PHONY: clean-Core-2f-Core

