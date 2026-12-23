# Rozdział 43: skalowanie i kalibracja.
#   make            – wszystko          make czysto – usuń wyniki
# rachunki, int16 (bez sprzętu) – cztery układy; pc/ – generator tablic i analiza błędu na PC.
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build

SDCC   := sdcc -mmcs51 --model-large --stack-auto
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld
ARMPLIKI := $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c

.PHONY: all stc8h atmega328p pic18f45k22 bluepill czysto
all: stc8h atmega328p pic18f45k22 bluepill

# Model duży (zmienne w xdata, -> 18.4): rachunki mają za dużo zmiennych na wewnętrzny RAM 8051
stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/rachunki.ihx rachunki.c $(B)/stc8h/start.rel
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/int16.ihx int16.c $(B)/stc8h/start.rel

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -I$(W) -o $(B)/atmega328p/rachunki.elf rachunki.c $(W)/atmega328p/start.c
	$(AVRCC) -I$(W) -o $(B)/atmega328p/int16.elf int16.c $(W)/atmega328p/start.c

pic18f45k22:
	for p in rachunki int16; do mkdir -p $(B)/pic18f45k22/$$p; done
	$(XC8) -I$(W) -o $(B)/pic18f45k22/rachunki/rachunki.hex rachunki.c $(W)/pic18f45k22/start.c
	$(XC8) -I$(W) -o $(B)/pic18f45k22/int16/int16.hex int16.c $(W)/pic18f45k22/start.c

bluepill:
	mkdir -p $(B)/bluepill
	for p in rachunki int16; do \
	    $(ARMCC) -I$(W) -o $(B)/bluepill/$$p.elf $$p.c $(ARMPLIKI) $(W)/bluepill/wektory_irq.c \
	        -lgcc || exit 1; done

# Tablice termistora wytwarza program w Pythonie; wynik jest w repozytorium
ntc_tablica.h: pc/ntc_tablica.py
	python3 pc/ntc_tablica.py > $@

czysto:
	rm -rf $(B)
