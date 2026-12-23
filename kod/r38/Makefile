# Rozdział 38: watchdog, uśpienie, bilans energii.
#   make            – wszystko          make czysto – usuń wyniki
# rachunki (bez sprzętu), nadzor, uspienie – cztery układy;
# bluepill_wwdg, bluepill_standby, ch552_nadzor – tylko kompilacja.
# PIC18: nadzor i uspienie wymagają watchdoga w bitach konfiguracyjnych (-DSTART_WATCHDOG).
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
PROGRAMY     := rachunki nadzor uspienie

SDCC   := sdcc -mmcs51
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

.PHONY: all stc8h ch552 atmega328p pic18f45k22 bluepill czysto
all: stc8h ch552 atmega328p pic18f45k22 bluepill

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	for p in $(PROGRAMY); do \
	    $(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/$$p.ihx $$p.c $(B)/stc8h/start.rel || exit 1; done

ch552:
	mkdir -p $(B)/ch552
	$(SDCC) -I$(W) -I$(W)/ch552 -o $(B)/ch552/ch552_nadzor.ihx ch552_nadzor.c

atmega328p:
	mkdir -p $(B)/atmega328p
	for p in $(PROGRAMY); do \
	    $(AVRCC) -I$(W) -o $(B)/atmega328p/$$p.elf $$p.c $(W)/atmega328p/start.c || exit 1; \
	    avr-objcopy -O ihex $(B)/atmega328p/$$p.elf $(B)/atmega328p/$$p.hex; done

pic18f45k22:
	mkdir -p $(B)/pic18f45k22/rachunki
	$(XC8) -I$(W) -o $(B)/pic18f45k22/rachunki/rachunki.hex rachunki.c $(W)/pic18f45k22/start.c
	for p in nadzor uspienie; do mkdir -p $(B)/pic18f45k22/$$p; \
	    $(XC8) -DSTART_WATCHDOG -I$(W) -o $(B)/pic18f45k22/$$p/$$p.hex $$p.c $(W)/pic18f45k22/start.c || exit 1; done

bluepill:
	mkdir -p $(B)/bluepill
	for p in $(PROGRAMY) bluepill_wwdg bluepill_standby; do \
	    $(ARMCC) -I$(W) -o $(B)/bluepill/$$p.elf $$p.c $(W)/bluepill/start.c \
	        $(W)/bluepill/start_rdzenia.c $(W)/bluepill/wektory_irq.c -lgcc || exit 1; \
	    arm-none-eabi-objcopy -O binary $(B)/bluepill/$$p.elf $(B)/bluepill/$$p.bin; done

czysto:
	rm -rf $(B)
