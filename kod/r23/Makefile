# Rozdział 23: program "rdzen" tylko dla AVR (ATmega328P, avr-gcc) oraz test dla komputera PC.
#   make            – wszystko          make czysto – usuń wyniki
W      := ../wspolne
B      := build
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall

.PHONY: all atmega328p pc czysto
all: atmega328p pc

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -I$(W) -o $(B)/atmega328p/rdzen.elf rdzen.c $(W)/atmega328p/start.c
	avr-objcopy -O ihex $(B)/atmega328p/rdzen.elf $(B)/atmega328p/rdzen.hex

pc:
	mkdir -p $(B)/pc
	gcc -Wall -Wextra -o $(B)/pc/fuse pc/fuse.c
	$(B)/pc/fuse

czysto:
	rm -rf $(B)
