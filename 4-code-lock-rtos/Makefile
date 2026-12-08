# Сборка ЛР4 с FreeRTOS для стенда SDK-1.1M (STM32F427VIT6).
#
#   make          - собрать build-make/lab4.elf, .hex, .bin
#   make flash    - собрать и прошить через встроенный отладчик стенда (OpenOCD)
#   make debug    - запустить OpenOCD как GDB-сервер (порт 3333)
#   make gdb      - подключиться отладчиком GDB к запущенному OpenOCD
#   make clean    - удалить каталог build

TARGET    = lab4
BUILD_DIR = build-make

TOOLCHAIN ?= $(or $(firstword $(wildcard /Applications/STM32CubeIDE.app/Contents/Eclipse/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin)),$(HOME)/opt/arm-gnu-toolchain-14.3.rel1-darwin-arm64-arm-none-eabi/bin)
PREFIX    = $(TOOLCHAIN)/arm-none-eabi-
CC        = $(PREFIX)gcc
AS        = $(PREFIX)gcc -x assembler-with-cpp
OBJCOPY   = $(PREFIX)objcopy
SIZE      = $(PREFIX)size
GDB       = $(PREFIX)gdb
OPENOCD  ?= openocd

HAL_DIR = Drivers/STM32F4xx_HAL_Driver/Src
RTOS_DIR = Middlewares/Third_Party/FreeRTOS/Source

C_SOURCES = \
	Core/Src/main.c \
	Core/Src/syscalls.c \
	Core/Src/gpio.c \
	Core/Src/usart.c \
	Core/Src/fifo.c \
	Core/Src/serial.c \
	Core/Src/led.c \
	Core/Src/button.c \
	Core/Src/code_lock.c \
	Core/Src/i2c.c \
	Core/Src/oled.c \
	Core/Src/eeprom.c \
	Core/Src/stm32f4xx_it.c \
	Core/Src/system_stm32f4xx.c \
	$(RTOS_DIR)/tasks.c \
	$(RTOS_DIR)/list.c \
	$(RTOS_DIR)/queue.c \
	$(RTOS_DIR)/portable/GCC/ARM_CM4F/port.c \
	$(RTOS_DIR)/portable/MemMang/heap_4.c \
	$(HAL_DIR)/stm32f4xx_hal.c \
	$(HAL_DIR)/stm32f4xx_hal_cortex.c \
	$(HAL_DIR)/stm32f4xx_hal_rcc.c \
	$(HAL_DIR)/stm32f4xx_hal_rcc_ex.c \
	$(HAL_DIR)/stm32f4xx_hal_gpio.c \
	$(HAL_DIR)/stm32f4xx_hal_pwr.c \
	$(HAL_DIR)/stm32f4xx_hal_pwr_ex.c \
	$(HAL_DIR)/stm32f4xx_hal_flash.c \
	$(HAL_DIR)/stm32f4xx_hal_flash_ex.c \
	$(HAL_DIR)/stm32f4xx_hal_uart.c \
	$(HAL_DIR)/stm32f4xx_hal_i2c.c \
	$(HAL_DIR)/stm32f4xx_hal_i2c_ex.c \
	$(HAL_DIR)/stm32f4xx_hal_dma.c \
	$(HAL_DIR)/stm32f4xx_hal_dma_ex.c

ASM_SOURCES = Core/Startup/startup_stm32f427xx.s

LDSCRIPT = STM32F427VITX_FLASH.ld

MCU = -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard

C_DEFS = -DUSE_HAL_DRIVER -DSTM32F427xx

C_INCLUDES = \
	-ICore/Inc \
	-IDrivers/STM32F4xx_HAL_Driver/Inc \
	-IDrivers/CMSIS/Device/ST/STM32F4xx/Include \
	-IDrivers/CMSIS/Include \
	-I$(RTOS_DIR)/include \
	-I$(RTOS_DIR)/portable/GCC/ARM_CM4F

OPT = -Og -g3

CFLAGS  = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -std=gnu11 -Wall -Wextra \
          -fdata-sections -ffunction-sections -MMD -MP
ASFLAGS = $(MCU) -g3
LDFLAGS = $(MCU) -T$(LDSCRIPT) --specs=nano.specs \
          -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections \
          -Wl,--no-warn-rwx-segments -Wl,--print-memory-usage

OBJECTS  = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

OPENOCD_CFG = -s . -f "SDK1_1_M FTDBG.cfg"

all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR)
	$(CC) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(ASFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) $(LDSCRIPT)
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SIZE) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O ihex $< $@

$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf
	$(OBJCOPY) -O binary -S $< $@

$(BUILD_DIR):
	mkdir -p $@

flash: all
	$(OPENOCD) $(OPENOCD_CFG) -c "program $(BUILD_DIR)/$(TARGET).elf verify reset exit"

debug: all
	$(OPENOCD) $(OPENOCD_CFG)

gdb: all
	$(GDB) $(BUILD_DIR)/$(TARGET).elf -ex "target extended-remote :3333" -ex "monitor reset halt" -ex "load"

clean:
	rm -rf $(BUILD_DIR)

.PHONY: all flash debug gdb clean

-include $(wildcard $(BUILD_DIR)/*.d)
