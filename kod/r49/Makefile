# Rozdział 49: maszyny stanów.
#   make            – wszystko          make czysto – usuń wyniki
# rachunki (49.1–49.4), wejscia (49.5–49.6), ramki (49.7) – wydruki rozdziału;
# uklad (49.8) – sześć automatów w pętli głównej z przerwaniem 1 ms; koszt – czasy funkcji.
# pc/ – testy na PC; rozmiary.sh – rozmiar kodu czterech zapisów funkcji przejścia (49.3).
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
BEZ_TYK  := rachunki wejscia ramki
Z_TYK    := uklad koszt
# koszt.c porównuje osiem filtrów bitowych z filtrem z rozdziału 28
R28    := -I../r28

.PHONY: all stc8h atmega328p pic18f45k22 bluepill pc czysto
all: stc8h atmega328p pic18f45k22 bluepill

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/tyk.rel $(W)/stc8h/tyk.c
	for p in $(BEZ_TYK); do $(SDCC) -I$(W) -I$(W)/stc8h \
	    -o $(B)/stc8h/$$p.ihx $$p.c $(B)/stc8h/start.rel || exit 1; done
	for p in $(Z_TYK); do $(SDCC) -I$(W) -I$(W)/stc8h $(R28) -o $(B)/stc8h/$$p.ihx $$p.c \
	    $(B)/stc8h/start.rel $(B)/stc8h/tyk.rel || exit 1; done

atmega328p:
	mkdir -p $(B)/atmega328p
	for p in $(BEZ_TYK); do $(AVRCC) -I$(W) -o $(B)/atmega328p/$$p.elf $$p.c \
	    $(W)/atmega328p/start.c || exit 1; done
	for p in $(Z_TYK); do $(AVRCC) -I$(W) $(R28) -o $(B)/atmega328p/$$p.elf $$p.c \
	    $(W)/atmega328p/start.c $(W)/atmega328p/tyk.c || exit 1; done

pic18f45k22:
	for p in $(BEZ_TYK) $(Z_TYK); do mkdir -p $(B)/pic18f45k22/$$p; done
	for p in $(BEZ_TYK); do $(XC8) -I$(W) -o $(B)/pic18f45k22/$$p/$$p.hex \
	    $$p.c $(W)/pic18f45k22/start.c || exit 1; done
	for p in $(Z_TYK); do $(XC8) -I$(W) $(R28) -o $(B)/pic18f45k22/$$p/$$p.hex $$p.c \
	    $(W)/pic18f45k22/start.c $(W)/pic18f45k22/tyk.c || exit 1; done

bluepill:
	mkdir -p $(B)/bluepill
	for p in $(BEZ_TYK); do $(ARMCC) -I$(W) -o $(B)/bluepill/$$p.elf $$p.c $(ARMPLIKI) \
	    $(W)/bluepill/wektory_irq.c -lgcc || exit 1; done
	for p in $(Z_TYK); do $(ARMCC) -I$(W) $(R28) -o $(B)/bluepill/$$p.elf $$p.c $(ARMPLIKI) \
	    $(W)/bluepill/tyk.c -lgcc || exit 1; done

# Testy na PC: przeglądy pełne i losowe, z kontrolą dostępu do pamięci
pc:
	mkdir -p $(B)/pc
	gcc -O2 -Wall -Wextra -fsanitize=address,undefined -I$(W) -o $(B)/pc/testy pc/testy.c
	$(B)/pc/testy

czysto:
	rm -rf $(B)
