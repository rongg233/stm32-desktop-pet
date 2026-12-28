TARGET   := firmware
BUILD    := build
CC       := arm-none-eabi-gcc
OBJCOPY  := arm-none-eabi-objcopy
SIZE     := arm-none-eabi-size
RM       := rm -f

CPUFLAGS := -mcpu=cortex-m3 -mthumb
CFLAGS   := $(CPUFLAGS) -std=gnu11 -O2 -g -Wall -Wextra \
            -ffunction-sections -fdata-sections \
            -DSTM32F103xB -ICore/Inc

LDFLAGS  := $(CPUFLAGS) -T linker/STM32F103C8TX_FLASH.ld \
            -Wl,--gc-sections -Wl,-Map=$(BUILD)/$(TARGET).map \
            --specs=nano.specs --specs=nosys.specs -nostartfiles

SRCS := $(wildcard Core/Src/*.c)
OBJS := $(patsubst Core/Src/%.c,$(BUILD)/%.o,$(SRCS))
ASMS := startup/startup_stm32f103c8tx.s

.PHONY: all clean flash_info

all: $(BUILD)/$(TARGET).hex $(BUILD)/$(TARGET).bin

$(BUILD)/%.o: Core/Src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD)/startup.o: $(ASMS) | $(BUILD)
	$(CC) $(CPUFLAGS) -c $< -o $@

$(BUILD)/$(TARGET).elf: $(OBJS) $(BUILD)/startup.o
	$(CC) $(LDFLAGS) $^ -o $@
	$(SIZE) $@

$(BUILD)/$(TARGET).hex: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O ihex $< $@
	mkdir -p firmware
	cp $@ firmware/$(TARGET).hex

$(BUILD)/$(TARGET).bin: $(BUILD)/$(TARGET).elf
	$(OBJCOPY) -O binary $< $@
	mkdir -p firmware
	cp $@ firmware/$(TARGET).bin

$(BUILD):
	mkdir -p $(BUILD)

clean:
	$(RM) $(BUILD)/*.o $(BUILD)/*.elf $(BUILD)/*.hex $(BUILD)/*.bin $(BUILD)/*.map
