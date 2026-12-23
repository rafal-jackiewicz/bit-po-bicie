# Rozdział 22: program "rdzen" tylko dla 8051 (STC8H8K64U, kompilator SDCC).
#   make            – wszystko          make czysto – usuń wyniki
W      := ../wspolne
B      := build
SDCC   := sdcc -mmcs51

.PHONY: all stc8h czysto
all: stc8h

stc8h:
	mkdir -p $(B)/stc8h
	$(SDCC) -I$(W) -I$(W)/stc8h -c -o $(B)/stc8h/start.rel $(W)/stc8h/start.c
	$(SDCC) -I$(W) -I$(W)/stc8h -o $(B)/stc8h/rdzen.ihx rdzen.c $(B)/stc8h/start.rel

czysto:
	rm -rf $(B)
