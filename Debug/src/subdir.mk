################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/ADCLibrary.c \
../src/Main.c \
../src/SPILibrary.c \
../src/cr_startup_lpc11xx.c \
../src/crp.c 

OBJS += \
./src/ADCLibrary.o \
./src/Main.o \
./src/SPILibrary.o \
./src/cr_startup_lpc11xx.o \
./src/crp.o 

C_DEPS += \
./src/ADCLibrary.d \
./src/Main.d \
./src/SPILibrary.d \
./src/cr_startup_lpc11xx.d \
./src/crp.d 


# Each subdirectory must supply rules for building sources it contributes
src/%.o: ../src/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: MCU C Compiler'
	arm-none-eabi-gcc -DDEBUG -D__CODE_RED -DCORE_M0 -D__USE_CMSIS=CMSIS_CORE_LPC11xx -D__LPC11XX__ -D__REDLIB__ -I"C:\Users\User\Documents\Lecturing\ESE3102\PracticalCourseWork\Project\inc" -I"C:\Users\User\Desktop\New folder (3)\CMSIS_CORE_LPC11xx\inc" -O0 -fno-common -g3 -Wall -c -fmessage-length=0 -fno-builtin -ffunction-sections -fdata-sections -mcpu=cortex-m0 -mthumb -fstack-usage -specs=redlib.specs -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.o)" -MT"$(@:%.o=%.d)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


