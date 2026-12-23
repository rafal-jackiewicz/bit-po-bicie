# Rozdział 26: buduje program "zegar" dla czterech układów, przykład dla CH552 i test dla PC.
#   make            – wszystko          make czysto – usuń wyniki
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
PROGRAMY     := zegar
PROGRAMY_TYK :=

SDCC   := sdcc -mmcs51
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

.PHONY: all stc8h ch552 atmega328p pic18f45k22 bluepill pc czysto
all: stc8h ch552 atmega328p pic18f45k22 bluepill pc

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	for p in $(PROGRAMY); do $(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/$$p.ihx $$p.c $(B)/stc8h/start.rel || exit 1; done
	for p in $(PROGRAMY_TYK); do \
	    $(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/$$p.ihx $$p.c $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel || exit 1; done

ch552:
	mkdir -p $(B)/ch552
	$(SDCC) -I$(W)/ch552 -o $(B)/ch552/ch552.ihx ch552.c

atmega328p:
	mkdir -p $(B)/atmega328p
	for p in $(PROGRAMY); do \
	    $(AVRCC) -I$(W) -o $(B)/atmega328p/$$p.elf $$p.c $(W)/atmega328p/start.c || exit 1; done
	for p in $(PROGRAMY_TYK); do \
	    $(AVRCC) -I$(W) -o $(B)/atmega328p/$$p.elf $$p.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c || exit 1; done
	for p in $(PROGRAMY) $(PROGRAMY_TYK); do \
	    avr-objcopy -O ihex $(B)/atmega328p/$$p.elf $(B)/atmega328p/$$p.hex; done

pic18f45k22:
	for p in $(PROGRAMY); do mkdir -p $(B)/pic18f45k22/$$p; \
	    $(XC8) -I$(W) -o $(B)/pic18f45k22/$$p/$$p.hex $$p.c $(W)/pic18f45k22/start.c || exit 1; done
	for p in $(PROGRAMY_TYK); do mkdir -p $(B)/pic18f45k22/$$p; \
	    $(XC8) -I$(W) -o $(B)/pic18f45k22/$$p/$$p.hex $$p.c $(W)/pic18f45k22/start.c \
	        $(W)/pic18f45k22/tyk.c || exit 1; done

bluepill:
	mkdir -p $(B)/bluepill
	for p in $(PROGRAMY); do \
	    $(ARMCC) -I$(W) -o $(B)/bluepill/$$p.elf $$p.c $(W)/bluepill/start.c \
	        $(W)/bluepill/start_rdzenia.c -lgcc || exit 1; done
	for p in $(PROGRAMY_TYK); do \
	    $(ARMCC) -I$(W) -o $(B)/bluepill/$$p.elf $$p.c $(W)/bluepill/start.c $(W)/bluepill/tyk.c \
	        $(W)/bluepill/start_rdzenia.c -lgcc || exit 1; done
	for p in $(PROGRAMY) $(PROGRAMY_TYK); do \
	    arm-none-eabi-objcopy -O binary $(B)/bluepill/$$p.elf $(B)/bluepill/$$p.bin; done

pc:
	mkdir -p $(B)/pc
	gcc -Wall -Wextra -I$(W) -o $(B)/pc/zegar pc/zegar.c
	$(B)/pc/zegar

czysto:
	rm -rf $(B)
