# Rozdział 24: program "rdzen" tylko dla PIC18F45K22 (XC8).
#   make            – zbuduj            make czysto – usuń wyniki
W      := ../wspolne
B      := build
DFP    ?= $(HOME)/opt/dfp/PIC18F-K_DFP/xc8
XC8    := xc8-cc -mcpu=18F45K22 -mdfp=$(DFP) -O1

.PHONY: all pic18f45k22 czysto
all: pic18f45k22

pic18f45k22:
	mkdir -p $(B)/pic18f45k22/rdzen
	$(XC8) -I$(W) -o $(B)/pic18f45k22/rdzen/rdzen.hex rdzen.c $(W)/pic18f45k22/start.c

czysto:
	rm -rf $(B)
