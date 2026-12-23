# Rozdział 40: RTC i rachuba czasu.
#   make            – wszystko          make czysto – usuń wyniki
# rachunki (bez sprzętu), zegar (zegar programowy na przerwaniu 1 ms) – cztery układy;
# ds3231 (funkcje I2C z rozdziału 35) – cztery układy, tylko kompilacja;
# avr_timer2, pic_timer1, bluepill_rtc, f411_rtc – tylko kompilacja.
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
I2C    := ../r35
B      := build

SDCC   := sdcc -mmcs51 --model-large
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld
ARMPLIKI := $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c

.PHONY: all stc8h atmega328p pic18f45k22 bluepill czysto
all: stc8h atmega328p pic18f45k22 bluepill

# Rachunki kalendarzowe mają za dużo zmiennych na 128 bajtów wewnętrznej pamięci RAM 8051:
# w SDCC cały rozdział budujemy w modelu dużym (zmienne w xdata, -> 18.4)
stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/rachunki.ihx rachunki.c $(B)/stc8h/start.rel
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/zegar.ihx zegar.c $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel
	$(SDCC) -I$(W) -I$(W)/stc8h -I$(I2C) -o $(B)/stc8h/ds3231.ihx ds3231.c $(B)/stc8h/start.rel

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -I$(W) -o $(B)/atmega328p/rachunki.elf rachunki.c $(W)/atmega328p/start.c
	$(AVRCC) -I$(W) -o $(B)/atmega328p/zegar.elf zegar.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c
	$(AVRCC) -I$(W) -I$(I2C) -o $(B)/atmega328p/ds3231.elf ds3231.c $(W)/atmega328p/start.c
	$(AVRCC) -o $(B)/atmega328p/avr_timer2.elf avr_timer2.c

pic18f45k22:
	for p in rachunki zegar ds3231 pic_timer1; do mkdir -p $(B)/pic18f45k22/$$p; done
	$(XC8) -I$(W) -o $(B)/pic18f45k22/rachunki/rachunki.hex rachunki.c $(W)/pic18f45k22/start.c
	$(XC8) -I$(W) -o $(B)/pic18f45k22/zegar/zegar.hex zegar.c $(W)/pic18f45k22/start.c \
	    $(W)/pic18f45k22/tyk.c
	$(XC8) -I$(W) -I$(I2C) -o $(B)/pic18f45k22/ds3231/ds3231.hex ds3231.c $(W)/pic18f45k22/start.c
	$(XC8) -o $(B)/pic18f45k22/pic_timer1/pic_timer1.hex pic_timer1.c

bluepill:
	mkdir -p $(B)/bluepill
	for p in rachunki bluepill_rtc f411_rtc; do \
	    $(ARMCC) -I$(W) -o $(B)/bluepill/$$p.elf $$p.c $(ARMPLIKI) $(W)/bluepill/wektory_irq.c \
	        -lgcc || exit 1; done
	$(ARMCC) -I$(W) -I$(I2C) -o $(B)/bluepill/ds3231.elf ds3231.c $(ARMPLIKI) \
	    $(W)/bluepill/wektory_irq.c -lgcc
	$(ARMCC) -I$(W) -o $(B)/bluepill/zegar.elf zegar.c $(ARMPLIKI) $(W)/bluepill/tyk.c -lgcc

czysto:
	rm -rf $(B)
