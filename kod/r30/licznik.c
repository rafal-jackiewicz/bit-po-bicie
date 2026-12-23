/* Rozdział 30.6: licznik systemowy. Przerwanie okresowe co 1 ms zwiększa licznik milisekund,
   pętla główna odczytuje go w sekcji krytycznej i prowadzi dwa timery programowe (-> 16.7).
   Wydruk zależy tylko od liczby przerwań, więc jest taki sam na każdym układzie. */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"
#include "czas.h"
#include "okres.h"

static volatile uint32_t licznik_ms;    /* czas od startu; przewija się po 49,7 doby */

void okres_przerwanie(void)             /* wykonuje się w przerwaniu, co 1 ms */
{
    licznik_ms++;
}

static uint32_t czas_ms(void)           /* odczyt czterech bajtów jako jedna czynność (-> 17.4) */
{
    sekcja_t s;
    uint32_t t;

    SEKCJA_START(s);
    t = licznik_ms;
    SEKCJA_KONIEC(s);
    return t;
}

int main(void)
{
    timer_prog_t ta, tb;
    uint16_t teraz;
    uint8_t ile_a = 0;

    start_init();
    okres_init();
    PRZERWANIA_WLACZ();

    teraz = (uint16_t)czas_ms();
    timer_ustaw(&ta, teraz, 100);       /* zadanie A co 100 ms */
    timer_ustaw(&tb, teraz, 250);       /* zadanie B co 250 ms */
    while (ile_a < 10) {
        teraz = (uint16_t)czas_ms();    /* młodsze 16 bitów wystarcza timerom programowym */
        if (timer_minal(&ta, teraz)) {
            wyslij_znak('A');
            ile_a++;
        }
        if (timer_minal(&tb, teraz)) {
            wyslij_znak('B');
        }
    }
    wyslij_tekst("\r\nsekund: ");
    wyslij_znak((char)('0' + (uint8_t)(czas_ms() / 1000UL)));
    wyslij_tekst("\r\n");
    while (1) {
    }
}
