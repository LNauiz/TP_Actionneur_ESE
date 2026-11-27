################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (14.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../Core/Src/user_interface/button.c \
../Core/Src/user_interface/neopixel.c \
../Core/Src/user_interface/shell.c 

OBJS += \
./Core/Src/user_interface/button.o \
./Core/Src/user_interface/neopixel.o \
./Core/Src/user_interface/shell.o 

C_DEPS += \
./Core/Src/user_interface/button.d \
./Core/Src/user_interface/neopixel.d \
./Core/Src/user_interface/shell.d 


# Each subdirectory must supply rules for building sources it contributes
Core/Src/user_interface/%.o Core/Src/user_interface/%.su Core/Src/user_interface/%.cyclo: ../Core/Src/user_interface/%.c Core/Src/user_interface/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m4 -std=gnu11 -g3 -DDEBUG -DUSE_HAL_DRIVER -DSTM32G431xx -c -I../Core/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc -I../Drivers/STM32G4xx_HAL_Driver/Inc/Legacy -I../Drivers/CMSIS/Device/ST/STM32G4xx/Include -I../Drivers/CMSIS/Include -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -ftls-model=local-exec -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfpu=fpv4-sp-d16 -mfloat-abi=hard -mthumb -o "$@"

clean: clean-Core-2f-Src-2f-user_interface

clean-Core-2f-Src-2f-user_interface:
	-$(RM) ./Core/Src/user_interface/button.cyclo ./Core/Src/user_interface/button.d ./Core/Src/user_interface/button.o ./Core/Src/user_interface/button.su ./Core/Src/user_interface/neopixel.cyclo ./Core/Src/user_interface/neopixel.d ./Core/Src/user_interface/neopixel.o ./Core/Src/user_interface/neopixel.su ./Core/Src/user_interface/shell.cyclo ./Core/Src/user_interface/shell.d ./Core/Src/user_interface/shell.o ./Core/Src/user_interface/shell.su

.PHONY: clean-Core-2f-Src-2f-user_interface

