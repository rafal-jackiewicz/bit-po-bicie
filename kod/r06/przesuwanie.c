/* Rozdział 6: przesunięcia i rotacje na linijce diod.
   Program pokazuje kolejno cztery działania, po osiem kroków każde.
   Wartość po każdym kroku widać na diodach i w terminalu. */
#include "start.h"

static void wyslij_bity(uint8_t x)
{
    uint8_t maska;
    for (maska = 0x80; maska != 0; maska >>= 1) {
        wyslij_znak((x & maska) ? '1' : '0');
    }
}

static void pokaz(uint8_t x)
{
    pokaz_bajt(x);
    wyslij_tekst("  ");
    wyslij_bity(x);
    wyslij_tekst("\r\n");
    czekaj_ms(400);
}

/* Rotacja w lewo o jedną pozycję: bit 7 wraca na miejsce bitu 0. */
static uint8_t rotuj_w_lewo(uint8_t x)
{
    return (uint8_t)((x << 1) | (x >> 7));
}

int main(void)
{
    uint8_t x, krok;

    start_init();

    while (1) {
        wyslij_tekst("przesuniecie w lewo\r\n");
        x = 0x03;
        for (krok = 0; krok < 8; krok++) {
            pokaz(x);
            x = (uint8_t)(x << 1);          /* z prawej wchodzi zero, bit 7 przepada */
        }

        wyslij_tekst("rotacja w lewo\r\n");
        x = 0x03;
        for (krok = 0; krok < 8; krok++) {
            pokaz(x);
            x = rotuj_w_lewo(x);            /* nic nie przepada */
        }

        wyslij_tekst("przesuniecie logiczne w prawo\r\n");
        x = 0xA0;
        for (krok = 0; krok < 8; krok++) {
            pokaz(x);
            x = x >> 1;                     /* z lewej wchodzi zero */
        }

        wyslij_tekst("przesuniecie arytmetyczne w prawo\r\n");
        x = 0xA0;
        for (krok = 0; krok < 8; krok++) {
            pokaz(x);
            x = (uint8_t)((int8_t)x >> 1);  /* z lewej wchodzi kopia bitu znaku */
        }
    }
}
