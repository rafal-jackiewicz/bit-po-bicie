/* Rozdział 42: koszt CRC na czterech rdzeniach.
   Każdy wariant liczy CRC bloku 64 bajtów 200 razy; czas mierzy licznik przerwań 1 ms. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "crc.h"
#include "crc_tablice.h"

#if defined(__SDCC)
#define W_XDATA     __xdata
#else
#define W_XDATA
#endif

#define BLOK        64U
#define POWTORZEN   200U

static volatile uint16_t milisekundy;

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    milisekundy++;
}

static uint16_t teraz(void)
{
    sekcja_t s;
    uint16_t t;

    SEKCJA_START(s);                    /* 16 bitów na rdzeniu 8-bitowym: atomowo (-> 17.6) */
    t = milisekundy;
    SEKCJA_KONIEC(s);
    return t;
}

static W_XDATA uint8_t blok[BLOK];

static uint32_t licz(uint8_t wariant)
{
    switch (wariant) {
    case 0:  return crc8_bit(blok, BLOK);
    case 1:  return crc16_bit(blok, BLOK);
    case 2:  return crc16_polbajty(blok, BLOK);
    case 3:  return crc16_tab(blok, BLOK);
    default: return crc32_bit(blok, BLOK);
    }
}

int main(void)
{
    static const char *const nazwy[] = { "CRC-8 bitowo      ", "CRC-16 bitowo     ",
                                         "CRC-16 tablica 16 ", "CRC-16 tablica 256",
                                         "CRC-32 bitowo     " };
    uint8_t wariant, i;
    uint16_t start, czas;
    uint32_t wynik;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("czas 200 blokow po 64 bajty [ms]\r\n");
    for (wariant = 0; wariant < 5; wariant++) {
        for (i = 0; i < BLOK; i++) {
            blok[i] = (uint8_t)(37U * i + 11U);
        }
        wynik = 0;
        start = teraz();
        for (i = 0; i < POWTORZEN; i++) {
            blok[0] = (uint8_t)wynik;   /* każde powtórzenie liczy inne dane */
            wynik = licz(wariant);
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        wyslij_tekst("  ");
        wyslij_liczbe(czas);
        wyslij_tekst("  wynik ");
        wyslij_liczbe(wynik);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
