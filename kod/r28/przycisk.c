/* Rozdział 28.11: drgania styków.
   Część 1 (bez sprzętu): oba filtry dostają zapisany ciąg próbek; wynik idzie na UART.
   Część 2 (na płytce): przycisk z plytka.h. Młodsza połowa linijki diod liczy naciśnięcia
   po filtracji (próbka co 5 ms), starsza połowa liczy zbocza sygnału surowego. */
#include <stdint.h>
#include "start.h"
#include "tyk.h"
#include "pamiec.h"
#include "plytka.h"
#include "drgania.h"

/* Zapisany przebieg: 1 = styk zwarty. Naciśnięcie z drganiami, zwolnienie z drganiami,
   na końcu pojedyncze zakłócenie. */
static const W_FLASH char przebieg[] = "0000101101111111111101001000000000100000";

static volatile uint8_t tykniecia;          /* zwiększane w przerwaniu co 1 ms */

void tyk_przerwanie(void)
{
    tykniecia++;
}

static void wyslij_liczbe(uint8_t x)        /* 0–99 dziesiętnie */
{
    if (x >= 10) {
        wyslij_znak((char)('0' + x / 10));
    }
    wyslij_znak((char)('0' + x % 10));
}

static void proba(void)
{
    filtr_licznik_t fl = { 0, 0 };
    filtr_przesuwny_t fp = { 0, 0 };
    uint8_t i, x, y, poprzedni_x = 0, poprzedni_y = 0, zbocza_x = 0, zbocza_y = 0;

    wyslij_tekst("wejscie:   ");
    for (i = 0; przebieg[i]; i++) {
        wyslij_znak(przebieg[i]);
    }
    wyslij_tekst("\r\nlicznik:   ");
    for (i = 0; przebieg[i]; i++) {
        x = (uint8_t)(przebieg[i] - '0');
        y = filtr_licznik(&fl, x);
        wyslij_znak((char)('0' + y));
        zbocza_x += (uint8_t)((x ^ poprzedni_x) & x);       /* zbocze narastające: było 0, jest 1 */
        zbocza_y += (uint8_t)((y ^ poprzedni_y) & y);
        poprzedni_x = x;
        poprzedni_y = y;
    }
    wyslij_tekst("\r\nprzesuwny: ");
    for (i = 0; przebieg[i]; i++) {
        wyslij_znak((char)('0' + filtr_przesuwny(&fp, (uint8_t)(przebieg[i] - '0'))));
    }
    wyslij_tekst("\r\nnacisniecia: surowe ");
    wyslij_liczbe(zbocza_x);
    wyslij_tekst(", po filtrze ");
    wyslij_liczbe(zbocza_y);
    wyslij_tekst("\r\n");
}

int main(void)
{
    filtr_przesuwny_t filtr = { 0, 0 };
    uint8_t surowy, poprzedni_surowy = 0, stan, poprzedni_stan = 0;
    uint8_t ostatni_tyk = 0, teraz, licznik_surowy = 0, licznik_filtr = 0;

    start_init();
    proba();

    PRZYCISK_INIT();
    czekaj_ms(1);                                           /* podciąganie ładuje pojemność linii */
    tyk_init();
    for (;;) {
        surowy = PRZYCISK_WCISNIETY();                      /* odczyt tak często, jak się da */
        if (surowy && !poprzedni_surowy) {
            licznik_surowy++;
        }
        poprzedni_surowy = surowy;

        teraz = tykniecia;                                  /* jeden bajt: odczyt atomowy */
        if ((uint8_t)(teraz - ostatni_tyk) >= 5) {          /* minęło 5 ms (-> 16.5) */
            ostatni_tyk = teraz;
            stan = filtr_przesuwny(&filtr, surowy);
            if (stan && !poprzedni_stan) {
                licznik_filtr++;
            }
            poprzedni_stan = stan;
            pokaz_bajt((uint8_t)((licznik_surowy << 4) | (licznik_filtr & 0x0F)));
        }
    }
}
