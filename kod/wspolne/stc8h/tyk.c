/* Przerwanie co 1 ms – STC8H8K64U: Timer 0 (zegar 24 MHz / 12 = 2 MHz, 2000 zliczeń).
   Uwaga: symulator s51 modeluje klasyczny 8051, w którym tryb 0 to licznik 13-bitowy
   bez przeładowania; tyknięcie trwa tam 8192 cykle, czyli 4,096 ms (-> 53.1, 53.3). */
#include "stc8h.h"
#include "tyk.h"

void tyk_init(void)
{
    TR0 = 0;
    TMOD &= 0xF0;           /* Timer 0: 16 bitów z automatycznym przeładowaniem */
    TL0 = 0x30;             /* 65536 - 2000 = 0xF830 */
    TH0 = 0xF8;
    TF0 = 0;
    ET0 = 1;                /* zezwól na przerwanie Timera 0 */
    TR0 = 1;
    EA = 1;                 /* włącz przerwania */
}

void tyk_obsluga(void) __interrupt(1)       /* wektor 1: przepełnienie Timera 0 */
{
    tyk_przerwanie();       /* flagę TF0 sprzęt kasuje sam przy wejściu do obsługi */
}
