# Rozdział 28: GPIO – programy "piny", "klawiatura", "wyswietlacz" i "przycisk" dla czterech układów.
#   make            – wszystko          make czysto – usuń wyniki
#   make nowe-avr   – przykład dla nowych AVR (wymaga pakietów układów)
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
PROGRAMY     := piny klawiatura wyswietlacz
PROGRAMY_TYK := przycisk

SDCC   := sdcc -mmcs51
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

.PHONY: all stc8h atmega328p pic18f45k22 bluepill nowe-avr czysto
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

# Nowe AVR (rozdział 28.10): poza celem "all", bo wymaga pakietów układów Microchipa
# rozpakowanych do ~/opt/dfp (Dodatek I). Każdy wpis to: układ:pakiet
PAKIETY ?= $(HOME)/opt/dfp
NOWE    := attiny3217:ATtiny_DFP atmega4809:ATmega_DFP avr128da48:AVR-Dx_DFP
nowe-avr:
	mkdir -p $(B)/nowe
	for w in $(NOWE); do u=$${w%%:*}; p=$${w##*:}; \
	    avr-gcc -mmcu=$$u -B $(PAKIETY)/$$p/gcc/dev/$$u -I $(PAKIETY)/$$p/include -Os -Wall \
	        -o $(B)/nowe/$$u.elf nowe_avr.c || exit 1; done

czysto:
	rm -rf $(B)
