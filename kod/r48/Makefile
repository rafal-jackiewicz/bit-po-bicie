# Rozdział 48: liczba <-> tekst bez printf.
#   make            – wszystko          make czysto – usuń wyniki
# rachunki (48.2–48.5), wejscie (48.6), ekran (48.7, model sterownika HD44780) – wydruki rozdziału;
# koszt – czasy funkcji; sprzet – prawdziwy wyświetlacz (tylko kompilacja); cztery układy.
# pc/ – testy na PC; rozmiary.sh – rozmiar kodu z printf i bez (48.1).
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build

SDCC   := sdcc -mmcs51 --model-large --stack-auto
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include \
          -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld
ARMPLIKI := $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c
# koszt.c woła sprintf(): biblioteka newlib-nano, zaślepki funkcji systemowych, początek sterty
ARMNANO := -nostartfiles --specs=nano.specs --specs=nosys.specs -Wl,--defsym=end=_ebss

.PHONY: all stc8h atmega328p pic18f45k22 bluepill pc czysto
all: stc8h atmega328p pic18f45k22 bluepill

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	for p in rachunki wejscie ekran sprzet; do $(SDCC) -I$(W) -I$(W)/stc8h \
	    -o $(B)/stc8h/$$p.ihx $$p.c $(B)/stc8h/start.rel || exit 1; done
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/koszt.ihx koszt.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel

atmega328p:
	mkdir -p $(B)/atmega328p
	for p in rachunki wejscie ekran sprzet; do $(AVRCC) -I$(W) -o $(B)/atmega328p/$$p.elf $$p.c \
	    $(W)/atmega328p/start.c || exit 1; done
	$(AVRCC) -I$(W) -o $(B)/atmega328p/koszt.elf koszt.c \
	    $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c

pic18f45k22:
	for p in rachunki wejscie ekran sprzet koszt; do mkdir -p $(B)/pic18f45k22/$$p; done
	for p in rachunki wejscie ekran sprzet; do $(XC8) -I$(W) -o $(B)/pic18f45k22/$$p/$$p.hex \
	    $$p.c $(W)/pic18f45k22/start.c || exit 1; done
	$(XC8) -I$(W) -o $(B)/pic18f45k22/koszt/koszt.hex koszt.c \
	    $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c

bluepill:
	mkdir -p $(B)/bluepill
	for p in rachunki wejscie ekran sprzet; do $(ARMCC) -nostdlib -I$(W) \
	    -o $(B)/bluepill/$$p.elf $$p.c $(ARMPLIKI) $(W)/bluepill/wektory_irq.c -lgcc || exit 1; done
	$(ARMCC) $(ARMNANO) -I$(W) -o $(B)/bluepill/koszt.elf koszt.c $(ARMPLIKI) $(W)/bluepill/tyk.c

# Testy na PC: pełne przeglądy, na które mikrokontroler potrzebowałby godzin
pc:
	mkdir -p $(B)/pc
	gcc -O2 -Wall -Wextra -o $(B)/pc/testy pc/testy.c
	$(B)/pc/testy

czysto:
	rm -rf $(B)
