/* Rozdział 47.4: nadajnik i odbiornik kodu Manchester na przerwaniu timera.
   Przerwanie co 1 ms; połówka bitu trwa 4 ms (125 bitów na sekundę). Nadajnik wystawia
   kolejne połówki na "linię", odbiornik mierzy odstępy między jej zboczami i oddaje je
   pętli głównej przez bufor kołowy (-> 16.3). Linia jest tu zmienną; w urządzeniu nadajnik
   pisałby do pinu, a odstępy mierzyłoby przechwytywanie timera (-> 31.3). */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "bufor.h"
#include "manchester.h"

#define POLOWKA_MS  4U              /* czas połówki bitu w przerwaniach */
#define BITOW       17U             /* bit startu (jedynka) i 16 bitów danych */
#define RAMEK       4U

static volatile uint8_t linia;      /* stan linii: w spoczynku 0 */
static volatile uint32_t nad_ramka; /* bity do nadania, najstarszy pierwszy */
static volatile uint8_t nad_polowek;/* ile połówek zostało do nadania; 0 = nadajnik wolny */
static volatile uint8_t tyki;       /* licznik przerwań; jeden bajt: odczyt atomowy (-> 17.3) */
static bufor_t odstepy;             /* odstępy między zboczami w milisekundach, najwyżej 255 */

void tyk_przerwanie(void)           /* wykonuje się w przerwaniu, co 1 ms */
{
    static uint8_t dzielnik, poprzednia, od_zbocza;
    uint8_t bit, nr;

    tyki++;
    /* --- nadajnik: co 4 ms następna połówka --- */
    if (++dzielnik >= POLOWKA_MS) {
        dzielnik = 0;
        if (nad_polowek) {
            nr = (uint8_t)((uint8_t)(2U * BITOW) - nad_polowek);    /* numer połówki od 0 */
            bit = (uint8_t)((nad_ramka >> (BITOW - 1U - (nr >> 1))) & 1UL);
            linia = (uint8_t)((nr & 1U) ? bit : !bit);  /* jedynka: połówki 0, 1 */
            nad_polowek--;
        } else {
            linia = 0;
        }
    }
    /* --- odbiornik: każda zmiana stanu linii to zbocze --- */
    if (od_zbocza < 255U) {
        od_zbocza++;                /* nasycenie: długa cisza to 255 (-> 4.11) */
    }
    if (linia != poprzednia) {
        poprzednia = linia;
        (void)bufor_wstaw(&odstepy, od_zbocza);
        od_zbocza = 0;
    }
}

static void nadaj(uint16_t dane)
{
    sekcja_t s;

    SEKCJA_START(s);                /* 32 bity i licznik: zmieniamy razem (-> 17.6) */
    nad_ramka = 0x10000UL | dane;
    nad_polowek = (uint8_t)(2U * BITOW);
    SEKCJA_KONIEC(s);
}

static void odczekaj(uint8_t ms)    /* cisza na linii; czekaj_ms() jest już zajęte (-> tyk.h) */
{
    uint8_t start = tyki;

    while ((uint8_t)(tyki - start) < ms) {      /* różnica modulo 256 (-> 16.5) */
    }
}

int main(void)
{
    static const uint16_t proby[RAMEK] = { 0x0000U, 0xFFFFU, 0xA5C3U, 0x1234U };
    static uint16_t odebrane[RAMEK];
    static uint8_t wyniki[RAMEK];
    man_dek_t d;
    uint8_t nr, odstep, w_ramce, stan;

    start_init();
    bufor_init(&odstepy);
    tyk_init();
    PRZERWANIA_WLACZ();
    for (nr = 0; nr < RAMEK; nr++) {
        odczekaj(40);               /* przerwa między ramkami: co najmniej 4 połówki */
        nadaj(proby[nr]);
        w_ramce = 0;
        wyniki[nr] = 0;
        d.ile = 0;
        while (nad_polowek || !bufor_pusty(&odstepy)) {
            if (!bufor_pobierz(&odstepy, &odstep)) {
                continue;
            }
            if (!w_ramce) {
                if (odstep >= 4U * POLOWKA_MS) {    /* zbocze po ciszy: środek bitu startu */
                    man_start(&d, POLOWKA_MS, 1);
                    w_ramce = 1;
                }
                continue;
            }
            stan = man_zbocze(&d, odstep);
            if (stan == MAN_BLAD) {
                w_ramce = 0;
            } else if (d.ile == BITOW) {
                odebrane[nr] = (uint16_t)d.dane;
                wyniki[nr] = 1;
                w_ramce = 0;
            }
        }
    }
    wyslij_tekst("kolumny: nadane, odebrane, ocena\r\n");
    for (nr = 0; nr < RAMEK; nr++) {
        wyslij_tekst("  ");
        wyslij_hex8((uint8_t)(proby[nr] >> 8));
        wyslij_hex8((uint8_t)proby[nr]);
        wyslij_tekst("  ");
        wyslij_hex8((uint8_t)(odebrane[nr] >> 8));
        wyslij_hex8((uint8_t)odebrane[nr]);
        wyslij_tekst(wyniki[nr] ? "  dobra\r\n" : "  blad\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
