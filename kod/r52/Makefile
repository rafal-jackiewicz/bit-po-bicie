# Rozdział 52: własny protokół i sterownik układu zewnętrznego.
#   make            – wszystko          make czysto – usuń wyniki          make pc – testy na PC
# wezel          – program urządzenia: UART, przerwanie 1 ms, czujnik BMP280 przez I2C
# wezel_spi      – to samo z czujnikiem przez SPI (inny jest tylko plik magistrali)
# przebieg       – próba węzła w czasie wirtualnym, z atrapą magistrali i planem ramek
# rachunki       – wydruki 52.1–52.4;  struktura – rozmiar i bajty struktury (52.2)
# koszt          – czasy rachunków i obsługi ramki (52.6)
CMSIS  ?= $(HOME)/opt/cmsis
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
W      := ../wspolne
B      := build
I      := -I. -I$(W) -I../r42 -I../r33 -I../r34 -I../r35

SDCC   := sdcc -mmcs51 --model-large --stack-auto
AVRCC  := avr-gcc -mmcu=atmega328p -Os -Wall
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1
ARMCC  := arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -Wall -ffreestanding -nostdlib \
          -DSTM32F103xB -I$(CMSIS)/cmsis_core/CMSIS/Core/Include \
          -I$(CMSIS)/cmsis_device_f1/Include \
          -T $(W)/bluepill/bluepill.ld
ARMPLIKI := $(W)/bluepill/start.c $(W)/bluepill/start_rdzenia.c
MODELOWE := rachunki przebieg
# uart.h, i2c.h i spi.h mają też funkcje, których węzeł nie używa
BEZ    := -Wno-unused-function

.PHONY: all stc8h atmega328p pic18f45k22 bluepill pc czysto
all: stc8h atmega328p pic18f45k22 bluepill

# SDCC 4.0 nie dołącza sam biblioteki działań 64-bitowych (-l liblonglong), a jego konsolidator
# nie zwraca błędu, gdy program nie mieści się w pamięci: sprawdzamy pliki .mem.
# Źródła dla SDCC przygotowuje skrypt przytnij.sh (-> 50.5): kopia bez słowa inline.
H   := $(B)/stc8h/h
S51 := $(SDCC) -I$(H) -I$(W) -I../r33 -I../r34 -I../r35 -I$(W)/stc8h
stc8h:
	mkdir -p $(B)/stc8h
	./przytnij.sh $(H)
	$(S51) -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(S51) -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	$(S51) -c -o $(B)/stc8h/atrapa.rel $(H)/magistrala/atrapa.c
	$(S51) -c -o $(B)/stc8h/i2c.rel $(H)/magistrala/bmp280_i2c.c
	$(S51) -c -o $(B)/stc8h/spi.rel $(H)/magistrala/bmp280_spi.c
	$(S51) -c -o $(B)/stc8h/sprzet.rel $(H)/sprzet/trzy_rodziny.c
	for p in $(MODELOWE); do $(S51) -o $(B)/stc8h/$$p.ihx $(H)/$$p.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/atrapa.rel -l liblonglong || exit 1; done
	$(S51) -o $(B)/stc8h/struktura.ihx $(H)/struktura.c $(B)/stc8h/start.rel
	$(S51) -o $(B)/stc8h/koszt.ihx $(H)/koszt.c $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel \
	    -l liblonglong
	$(S51) -o $(B)/stc8h/wezel.ihx $(H)/wezel.c $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel \
	    $(B)/stc8h/sprzet.rel $(B)/stc8h/i2c.rel
	$(S51) -o $(B)/stc8h/wezel_spi.ihx $(H)/wezel.c $(B)/stc8h/start.rel \
	    $(B)/stc8h/tyk.rel $(B)/stc8h/sprzet.rel $(B)/stc8h/spi.rel
	! grep -l ERROR $(B)/stc8h/*.mem

AVR := $(AVRCC) $(I)
atmega328p:
	mkdir -p $(B)/atmega328p
	for p in $(MODELOWE); do $(AVR) -o $(B)/atmega328p/$$p.elf $$p.c magistrala/atrapa.c \
	    $(W)/atmega328p/start.c || exit 1; done
	$(AVR) -o $(B)/atmega328p/struktura.elf struktura.c $(W)/atmega328p/start.c
	$(AVR) -o $(B)/atmega328p/koszt.elf koszt.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c
	$(AVR) $(BEZ) -o $(B)/atmega328p/wezel.elf wezel.c sprzet/trzy_rodziny.c \
	    magistrala/bmp280_i2c.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c
	$(AVR) $(BEZ) -o $(B)/atmega328p/wezel_spi.elf wezel.c sprzet/trzy_rodziny.c \
	    magistrala/bmp280_spi.c $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c

PIC := $(XC8) $(I)
pic18f45k22:
	for p in $(MODELOWE) struktura koszt wezel wezel_spi; do \
	    mkdir -p $(B)/pic18f45k22/$$p; done
	for p in $(MODELOWE); do $(PIC) -o $(B)/pic18f45k22/$$p/$$p.hex $$p.c \
	    magistrala/atrapa.c $(W)/pic18f45k22/start.c || exit 1; done
	$(PIC) -o $(B)/pic18f45k22/struktura/struktura.hex struktura.c $(W)/pic18f45k22/start.c
	$(PIC) -o $(B)/pic18f45k22/koszt/koszt.hex koszt.c \
	    $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c
	$(PIC) -o $(B)/pic18f45k22/wezel/wezel.hex wezel.c sprzet/pic18f45k22.c \
	    magistrala/bmp280_i2c.c $(W)/pic18f45k22/start.c
	$(PIC) -o $(B)/pic18f45k22/wezel_spi/wezel_spi.hex wezel.c sprzet/pic18f45k22.c \
	    magistrala/bmp280_spi.c $(W)/pic18f45k22/start.c

ARM := $(ARMCC) $(I)
bluepill:
	mkdir -p $(B)/bluepill
	for p in $(MODELOWE); do $(ARM) -o $(B)/bluepill/$$p.elf $$p.c magistrala/atrapa.c \
	    $(ARMPLIKI) $(W)/bluepill/wektory_irq.c -lgcc || exit 1; done
	$(ARM) -o $(B)/bluepill/struktura.elf struktura.c $(ARMPLIKI) \
	    $(W)/bluepill/wektory_irq.c -lc -lgcc
	$(ARM) -o $(B)/bluepill/koszt.elf koszt.c $(ARMPLIKI) $(W)/bluepill/tyk.c -lgcc
	$(ARM) $(BEZ) -o $(B)/bluepill/wezel.elf wezel.c sprzet/trzy_rodziny.c \
	    magistrala/bmp280_i2c.c $(ARMPLIKI) $(W)/bluepill/tyk.c $(W)/bluepill/wektory_irq.c -lgcc
	$(ARM) $(BEZ) -o $(B)/bluepill/wezel_spi.elf wezel.c sprzet/trzy_rodziny.c \
	    magistrala/bmp280_spi.c $(ARMPLIKI) $(W)/bluepill/tyk.c $(W)/bluepill/wektory_irq.c -lgcc

# Testy na PC: sterownik i protokół z atrapą magistrali, z kontrolą dostępu do pamięci
pc:
	mkdir -p $(B)/pc
	gcc -O2 -Wall -Wextra -fsanitize=address,undefined -Ipc -I. -I$(W) -I../r42 \
	    -o $(B)/pc/testy pc/testy.c magistrala/atrapa.c -lm
	$(B)/pc/testy

czysto:
	rm -rf $(B)
