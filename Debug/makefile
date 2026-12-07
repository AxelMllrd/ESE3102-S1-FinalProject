################################################################################
# Automatically-generated file. Do not edit!
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include src/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 

# All Target
all: ProjectESE3102.axf

# Tool invocations
ProjectESE3102.axf: $(OBJS) $(USER_OBJS)
	@echo 'Building target: $@'
	@echo 'Invoking: MCU Linker'
	arm-none-eabi-gcc -nostdlib -L"C:\Users\User\Desktop\New folder (3)\CMSIS_CORE_LPC11xx\Debug" -L"C:\Users\User\Documents\Lecturing\ESE3102\PracticalCourseWork\Project\Debug" -Xlinker -Map="ProjectESE3102.map" -Xlinker --cref -Xlinker --gc-sections -Xlinker -print-memory-usage -mcpu=cortex-m0 -mthumb -T "ProjectESE3102_Debug.ld" -o "ProjectESE3102.axf" $(OBJS) $(USER_OBJS) $(LIBS)
	@echo 'Finished building target: $@'
	@echo ' '
	$(MAKE) --no-print-directory post-build

# Other Targets
clean:
	-$(RM) $(EXECUTABLES)$(OBJS)$(C_DEPS) ProjectESE3102.axf
	-@echo ' '

post-build:
	-@echo 'Performing post-build steps'
	-arm-none-eabi-size "ProjectESE3102.axf"; # arm-none-eabi-objcopy -v -O binary "ProjectESE3102.axf" "ProjectESE3102.bin" ; # checksum -p LPC1115_303 -d "ProjectESE3102.bin";
	-@echo ' '

.PHONY: all clean dependents post-build

-include ../makefile.targets
