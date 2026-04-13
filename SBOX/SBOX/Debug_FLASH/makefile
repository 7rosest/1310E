################################################################################
# Automatically-generated file. Do not edit!
################################################################################

-include ../makefile.init

RM := rm -rf

# All of the sources participating in the build are defined here
-include sources.mk
-include src/midware/wdg/subdir.mk
-include src/midware/uds_new/subdir.mk
-include src/midware/tt/subdir.mk
-include src/midware/rtc/subdir.mk
-include src/midware/pm/subdir.mk
-include src/midware/hse/subdir.mk
-include src/midware/gps/subdir.mk
-include src/midware/flash/subdir.mk
-include src/midware/fatfs/subdir.mk
-include src/midware/exflash/subdir.mk
-include src/midware/ecall/subdir.mk
-include src/midware/dbg/subdir.mk
-include src/midware/cfg/subdir.mk
-include src/midware/can/subdir.mk
-include src/midware/ble/subdir.mk
-include src/midware/aes/subdir.mk
-include src/midware/adc/subdir.mk
-include src/interface/uart/subdir.mk
-include src/interface/spi/subdir.mk
-include src/interface/rtc/subdir.mk
-include src/interface/gpio/subdir.mk
-include src/interface/canfd/subdir.mk
-include src/interface/adc/subdir.mk
-include src/app/update/subdir.mk
-include src/app/tboxcan/subdir.mk
-include src/app/stcm/subdir.mk
-include src/app/powermanage/subdir.mk
-include src/app/log/subdir.mk
-include src/app/event/subdir.mk
-include src/app/bluetooth/subdir.mk
-include src/app/battery/subdir.mk
-include src/app/GPS/subdir.mk
-include src/app/subdir.mk
-include src/subdir.mk
-include generate/src/subdir.mk
-include board/subdir.mk
-include RTD/src/subdir.mk
-include Project_Settings/Startup_Code/subdir.mk
-include HSE/ToolChain/src/subdir.mk
-include HSE/Porting/src/subdir.mk
-include HSE/Midware/src/KeyMgmt/subdir.mk
-include HSE/Midware/src/Crypto/subdir.mk
-include HSE/Midware/src/Admin/subdir.mk
-include HSE/Framework/src/Utils/subdir.mk
-include HSE/Framework/src/Random/subdir.mk
-include HSE/Framework/src/Key/subdir.mk
-include HSE/Framework/src/Crypto/subdir.mk
-include HSE/Framework/src/Admin/subdir.mk
-include HSE/Config/src/subdir.mk
-include FreeRTOS/Source/portable/MemMang/subdir.mk
-include FreeRTOS/Source/portable/GCC/ARM_CM7/r0p1/subdir.mk
-include FreeRTOS/Source/subdir.mk
-include subdir.mk
-include objects.mk

ifneq ($(MAKECMDGOALS),clean)
ifneq ($(strip $(C_DEPS)),)
-include $(C_DEPS)
endif
endif

-include ../makefile.defs

# Add inputs and outputs from these tool invocations to the build variables 
SECONDARY_FLASH += \
SBOX.bin \

SECONDARY_SIZE += \
SBOX.siz \


# All Target
all: SBOX.elf secondary-outputs

# Tool invocations
SBOX.elf: $(OBJS) D:/WorkSpace/JT_1310E/SBOX/Project_Settings/Linker_Files/linker_flash_s32k312.ld $(USER_OBJS)
	@echo 'Building target: $@'
	@echo 'Invoking: Standard S32DS C Linker'
	arm-none-eabi-gcc -o "SBOX.elf" "@SBOX.args"  $(USER_OBJS)
	@echo 'Finished building target: $@'
	@echo ' '

SBOX.bin: SBOX.elf
	@echo 'Invoking: Standard S32DS Create Flash Image'
	arm-none-eabi-objcopy -O binary SBOX.elf  "SBOX.bin"
	@echo 'Finished building: $@'
	@echo ' '

SBOX.siz: SBOX.elf
	@echo 'Invoking: Standard S32DS Print Size'
	arm-none-eabi-size --format=berkeley SBOX.elf
	@echo 'Finished building: $@'
	@echo ' '

# Other Targets
clean:
	-$(RM) ./*
	-@echo ' '

secondary-outputs: $(SECONDARY_FLASH) $(SECONDARY_SIZE)

.PHONY: all clean dependents

-include ../makefile.targets
