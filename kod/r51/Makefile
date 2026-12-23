# Rozdział 51: miernik częstotliwości na czterech platformach.
#   make            – wszystko          make czysto – usuń wyniki          make pc – testy na PC
# miernik        – program urządzenia z prawdziwą warstwą sprzętową (sprzet/<układ>.c)
# miernik_model  – ten sam program z modelem sygnału (sprzet/model.c), dziewięć sekund pracy
# przebieg       – cała próba w czasie wirtualnym, na modelu;  rachunki – wydruki 51.3–51.4
# koszt          – czasy rachunków i procedur przerwań;  rozmiary.sh – zajętość pamięci (51.5)
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build

SDCC   := sdcc -mmcs51 --model-large --stack-auto
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include \
          -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld
ARMPLIKI := $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c
MODEL  := -DSPRZET_MODEL
PROBA  := $(MODEL) -DPROBA_S=9

.PHONY: all stc8h atmega328p pic18f45k22 bluepill pc czysto
all: stc8h atmega328p pic18f45k22 bluepill

# SDCC 4.0 nie dołącza sam biblioteki działań 64-bitowych: trzeba ją podać (-l liblonglong).
# Jego konsolidator nie zwraca błędu, gdy program nie mieści się w pamięci, dlatego na końcu
# sprawdzamy pliki .mem (-> 50.5).
S51 := $(SDCC) -I. -I$(W) -I$(W)/stc8h
stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	$(S51) $(MODEL) -c -o $(B)/stc8h/model.rel sprzet/model.c
	$(S51) -c -o $(B)/stc8h/sprzet.rel sprzet/stc8h.c
	$(S51) -o $(B)/stc8h/rachunki.ihx rachunki.c $(B)/stc8h/start.rel -l liblonglong
	$(S51) $(MODEL) -o $(B)/stc8h/przebieg.ihx przebieg.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/model.rel
	$(S51) $(MODEL) -o $(B)/stc8h/koszt.ihx koszt.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel -l liblonglong
	$(S51) -o $(B)/stc8h/miernik.ihx miernik.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel $(B)/stc8h/sprzet.rel
	$(S51) $(PROBA) -o $(B)/stc8h/miernik_model.ihx miernik.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel $(B)/stc8h/model.rel
	! grep -l ERROR $(B)/stc8h/*.mem

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -I. -I$(W) -o $(B)/atmega328p/rachunki.elf rachunki.c $(W)/atmega328p/start.c
	$(AVRCC) -I. -I$(W) $(MODEL) -o $(B)/atmega328p/przebieg.elf przebieg.c sprzet/model.c \
	    $(W)/atmega328p/start.c
	$(AVRCC) -I. -I$(W) $(MODEL) -o $(B)/atmega328p/koszt.elf koszt.c \
	    $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c
	$(AVRCC) -I. -I$(W) -o $(B)/atmega328p/miernik.elf miernik.c \
	    sprzet/atmega328p.c $(W)/atmega328p/start.c
	$(AVRCC) -I. -I$(W) $(PROBA) -o $(B)/atmega328p/miernik_model.elf miernik.c \
	    sprzet/model.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c

pic18f45k22:
	for p in rachunki przebieg koszt miernik miernik_model; do \
	    mkdir -p $(B)/pic18f45k22/$$p; done
	$(XC8) -I. -I$(W) -o $(B)/pic18f45k22/rachunki/rachunki.hex rachunki.c \
	    $(W)/pic18f45k22/start.c
	$(XC8) -I. -I$(W) $(MODEL) -o $(B)/pic18f45k22/przebieg/przebieg.hex przebieg.c \
	    sprzet/model.c $(W)/pic18f45k22/start.c
	$(XC8) -I. -I$(W) $(MODEL) -o $(B)/pic18f45k22/koszt/koszt.hex koszt.c \
	    $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c
	$(XC8) -I. -I$(W) -o $(B)/pic18f45k22/miernik/miernik.hex miernik.c \
	    sprzet/pic18f45k22.c $(W)/pic18f45k22/start.c
	$(XC8) -I. -I$(W) $(PROBA) -o $(B)/pic18f45k22/miernik_model/miernik_model.hex miernik.c \
	    sprzet/model.c $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c

bluepill:
	mkdir -p $(B)/bluepill
	$(ARMCC) -I. -I$(W) -o $(B)/bluepill/rachunki.elf rachunki.c $(ARMPLIKI) \
	    $(W)/bluepill/wektory_irq.c -lgcc
	$(ARMCC) -I. -I$(W) $(MODEL) -o $(B)/bluepill/przebieg.elf przebieg.c sprzet/model.c \
	    $(ARMPLIKI) $(W)/bluepill/wektory_irq.c -lgcc
	$(ARMCC) -I. -I$(W) $(MODEL) -o $(B)/bluepill/koszt.elf koszt.c $(ARMPLIKI) \
	    $(W)/bluepill/tyk.c -lgcc
	$(ARMCC) -I. -I$(W) -o $(B)/bluepill/miernik.elf miernik.c \
	    sprzet/bluepill.c $(ARMPLIKI) $(W)/bluepill/tyk.c $(W)/bluepill/wektory_irq.c -lgcc
	$(ARMCC) -I. -I$(W) $(PROBA) -o $(B)/bluepill/miernik_model.elf miernik.c \
	    sprzet/model.c $(ARMPLIKI) $(W)/bluepill/tyk.c -lgcc

# Testy na PC: przeglądy pełne i losowe, z kontrolą dostępu do pamięci
pc:
	mkdir -p $(B)/pc
	gcc -O2 -Wall -Wextra -fsanitize=address,undefined $(MODEL) -Ipc -I. -I$(W) \
	    -o $(B)/pc/testy pc/testy.c sprzet/model.c -lm
	$(B)/pc/testy

czysto:
	rm -rf $(B)
