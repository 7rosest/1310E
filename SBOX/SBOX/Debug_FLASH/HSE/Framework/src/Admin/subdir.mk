################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../HSE/Framework/src/Admin/HseFrm_Admin_ActivePassiveBlock.c \
../HSE/Framework/src/Admin/HseFrm_Admin_Attr.c \
../HSE/Framework/src/Admin/HseFrm_Admin_EraseNvm.c \
../HSE/Framework/src/Admin/HseFrm_Admin_PublishNvmKeyStoreRamToFlash.c 

OBJS += \
./HSE/Framework/src/Admin/HseFrm_Admin_ActivePassiveBlock.o \
./HSE/Framework/src/Admin/HseFrm_Admin_Attr.o \
./HSE/Framework/src/Admin/HseFrm_Admin_EraseNvm.o \
./HSE/Framework/src/Admin/HseFrm_Admin_PublishNvmKeyStoreRamToFlash.o 

C_DEPS += \
./HSE/Framework/src/Admin/HseFrm_Admin_ActivePassiveBlock.d \
./HSE/Framework/src/Admin/HseFrm_Admin_Attr.d \
./HSE/Framework/src/Admin/HseFrm_Admin_EraseNvm.d \
./HSE/Framework/src/Admin/HseFrm_Admin_PublishNvmKeyStoreRamToFlash.d 


# Each subdirectory must supply rules for building sources it contributes
HSE/Framework/src/Admin/%.o: ../HSE/Framework/src/Admin/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Standard S32DS C Compiler'
	arm-none-eabi-gcc "@HSE/Framework/src/Admin/HseFrm_Admin_ActivePassiveBlock.args" -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


