################################################################################
# Automatically-generated file. Do not edit!
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../src/midware/aes/aes-cmac.c \
../src/midware/aes/aes.c \
../src/midware/aes/aes_crypto.c 

OBJS += \
./src/midware/aes/aes-cmac.o \
./src/midware/aes/aes.o \
./src/midware/aes/aes_crypto.o 

C_DEPS += \
./src/midware/aes/aes-cmac.d \
./src/midware/aes/aes.d \
./src/midware/aes/aes_crypto.d 


# Each subdirectory must supply rules for building sources it contributes
src/midware/aes/%.o: ../src/midware/aes/%.c
	@echo 'Building file: $<'
	@echo 'Invoking: Standard S32DS C Compiler'
	arm-none-eabi-gcc "@src/midware/aes/aes-cmac.args" -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" -o "$@" "$<"
	@echo 'Finished building: $<'
	@echo ' '


