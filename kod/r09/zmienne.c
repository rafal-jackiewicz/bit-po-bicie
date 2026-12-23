/* Rozdział 9: liczby zmiennoprzecinkowe od środka.
   1. Rozkład liczby typu float na znak, wykładnik i mantysę.
   2. Dziesięć razy 0,1 to nie jest dokładnie 1.
   3. Licznik typu float przestaje rosnąć po dojściu do 16 777 216. */
#include "start.h"

static void wyslij_hex(uint32_t x, uint8_t cyfr)    /* liczba szesnastkowa o podanej liczbie cyfr */
{
    static const char znaki[] = "0123456789ABCDEF";
    while (cyfr > 0) {
        cyfr--;
        wyslij_znak(znaki[(x >> (4 * cyfr)) & 0x0F]);
    }
}

static void wyslij_liczbe(uint32_t x)               /* liczba dziesiętna bez zer wiodących */
{
    char cyfry[10];
    uint8_t n = 0;
    do {
        cyfry[n++] = (char)('0' + x % 10);
        x /= 10;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

/* Te same cztery bajty widziane jako liczba float albo jako 32 bity. */
static uint32_t bity(float f)
{
    union { float f; uint32_t u; } u;
    u.f = f;
    return u.u;
}

static void rozloz(const char *nazwa, float f)
{
    uint32_t b = bity(f);

    wyslij_tekst(nazwa);
    wyslij_tekst(" = ");
    wyslij_hex(b, 8);
    wyslij_tekst(": znak ");
    wyslij_znak((char)('0' + (uint8_t)(b >> 31)));          /* bit 31 */
    wyslij_tekst(", wykladnik ");
    wyslij_liczbe((b >> 23) & 0xFF);                        /* bity 30..23 */
    wyslij_tekst(", mantysa ");
    wyslij_hex(b & 0x7FFFFFUL, 6);                          /* bity 22..0 */
    wyslij_tekst("\r\n");
    pokaz_bajt((uint8_t)(b >> 24));
    czekaj_ms(1500);
}

int main(void)
{
    volatile float dziesiata = 0.1f;                /* volatile: suma liczona w czasie pracy */
    float suma, licznik;
    uint8_t i;

    start_init();

    while (1) {
        rozloz("6,5", 6.5f);
        rozloz("-2 ", -2.0f);
        rozloz("0,1", 0.1f);

        suma = 0.0f;
        for (i = 0; i < 10; i++) {
            suma += dziesiata;
        }
        wyslij_tekst("10 * 0,1 = ");
        wyslij_hex(bity(suma), 8);
        wyslij_tekst((suma == 1.0f) ? ", rowne 1\r\n" : ", rozne od 1\r\n");

        licznik = 16777212.0f;
        for (i = 0; i < 7; i++) {
            licznik += 1.0f;                        /* powyżej 2^24 jedynka nic nie zmienia */
            wyslij_liczbe((uint32_t)licznik);
            wyslij_znak(' ');
        }
        wyslij_tekst("\r\n\r\n");
        czekaj_ms(1500);
    }
}
