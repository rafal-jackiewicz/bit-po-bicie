# Rozdział 3: buduje program "systemy" dla czterech układów oraz programy dla komputera PC.
#   make            – wszystko          make czysto – usuń wyniki
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
P      := systemy

SDCC   := sdcc -mmcs51
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

.PHONY: all stc8h atmega328p pic18f45k22 bluepill pc czysto
all: stc8h atmega328p pic18f45k22 bluepill pc

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -o $(B)/stc8h/$(P).ihx $(P).c $(B)/stc8h/start.rel

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -I$(W) -o $(B)/atmega328p/$(P).elf $(P).c $(W)/atmega328p/start.c
	avr-objcopy -O ihex $(B)/atmega328p/$(P).elf $(B)/atmega328p/$(P).hex

pic18f45k22:
	mkdir -p $(B)/pic18f45k22
	$(XC8) -I$(W) -o $(B)/pic18f45k22/$(P).hex $(P).c $(W)/pic18f45k22/start.c

bluepill:
	mkdir -p $(B)/bluepill
	$(ARMCC) -I$(W) -o $(B)/bluepill/$(P).elf $(P).c $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c -lgcc
	arm-none-eabi-objcopy -O binary $(B)/bluepill/$(P).elf $(B)/bluepill/$(P).bin

pc:
	mkdir -p $(B)/pc
	gcc -Wall -o $(B)/pc/horner pc/horner.c
	$(B)/pc/horner

czysto:
	rm -rf $(B)
