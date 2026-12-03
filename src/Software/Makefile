# REACH firmware - STM32F407G-DISC1 (STM32F407VGT6)
# GNU Make + arm-none-eabi-gcc; bare-metal CMSIS, no CubeIDE.
# Execute from src/Software: make deps && make

.DEFAULT_GOAL := all
# Use the native shell for Windows GNU Make; otherwise POSIX sh.
ifeq ($(OS),Windows_NT)
SHELL := cmd.exe
.SHELLFLAGS := /C
MKDIR = if not exist "$(subst /,\,$(1))" mkdir "$(subst /,\,$(1))"
CHECK_FILE = if not exist "$(subst /,\,$(1))" (echo $(2) & exit /b 1)
CHECK_DIR = if not exist "$(subst /,\,$(1))" (echo $(2) & exit /b 1)
CLONE_UNLESS_EXISTS = if not exist "$(subst /,\,$(1))" git clone --depth 1 $(2) "$(subst /,\,$(3))"
REMOVE_BUILD = if exist "$(BUILD)" rmdir /S /Q "$(BUILD)"
else
SHELL := /bin/sh
MKDIR = mkdir -p "$(1)"
CHECK_FILE = test -f "$(1)" || { echo "$(2)"; exit 1; }
CHECK_DIR = test -d "$(1)" || { echo "$(2)"; exit 1; }
CLONE_UNLESS_EXISTS = test -d "$(1)" || git clone --depth 1 $(2) "$(3)"
REMOVE_BUILD = rm -rf "$(BUILD)"
endif

TARGET := reach
BUILD := build
VENDOR := vendor
CORE := $(VENDOR)/CMSIS_5/CMSIS/Core/Include
DEVICE := $(VENDOR)/cmsis-device-f4

CC := arm-none-eabi-gcc
OBJCOPY := arm-none-eabi-objcopy
SIZE := arm-none-eabi-size
OPENOCD := openocd

CPUFLAGS := -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard
CPPFLAGS := -DSTM32F407xx -I$(CORE) -I$(DEVICE)/Include -IDrivers -IModules
CFLAGS := $(CPUFLAGS) -std=c11 -Og -g3 -Wall -Wextra -ffunction-sections -fdata-sections
ASFLAGS := $(CPUFLAGS) -x assembler-with-cpp
LDFLAGS := $(CPUFLAGS) -Tstm32f407vg.ld -nostartfiles -Wl,--gc-sections -Wl,-Map,$(BUILD)/$(TARGET).map --specs=nano.specs --specs=nosys.specs

# main.c in this upload is empty; module_test.c currently owns main().
C_SOURCES := $(wildcard Drivers/*.c) Modules/module_test.c \
             $(DEVICE)/Source/Templates/system_stm32f4xx.c
ASM_SOURCES := $(DEVICE)/Source/Templates/gcc/startup_stm32f407xx.s
OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(C_SOURCES)) $(patsubst %.s,$(BUILD)/%.o,$(ASM_SOURCES))
DEPS := $(OBJECTS:.o=.d)

.PHONY: all deps clean flash debug-server size check

all: check $(BUILD)/$(TARGET).elf $(BUILD)/$(TARGET).bin $(BUILD)/$(TARGET).hex

check:
	@$(call CHECK_FILE,$(CORE)/core_cm4.h,Missing ARM CMSIS headers. Run: make deps)
	@$(call CHECK_FILE,$(DEVICE)/Include/stm32f407xx.h,Missing ST CMSIS headers. Run: make deps)
	@$(call CHECK_FILE,$(firstword $(ASM_SOURCES)),Missing STM32 startup file. Run: make deps)

# Internet and git are only required for this one-time step.
deps:
	@$(call MKDIR,$(VENDOR))
	@$(call CLONE_UNLESS_EXISTS,$(VENDOR)/CMSIS_5/CMSIS/Core/Include,https://github.com/ARM-software/CMSIS_5.git,$(VENDOR)/CMSIS_5)
	@$(call CLONE_UNLESS_EXISTS,$(DEVICE)/Include,https://github.com/STMicroelectronics/cmsis-device-f4.git,$(DEVICE))

$(BUILD)/%.o: %.c
	@$(call MKDIR,$(dir $@))
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@

$(BUILD)/%.o: %.s
	@$(call MKDIR,$(dir $@))
	$(CC) $(CPPFLAGS) $(ASFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJECTS) stm32f407vg.ld
	@$(call MKDIR,$(BUILD))
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@

size: $(BUILD)/$(TARGET).elf
	$(SIZE) $<

flash: all
	$(OPENOCD) -f interface/stlink.cfg -f target/stm32f4x.cfg -c "program $(BUILD)/$(TARGET).elf verify reset exit"

debug-server:
	$(OPENOCD) -f interface/stlink.cfg -f target/stm32f4x.cfg

clean:
	@$(REMOVE_BUILD)

-include $(DEPS)
