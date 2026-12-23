/* Rozdział 40.6: zegar programowy. Przerwanie timera co 1 ms odlicza sekundy, pętla główna
   zamienia licznik sekund na datę. Start tuż przed północą 28 lutego 2024 r.
   Wydruk zależy tylko od liczby przerwań, więc jest taki sam na każdym układzie. */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"
#include "tyk.h"
#include "liczby.h"
#include "kalendarz.h"

#define TYKNIEC_NA_SEKUNDE  1000U

static volatile uint32_t sekundy;       /* czas uniksowy */
static volatile uint8_t nowa_sekunda;   /* flaga dla pętli głównej */
static uint16_t tykniecia;              /* używa tylko przerwanie */

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    if (++tykniecia >= TYKNIEC_NA_SEKUNDE) {
        tykniecia = 0;
        sekundy++;
        nowa_sekunda = 1;
    }
}

static uint32_t czas(void)              /* cztery bajty odczytane jako całość (-> 17.4) */
{
    sekcja_t s;
    uint32_t t;

    SEKCJA_START(s);
    t = sekundy;
    SEKCJA_KONIEC(s);
    return t;
}

static void czas_ustaw(uint32_t t)
{
    sekcja_t s;

    SEKCJA_START(s);
    sekundy = t;
    tykniecia = 0;                      /* nowa sekunda zaczyna się teraz */
    SEKCJA_KONIEC(s);
}

static void dwie(uint8_t x)
{
    wyslij_znak((char)('0' + x / 10U));
    wyslij_znak((char)('0' + x % 10U));
}

static void pokaz_czas(uint32_t t)
{
    static const char nazwy[] = "ndpnwtsrczptso";
    data_t d;
    uint8_t dt = dzien_tygodnia(sekundy_na_date(t, &d));

    wyslij_liczbe(d.rok);
    wyslij_znak('-');
    dwie(d.miesiac);
    wyslij_znak('-');
    dwie(d.dzien);
    wyslij_znak(' ');
    dwie(d.godzina);
    wyslij_znak(':');
    dwie(d.minuta);
    wyslij_znak(':');
    dwie(d.sekunda);
    wyslij_znak(' ');
    wyslij_znak(nazwy[dt * 2U]);
    wyslij_znak(nazwy[dt * 2U + 1U]);
    wyslij_tekst("\r\n");
}

int main(void)
{
    data_t d;
    uint8_t ile = 0;

    start_init();
    d.rok = 2024;
    d.miesiac = 2;
    d.dzien = 28;
    d.godzina = 23;
    d.minuta = 59;
    d.sekunda = 58;
    tyk_init();
    czas_ustaw(data_na_sekundy(&d));
    pokaz_czas(czas());
    while (ile < 3) {
        if (nowa_sekunda) {
            nowa_sekunda = 0;
            pokaz_czas(czas());
            ile++;
        }
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
