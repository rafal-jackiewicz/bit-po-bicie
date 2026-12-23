# Rozdział 2: buduje "hello, LED" i przykład zestawu startowego dla wszystkich układów.
#   make            – wszystko          make czysto – usuń wyniki
# Ścieżki narzędzi można zmienić w wierszu poleceń, np.  make CMSIS=/inna/sciezka
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build

SDCC   := sdcc -mmcs51
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld

.PHONY: all stc8h ch552 atmega328p pic18f45k22 bluepill narzedzia czysto
all: stc8h ch552 atmega328p pic18f45k22 bluepill

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W)/stc8h -o $(B)/stc8h/hello.ihx stc8h/hello.c
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -o $(B)/stc8h/zestaw.ihx zestaw.c $(B)/stc8h/start.rel

ch552:
	mkdir -p $(B)/ch552
	$(SDCC) -I$(W)/ch552 -o $(B)/ch552/hello.ihx ch552/hello.c
	sdobjcopy -I ihex -O binary $(B)/ch552/hello.ihx $(B)/ch552/hello.bin

atmega328p:
	mkdir -p $(B)/atmega328p
	$(AVRCC) -o $(B)/atmega328p/hello.elf atmega328p/hello.c
	$(AVRCC) -I$(W) -o $(B)/atmega328p/zestaw.elf zestaw.c $(W)/atmega328p/start.c
	avr-objcopy -O ihex $(B)/atmega328p/hello.elf $(B)/atmega328p/hello.hex
	avr-objcopy -O ihex $(B)/atmega328p/zestaw.elf $(B)/atmega328p/zestaw.hex

pic18f45k22:
	mkdir -p $(B)/pic18f45k22/h $(B)/pic18f45k22/z
	$(XC8) -o $(B)/pic18f45k22/h/hello.hex pic18f45k22/hello.c
	$(XC8) -I$(W) -o $(B)/pic18f45k22/z/zestaw.hex zestaw.c $(W)/pic18f45k22/start.c

bluepill:
	mkdir -p $(B)/bluepill
	$(ARMCC) -o $(B)/bluepill/hello.elf bluepill/hello.c $(W)/bluepill/start_rdzenia.c
	$(ARMCC) -I$(W) -o $(B)/bluepill/zestaw.elf zestaw.c $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c
	arm-none-eabi-objcopy -O binary $(B)/bluepill/hello.elf $(B)/bluepill/hello.bin
	arm-none-eabi-objcopy -O binary $(B)/bluepill/zestaw.elf $(B)/bluepill/zestaw.bin

# Narzędzie śledzące porty ATmega328P w symulatorze (wymaga biblioteki simavr)
narzedzia:
	mkdir -p $(B)
	gcc -O2 -o $(B)/avr_slad ../narzedzia/avr_slad.c -I/usr/include/simavr -lsimavr -lelf

czysto:
	rm -rf $(B)
