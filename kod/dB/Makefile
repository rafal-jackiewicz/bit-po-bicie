# Dodatek B: buduje program "asm" dla czterech układów i wypisuje listingi.
#   make            – wszystko          make czysto – usuń wyniki
#   make listingi   – kod maszynowy wszystkich funkcji z asm.c, po jednym pliku na układ
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
PROGRAMY     := asm
PROGRAMY_TYK :=

SDCC   := sdcc -mmcs51
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1 -Wa,-a
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

FUNKCJE := dodaj8 dodaj16 zwieksz ustaw_i_wyzeruj czekaj_na_przycisk wiekszy suma wolaj pole wstaw \
           wpisz_dzielnik przez_cztery

.PHONY: all stc8h atmega328p pic18f45k22 bluepill czysto listingi
all: stc8h atmega328p pic18f45k22 bluepill

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	for p in $(PROGRAMY); do $(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/$$p.ihx $$p.c $(B)/stc8h/start.rel || exit 1; done
	for p in $(PROGRAMY_TYK); do \
	    $(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/$$p.ihx $$p.c $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel || exit 1; done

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

listingi: all
	mkdir -p $(B)/listingi
	python3 listingi.py stc8h $(B)/stc8h/asm.rst $(FUNKCJE) > $(B)/listingi/stc8h.txt
	python3 listingi.py atmega328p $(B)/atmega328p/asm.elf $(FUNKCJE) > $(B)/listingi/atmega328p.txt
	python3 listingi.py pic18f45k22 $(B)/pic18f45k22/asm/asm.lst $(FUNKCJE) > $(B)/listingi/pic18f45k22.txt
	python3 listingi.py bluepill $(B)/bluepill/asm.elf $(FUNKCJE) > $(B)/listingi/bluepill.txt

czysto:
	rm -rf $(B)
