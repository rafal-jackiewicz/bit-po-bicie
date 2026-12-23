# Rozdział 45: funkcje bez math.h.
#   make            – wszystko          make czysto – usuń wyniki
# rachunki (bez sprzętu), koszt (pomiar czasu licznikiem przerwań 1 ms), sdcc_inline (błąd
# kompilatora SDCC 4.0.0) – cztery układy;
# pc/ – generator tablic i analiza błędu na PC; rozmiary.sh – rozmiar kodu każdej funkcji.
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
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/rachunki.ihx rachunki.c $(B)/stc8h/start.rel
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/sdcc_inline.ihx sdcc_inline.c $(B)/stc8h/start.rel
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/koszt.ihx koszt.c $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -I$(W) -o $(B)/atmega328p/rachunki.elf rachunki.c $(W)/atmega328p/start.c
	$(AVRCC) -I$(W) -o $(B)/atmega328p/sdcc_inline.elf sdcc_inline.c $(W)/atmega328p/start.c
	$(AVRCC) -I$(W) -o $(B)/atmega328p/koszt.elf koszt.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c -lm

pic18f45k22:
	for p in rachunki koszt sdcc_inline; do mkdir -p $(B)/pic18f45k22/$$p; done
	$(XC8) -I$(W) -o $(B)/pic18f45k22/rachunki/rachunki.hex rachunki.c $(W)/pic18f45k22/start.c
	$(XC8) -I$(W) -o $(B)/pic18f45k22/sdcc_inline/sdcc_inline.hex sdcc_inline.c \
	    $(W)/pic18f45k22/start.c
	$(XC8) -I$(W) -o $(B)/pic18f45k22/koszt/koszt.hex koszt.c $(W)/pic18f45k22/start.c \
	    $(W)/pic18f45k22/tyk.c

bluepill:
	mkdir -p $(B)/bluepill
	for p in rachunki sdcc_inline; do \
	    $(ARMCC) -I$(W) -o $(B)/bluepill/$$p.elf $$p.c $(ARMPLIKI) $(W)/bluepill/wektory_irq.c \
	        -lgcc || exit 1; done
	$(ARMCC) -I$(W) -o $(B)/bluepill/koszt.elf koszt.c $(ARMPLIKI) $(W)/bluepill/tyk.c -lm -lc -lgcc

czysto:
	rm -rf $(B)

# Tablice wytwarza program w Pythonie; wynik jest w repozytorium
tablice.h: pc/tablice.py
	python3 pc/tablice.py > $@
