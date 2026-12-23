# Rozdział 50: termostat – jeden projekt na czterech platformach.
#   make            – wszystko          make czysto – usuń wyniki          make pc – testy na PC
# termostat       – program urządzenia z prawdziwą warstwą sprzętową (sprzet/<układ>.c)
# termostat_model – ten sam program z modelem grzałki (sprzet/model.c), sześć sekund pracy
# przebieg        – cała próba w czasie wirtualnym, na modelu;  rachunki – wydruki 50.2-50.7
# koszt           – czasy kroków;  rozmiary.sh – zajętość pamięci programu i RAM (50.8)
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
# klocki z wcześniejszych rozdziałów: ADC, CRC, tablice, filtry, PID, liczba -> tekst
KLOCKI := -I../r36 -I../r42 -I../r43 -I../r44 -I../r46 -I../r48

SDCC   := sdcc -mmcs51 --model-large --stack-auto
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include \
          -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld
ARMPLIKI := $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c
PROBA  := -DPROBA_S=6

.PHONY: all stc8h atmega328p pic18f45k22 bluepill pc czysto
all: stc8h atmega328p pic18f45k22 bluepill

# SDCC dołącza każdą funkcję z nagłówka, także nieużywaną: dostaje przycięte kopie nagłówków
# bibliotek (przytnij.sh, 50.5). Konsolidator SDCC nie zwraca błędu, gdy program nie mieści się
# w pamięci, dlatego na końcu sprawdzamy pliki .mem.
S51 := $(SDCC) -I$(B)/stc8h/h -I. -I$(W) -I$(W)/stc8h $(KLOCKI)
stc8h:
	mkdir -p $(B)/stc8h
	./przytnij.sh $(B)/stc8h/h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	$(S51) -c -o $(B)/stc8h/model.rel sprzet/model.c
	$(S51) -c -o $(B)/stc8h/sprzet.rel sprzet/stc8h.c
	$(S51) -o $(B)/stc8h/rachunki.ihx rachunki.c $(B)/stc8h/start.rel
	$(S51) -o $(B)/stc8h/przebieg.ihx przebieg.c $(B)/stc8h/start.rel $(B)/stc8h/model.rel
	$(S51) -o $(B)/stc8h/koszt.ihx koszt.c $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel
	$(S51) -o $(B)/stc8h/termostat.ihx termostat.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel $(B)/stc8h/sprzet.rel
	$(S51) $(PROBA) -o $(B)/stc8h/termostat_model.ihx termostat.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel $(B)/stc8h/model.rel
	! grep -l ERROR $(B)/stc8h/*.mem

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -I$(W) $(KLOCKI) -o $(B)/atmega328p/rachunki.elf rachunki.c \
	    $(W)/atmega328p/start.c
	$(AVRCC) -I. -I$(W) $(KLOCKI) -o $(B)/atmega328p/przebieg.elf przebieg.c sprzet/model.c \
	    $(W)/atmega328p/start.c
	$(AVRCC) -I$(W) $(KLOCKI) -o $(B)/atmega328p/koszt.elf koszt.c \
	    $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c
	$(AVRCC) -I. -I$(W) $(KLOCKI) -o $(B)/atmega328p/termostat.elf termostat.c \
	    sprzet/atmega328p.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c
	$(AVRCC) -I. -I$(W) $(KLOCKI) $(PROBA) -o $(B)/atmega328p/termostat_model.elf termostat.c \
	    sprzet/model.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c

pic18f45k22:
	for p in rachunki przebieg koszt termostat termostat_model; do \
	    mkdir -p $(B)/pic18f45k22/$$p; done
	$(XC8) -I$(W) $(KLOCKI) -o $(B)/pic18f45k22/rachunki/rachunki.hex rachunki.c \
	    $(W)/pic18f45k22/start.c
	$(XC8) -I. -I$(W) $(KLOCKI) -o $(B)/pic18f45k22/przebieg/przebieg.hex przebieg.c \
	    sprzet/model.c $(W)/pic18f45k22/start.c
	$(XC8) -I$(W) $(KLOCKI) -o $(B)/pic18f45k22/koszt/koszt.hex koszt.c \
	    $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c
	$(XC8) -I. -I$(W) $(KLOCKI) -o $(B)/pic18f45k22/termostat/termostat.hex termostat.c \
	    sprzet/pic18f45k22.c $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c
	$(XC8) -I. -I$(W) $(KLOCKI) $(PROBA) \
	    -o $(B)/pic18f45k22/termostat_model/termostat_model.hex termostat.c \
	    sprzet/model.c $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c

bluepill:
	mkdir -p $(B)/bluepill
	$(ARMCC) -I$(W) $(KLOCKI) -o $(B)/bluepill/rachunki.elf rachunki.c $(ARMPLIKI) \
	    $(W)/bluepill/wektory_irq.c -lgcc
	$(ARMCC) -I. -I$(W) $(KLOCKI) -o $(B)/bluepill/przebieg.elf przebieg.c sprzet/model.c \
	    $(ARMPLIKI) $(W)/bluepill/wektory_irq.c -lgcc
	$(ARMCC) -I$(W) $(KLOCKI) -o $(B)/bluepill/koszt.elf koszt.c $(ARMPLIKI) \
	    $(W)/bluepill/tyk.c -lgcc
	$(ARMCC) -I. -I$(W) $(KLOCKI) -o $(B)/bluepill/termostat.elf termostat.c \
	    sprzet/bluepill.c $(ARMPLIKI) $(W)/bluepill/tyk.c -lgcc
	$(ARMCC) -I. -I$(W) $(KLOCKI) $(PROBA) -o $(B)/bluepill/termostat_model.elf termostat.c \
	    sprzet/model.c $(ARMPLIKI) $(W)/bluepill/tyk.c -lgcc

# Testy na PC: przeglądy pełne i losowe, z kontrolą dostępu do pamięci
pc:
	mkdir -p $(B)/pc
	gcc -O2 -Wall -Wextra -fsanitize=address,undefined -I. -I$(W) $(KLOCKI) \
	    -o $(B)/pc/testy pc/testy.c sprzet/model.c -lm
	$(B)/pc/testy

czysto:
	rm -rf $(B)
