/* Rozdział 29.4: krótka obsługa przerwania i flaga dla pętli głównej.
   Procedury obsługi tylko kasują flagę sprzętową i ustawiają bit w bajcie zdarzeń.
   Całą pracę (tu: liczenie i wypisywanie) wykonuje pętla główna. */
#include <stdint.h>
#include "start.h"
#include "zrodla.h"

#define ZDARZENIE_1     0x01
#define ZDARZENIE_2     0x02

static volatile uint8_t zdarzenia;      /* wspólny bajt: przerwania ustawiają, pętla pobiera */

OBSLUGA_1
{
    KASUJ_1();                          /* najpierw flaga sprzętowa */
    zdarzenia |= ZDARZENIE_1;           /* potem wiadomość dla pętli głównej */
}

OBSLUGA_2
{
    KASUJ_2();
    zdarzenia |= ZDARZENIE_2;
}

static uint8_t pobierz_zdarzenia(void)  /* odczytaj i wyzeruj jako jedna czynność (-> 17.8) */
{
    sekcja_t s;
    uint8_t z;

    SEKCJA_START(s);
    z = zdarzenia;
    zdarzenia = 0;
    SEKCJA_KONIEC(s);
    return z;
}

static void wyslij_liczbe(uint16_t x)    /* liczba dziesiętnie, bez zer wiodących */
{
    char cyfry[5];
    uint8_t ile = 0;

    do {
        cyfry[ile++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (ile > 0) {
        wyslij_znak(cyfry[--ile]);
    }
}

int main(void)
{
    uint8_t krok, z, n1 = 0, n2 = 0;

    start_init();
    ZRODLA_INIT();
    PRZERWANIA_WLACZ();
    for (krok = 0; krok < 12; krok++) {
        WYZWOL_1();                     /* w każdym kroku zgłasza się źródło 1 */
        if (krok % 3 == 0) {
            WYZWOL_2();                 /* a co trzeci krok także źródło 2 */
        }
        czekaj_ms(0);
        z = pobierz_zdarzenia();
        if (z & ZDARZENIE_1) {
            n1++;
        }
        if (z & ZDARZENIE_2) {
            n2++;
        }
    }
    wyslij_tekst("zrodlo 1: ");
    wyslij_liczbe(n1);
    wyslij_tekst(", zrodlo 2: ");
    wyslij_liczbe(n2);
    wyslij_tekst("\r\n");
    for (;;) {
    }
}
