/* Rozdział 52.6: najmniejszy przykład błędu SDCC 4.0.0 (mcs51) znalezionego przy przenoszeniu
   64-bitowego wzoru na ciśnienie. Przy dodawaniu stałej 64-bitowej do zmiennej kompilator
   bierze ze stałej tylko młodsze 32 bity. Ta sama stała w zmiennej daje wynik poprawny.
       sdcc -mmcs51 --model-large -I../wspolne -I../wspolne/stc8h sdcc_stala64.c \
            start.rel -l liblonglong
   Oczekiwany wydruk (taki daje avr-gcc, XC8, arm-none-eabi-gcc i gcc na PC):
       0000800000000005
       0000800000000005
   SDCC 4.0.0 w pierwszym wierszu wypisuje 0000000000000005. */
#include <stdint.h>
#include "start.h"

static int64_t piec = 5;
static int64_t stala = 140737488355328LL;       /* 2^47 */

static void wyslij_hex64(int64_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    uint8_t i;

    for (i = 0; i < 8U; i++) {
        uint8_t bajt = (uint8_t)((uint64_t)x >> 56);

        wyslij_znak(cyfry[bajt >> 4]);
        wyslij_znak(cyfry[bajt & 0x0FU]);
        x = (int64_t)((uint64_t)x << 8);
    }
    wyslij_tekst("\r\n");
}

int main(void)
{
    int64_t wynik;

    start_init();
    wynik = 140737488355328LL + piec;           /* stała w wyrażeniu: źle */
    wyslij_hex64(wynik);
    wynik = stala + piec;                       /* stała w zmiennej: dobrze */
    wyslij_hex64(wynik);
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
