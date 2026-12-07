################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/FreeRTOS_src/FreeRTOSStatTick.c \
../src/FreeRTOS_src/croutine.c \
../src/FreeRTOS_src/event_groups.c \
../src/FreeRTOS_src/heap_3.c \
../src/FreeRTOS_src/list.c \
../src/FreeRTOS_src/port.c \
../src/FreeRTOS_src/queue.c \
../src/FreeRTOS_src/stream_buffer.c \
../src/FreeRTOS_src/tasks.c \
../src/FreeRTOS_src/timers.c 

OBJS += \
./src/FreeRTOS_src/FreeRTOSStatTick.o \
./src/FreeRTOS_src/croutine.o \
./src/FreeRTOS_src/event_groups.o \
./src/FreeRTOS_src/heap_3.o \
./src/FreeRTOS_src/list.o \
./src/FreeRTOS_src/port.o \
./src/FreeRTOS_src/queue.o \
./src/FreeRTOS_src/stream_buffer.o \
./src/FreeRTOS_src/tasks.o \
./src/FreeRTOS_src/timers.o 

C_DEPS += \
./src/FreeRTOS_src/FreeRTOSStatTick.d \
./src/FreeRTOS_src/croutine.d \
./src/FreeRTOS_src/event_groups.d \
./src/FreeRTOS_src/heap_3.d \
./src/FreeRTOS_src/list.d \
./src/FreeRTOS_src/port.d \
./src/FreeRTOS_src/queue.d \
./src/FreeRTOS_src/stream_buffer.d \
./src/FreeRTOS_src/tasks.d \
./src/FreeRTOS_src/timers.d 


# Each subdirectory must supply rules for building sources it contributes
src/FreeRTOS_src/%.o: ../src/FreeRTOS_src/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: MCU C Compiler'
	arm-none-eabi-gcc -DDEBUG -D__CODE_RED -DCORE_M0 -D__USE_CMSIS=CMSIS_CORE_LPC11xx -D__LPC11XX__ -D__REDLIB__ -I"C:\Users\User\Documents\Lecturing\ESE3102\PracticalCourseWork\Project\inc" -I"C:\Users\User\Desktop\New folder (3)\CMSIS_CORE_LPC11xx\inc" -O0 -fno-common -g3 -Wall -c -fmessage-length=0 -fno-builtin -ffunction-sections -fdata-sections -mcpu=cortex-m0 -mthumb -fstack-usage -specs=redlib.specs -MMD -MP -MF"$(@:%.o=%.d)" -MT"$(@:%.o=%.o)" -MT"$(@:%.o=%.d)" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


