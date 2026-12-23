# Biblioteka wspólna (Dodatek D): test funkcji z bity.h na komputerze PC
# i samotest tej samej biblioteki dla czterech układów.
#   make – wszystko      make pc – tylko test na PC      make czysto – usuń wyniki
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := .
B      := build
T      := test/samotest.c

SDCC   := sdcc -mmcs51
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

.PHONY: all pc stc8h atmega328p pic18f45k22 bluepill czysto
all: pc stc8h atmega328p pic18f45k22 bluepill

pc:
	mkdir -p $(B)/pc
	gcc -Wall -Wextra -I$(W) -Itest -o $(B)/pc/bity_pc test/bity_pc.c
	$(B)/pc/bity_pc

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -Itest -o $(B)/stc8h/samotest.ihx $(T) $(B)/stc8h/start.rel

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -I$(W) -Itest -o $(B)/atmega328p/samotest.elf $(T) $(W)/atmega328p/start.c
	avr-objcopy -O ihex $(B)/atmega328p/samotest.elf $(B)/atmega328p/samotest.hex

pic18f45k22:
	mkdir -p $(B)/pic18f45k22
	$(XC8) -I$(W) -Itest -o $(B)/pic18f45k22/samotest.hex $(T) $(W)/pic18f45k22/start.c

bluepill:
	mkdir -p $(B)/bluepill
	$(ARMCC) -I$(W) -Itest -o $(B)/bluepill/samotest.elf $(T) $(W)/bluepill/start.c \
	    $(W)/bluepill/start_rdzenia.c -lgcc
	arm-none-eabi-objcopy -O binary $(B)/bluepill/samotest.elf $(B)/bluepill/samotest.bin

czysto:
	rm -rf $(B)
