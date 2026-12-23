# Rozdział 53: optymalizacja i diagnostyka.
#   make            – wszystko          make czysto – usuń wyniki          make pc – narzędzia PC
# profil         – czasy węzła z rozdziału 52 mierzone stoperem (53.1)
# profil_pin     – te same odcinki jako impulsy na pinie diagnostycznym
# profil_tab     – profil z CRC liczonym z tablicy 256 pozycji
# recznie        – dziesięć działań zapisanych zwyczajnie i operacjami bitowymi (53.2)
# zegar          – wzorzec 500 Hz i znak 'U' do sprawdzania zegara (53.3, 53.4)
# pulapki        – osiem pułapek z listy kontrolnej (53.6)
# sygnaly        – UART, SPI i I2C programowo, tylko ATmega328P (53.5)
# pc: objawy, rozbierz, avr_probki (ten ostatni wymaga biblioteki simavr)
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
I      := -I. -I$(W) -I../r52 -I../r42

SDCC   := sdcc -mmcs51 --model-large --stack-auto
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include \
          -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld
ARMPLIKI := $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c
ATRAPA := ../r52/magistrala/atrapa.c
PROSTE := recznie pulapki
# stoper.h ma funkcje, których wariant z pinem nie używa
PIN    := -DPOMIAR_PINEM -Wno-unused-function

.PHONY: all stc8h atmega328p pic18f45k22 bluepill pc czysto
all: stc8h atmega328p pic18f45k22 bluepill

# Nagłówki rozdziału 52 dla SDCC przygotowuje tamtejszy skrypt przytnij.sh (-> 52.6).
H   := $(B)/stc8h/h
S51 := $(SDCC) -I$(H) -I. -I$(W) -I../r42 -I$(W)/stc8h
stc8h:
	mkdir -p $(B)/stc8h
	cd ../r52 && ./przytnij.sh ../r53/$(H)
	$(S51) -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(S51) -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	$(S51) -c -o $(B)/stc8h/atrapa.rel $(H)/magistrala/atrapa.c
	for p in $(PROSTE); do $(S51) -o $(B)/stc8h/$$p.ihx $$p.c \
	    $(B)/stc8h/start.rel || exit 1; done
	$(S51) -o $(B)/stc8h/profil.ihx profil.c $(B)/stc8h/start.rel $(B)/stc8h/atrapa.rel
	$(S51) -DPOMIAR_PINEM -o $(B)/stc8h/profil_pin.ihx profil.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/atrapa.rel
	$(S51) -DCRC_TABLICA -o $(B)/stc8h/profil_tab.ihx profil.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/atrapa.rel
	$(S51) -o $(B)/stc8h/zegar.ihx zegar.c $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel
	! grep -l ERROR $(B)/stc8h/*.mem

AVR := $(AVRCC) $(I)
atmega328p:
	mkdir -p $(B)/atmega328p
	for p in $(PROSTE); do $(AVR) -o $(B)/atmega328p/$$p.elf $$p.c \
	    $(W)/atmega328p/start.c || exit 1; done
	$(AVR) -o $(B)/atmega328p/profil.elf profil.c $(ATRAPA) $(W)/atmega328p/start.c
	$(AVR) $(PIN) -o $(B)/atmega328p/profil_pin.elf profil.c $(ATRAPA) \
	    $(W)/atmega328p/start.c
	$(AVR) -DCRC_TABLICA -o $(B)/atmega328p/profil_tab.elf profil.c $(ATRAPA) \
	    $(W)/atmega328p/start.c
	$(AVR) -o $(B)/atmega328p/zegar.elf zegar.c $(W)/atmega328p/start.c \
	    $(W)/atmega328p/tyk.c
	$(AVR) -Wno-unused-function -I../r33 -I../r34 -I../r35 \
	    -o $(B)/atmega328p/sygnaly.elf avr/sygnaly.c

PIC := $(XC8) $(I)
pic18f45k22:
	for p in $(PROSTE) profil profil_pin profil_tab zegar; do \
	    mkdir -p $(B)/pic18f45k22/$$p; done
	for p in $(PROSTE); do $(PIC) -o $(B)/pic18f45k22/$$p/$$p.hex $$p.c \
	    $(W)/pic18f45k22/start.c || exit 1; done
	$(PIC) -o $(B)/pic18f45k22/profil/profil.hex profil.c $(ATRAPA) \
	    $(W)/pic18f45k22/start.c
	$(PIC) -DPOMIAR_PINEM -o $(B)/pic18f45k22/profil_pin/profil_pin.hex profil.c $(ATRAPA) \
	    $(W)/pic18f45k22/start.c
	$(PIC) -DCRC_TABLICA -o $(B)/pic18f45k22/profil_tab/profil_tab.hex profil.c $(ATRAPA) \
	    $(W)/pic18f45k22/start.c
	$(PIC) -o $(B)/pic18f45k22/zegar/zegar.hex zegar.c \
	    $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c

ARM := $(ARMCC) $(I)
bluepill:
	mkdir -p $(B)/bluepill
	for p in $(PROSTE); do $(ARM) -o $(B)/bluepill/$$p.elf $$p.c \
	    $(ARMPLIKI) $(W)/bluepill/wektory_irq.c -lgcc || exit 1; done
	$(ARM) -o $(B)/bluepill/profil.elf profil.c $(ATRAPA) $(ARMPLIKI) \
	    $(W)/bluepill/wektory_irq.c -lgcc
	$(ARM) $(PIN) -o $(B)/bluepill/profil_pin.elf profil.c $(ATRAPA) $(ARMPLIKI) \
	    $(W)/bluepill/wektory_irq.c -lgcc
	$(ARM) -DCRC_TABLICA -o $(B)/bluepill/profil_tab.elf profil.c $(ATRAPA) $(ARMPLIKI) \
	    $(W)/bluepill/wektory_irq.c -lgcc
	$(ARM) -o $(B)/bluepill/zegar.elf zegar.c $(ARMPLIKI) $(W)/bluepill/tyk.c -lgcc

# Narzędzia na PC. avr_probki łączy się z biblioteką symulatora simavr (-> Dodatek I).
pc:
	mkdir -p $(B)/pc
	gcc -O2 -Wall -Wextra -o $(B)/pc/objawy pc/objawy.c -lm
	gcc -O2 -Wall -Wextra -o $(B)/pc/rozbierz pc/rozbierz.c
	gcc -O2 -Wall -Wextra -o $(B)/pc/avr_probki pc/avr_probki.c \
	    -I/usr/include/simavr -lsimavr -lelf

czysto:
	rm -rf $(B)
