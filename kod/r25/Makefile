# Rozdział 25: program "rdzen" tylko dla STM32F103 (Blue Pill, arm-none-eabi-gcc).
#   make            – zbuduj            make czysto – usuń wyniki
# Plik bluepill-bitband.repl to opis platformy dla symulatora Renode z obszarami bit-bandingu.
W      := ../wspolne
B      := build
CMSIS  ?= $(HOME)/opt/cmsis
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib -DSTM32F103xB \
          -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

.PHONY: all bluepill czysto
all: bluepill

bluepill:
	mkdir -p $(B)/bluepill
	$(ARMCC) -I$(W) -o $(B)/bluepill/rdzen.elf rdzen.c $(W)/bluepill/start.c \
	    $(W)/bluepill/start_rdzenia.c -lgcc
	arm-none-eabi-objcopy -O binary $(B)/bluepill/rdzen.elf $(B)/bluepill/rdzen.bin

czysto:
	rm -rf $(B)
