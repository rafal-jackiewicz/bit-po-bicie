/* Rozdział 53.1: gdzie węzeł pomiarowy z rozdziału 52 traci czas. Program mierzy każde
   wywołanie wezel_tyk() przez 1100 ms pracy i każdy bajt jednego pytania o pomiar.
   Czujnik i łącze zastępują atrapy, przerwania są wyłączone.
     zwykła kompilacja    pomiar stoperem (stoper.h), wyniki przez UART
     -DPOMIAR_PINEM       pomiar pinem: każdy mierzony odcinek to impuls na diodzie 0
     -DCRC_TABLICA        CRC ramki liczone z tablicy 256 pozycji zamiast bit po bicie */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "stoper.h"
#include "crc.h"
#ifdef CRC_TABLICA
#include "crc_tablice.h"

static uint16_t crc16_krok_tab(uint16_t crc, uint8_t bajt)
{
    return (uint16_t)((crc << 8) ^ crc16_tablica[(uint8_t)(crc >> 8) ^ bajt]);
}
#define crc16_krok crc16_krok_tab       /* ramka.h użyje wersji tablicowej */
#endif
#include "wezel.h"
#include "atrapa.h"

static uint8_t odpowiedz[RAMKA_MAX], odpowiedz_n;

void wezel_nadaj(uint8_t bajt)          /* odpowiedź węzła trafia do tablicy */
{
    if (odpowiedz_n < RAMKA_MAX) {
        odpowiedz[odpowiedz_n++] = bajt;
    }
}

#ifdef POMIAR_PINEM
#define MIERZ(wynik, czynnosc)  do { PIN_DIAG_1(); czynnosc; PIN_DIAG_0(); } while (0)
#else
static uint32_t narzut;                 /* wynik pomiaru pustego odcinka */

#define MIERZ(wynik, czynnosc) \
    do { STOPER_START(); czynnosc; STOPER_STOP(); (wynik) = stoper_wynik() - narzut; } while (0)
#endif

int main(void)
{
    static const uint8_t pytanie[7] = { 0xA5, 0x52, 0x02, 0x02, 0x00, 0x88, 0x6E };
    uint32_t t = 0, najkrotszy = 0xFFFFFFFFUL, najdluzszy = 0, z_wynikiem = 0, razem = 0;
    static uint32_t czesc[4];
    uint32_t surowe_p, surowe_t;
    int32_t t_fine = 0;
    uint16_t ms, dlugich = 0;
    uint8_t i, zdarzenie = BMP_NIC, b[BMP280_DANE_N];

    start_init();
    pokaz_bajt(0);
    stoper_init();
    atrapa_init(WEZEL_UKLAD);
    wezel_init();
    MIERZ(narzut, (void)0);             /* pusty odcinek: tyle kosztuje sam pomiar */
#ifndef POMIAR_PINEM
    wyslij_tekst("jednostka: " STOPER_JEDNOSTKA "\r\npusty pomiar: ");
    wyslij_liczbe(narzut, 0);
#endif
    for (ms = 0; ms < 1100U; ms++) {
        atrapa_tyk();
        MIERZ(t, zdarzenie = wezel_tyk());
#ifndef POMIAR_PINEM
        if (zdarzenie == BMP_WYNIK) {
            z_wynikiem = t;
        } else {
            if (t < najkrotszy) {
                najkrotszy = t;
            }
            if (t > najdluzszy) {
                najdluzszy = t;
            }
            if (t > 2U * najkrotszy) {
                dlugich++;
            }
        }
#endif
    }
    /* Drugi poziom: te same czynności, które wykonuje krok z wynikiem, mierzone osobno */
    MIERZ(czesc[0], (void)mag_czytaj(WEZEL_UKLAD, BMP280_DANE, b, BMP280_DANE_N));
    surowe_p = bmp280_surowy(&b[0]);
    surowe_t = bmp280_surowy(&b[3]);
    MIERZ(czesc[1], t_fine = bmp280_t_fine(&w_czujnik.kal, (int32_t)surowe_t));
    MIERZ(czesc[2], w_czujnik.cisnienie = bmp280_cisnienie(&w_czujnik.kal, t_fine,
                                                           (int32_t)surowe_p));
    MIERZ(czesc[3], w_czujnik.temperatura = bmp280_temperatura(t_fine));
#ifndef POMIAR_PINEM
    wyslij_tekst("\r\nwezel_tyk, 1100 wywolan: najkrotsze ");
    wyslij_liczbe(najkrotszy, 0);
    wyslij_tekst(", najdluzsze ");
    wyslij_liczbe(najdluzszy, 0);
    wyslij_tekst(", dluzszych niz dwa najkrotsze ");
    wyslij_liczbe(dlugich, 0);
    wyslij_tekst("\r\nwezel_tyk z odczytem i przeliczeniem wyniku: ");
    wyslij_liczbe(z_wynikiem, 0);
    wyslij_tekst("\r\n  odczyt 6 rejestrow, t_fine, cisnienie, temperatura:");
    for (i = 0; i < 4U; i++) {
        wyslij_liczbe(czesc[i], 6);
    }
    wyslij_tekst("\r\nwezel_bajt, kolejne bajty pytania:");
#endif
    for (i = 0; i < 7U; i++) {
        MIERZ(t, (void)wezel_bajt(pytanie[i]));
        razem += t;
#ifndef POMIAR_PINEM
        wyslij_liczbe(t, 6);
#endif
    }
#ifndef POMIAR_PINEM
    wyslij_tekst("\r\nrazem pytanie i odpowiedz: ");
    wyslij_liczbe(razem, 0);
    wyslij_tekst("\r\nodpowiedz:");
    wyslij_bajty(odpowiedz, odpowiedz_n);
    wyslij_tekst("\r\nkoniec\r\n");
#else
    (void)(t + razem + czesc[0] + najkrotszy + najdluzszy + z_wynikiem + dlugich + zdarzenie);
    wyslij_tekst("koniec\r\n");
#endif
    while (1) {
    }
}
