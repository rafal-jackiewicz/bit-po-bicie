# Rozdział 39: EEPROM i Flash.
#   make            – wszystko          make czysto – usuń wyniki
# rachunki (bez sprzętu, na modelu pamięci), konfig – cztery układy;
# ch552_dataflash – tylko kompilacja.
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
PROGRAMY     := rachunki konfig

SDCC   := sdcc -mmcs51
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

.PHONY: all stc8h ch552 atmega328p pic18f45k22 bluepill czysto
all: stc8h ch552 atmega328p pic18f45k22 bluepill

# rachunki.c ma za dużo zmiennych na 128 bajtów wewnętrznej pamięci RAM 8051:
# w SDCC budujemy go w modelu dużym (zmienne w xdata, -> 18.4)
stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/konfig.ihx konfig.c $(B)/stc8h/start.rel
	$(SDCC) --model-large -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start_duzy.rel $(W)/stc8h/start.c
	$(SDCC) --model-large -I$(W) -I$(W)/stc8h -o $(B)/stc8h/rachunki.ihx rachunki.c $(B)/stc8h/start_duzy.rel

ch552:
	mkdir -p $(B)/ch552
	$(SDCC) -I$(W) -I$(W)/ch552 -o $(B)/ch552/ch552_dataflash.ihx ch552_dataflash.c

atmega328p:
	mkdir -p $(B)/atmega328p
	for p in $(PROGRAMY); do \
	    $(AVRCC) -I$(W) -o $(B)/atmega328p/$$p.elf $$p.c $(W)/atmega328p/start.c || exit 1; \
	    avr-objcopy -O ihex $(B)/atmega328p/$$p.elf $(B)/atmega328p/$$p.hex; done

pic18f45k22:
	for p in $(PROGRAMY); do mkdir -p $(B)/pic18f45k22/$$p; \
	    $(XC8) -I$(W) -o $(B)/pic18f45k22/$$p/$$p.hex $$p.c $(W)/pic18f45k22/start.c || exit 1; done

bluepill:
	mkdir -p $(B)/bluepill
	for p in $(PROGRAMY); do \
	    $(ARMCC) -I$(W) -o $(B)/bluepill/$$p.elf $$p.c $(W)/bluepill/start.c \
	        $(W)/bluepill/start_rdzenia.c $(W)/bluepill/wektory_irq.c -lgcc || exit 1; \
	    arm-none-eabi-objcopy -O binary $(B)/bluepill/$$p.elf $(B)/bluepill/$$p.bin; done

czysto:
	rm -rf $(B)
