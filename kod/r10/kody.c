/* Rozdział 10: jedna liczba w sześciu kodach.
   Licznik od 0 do 15 pokazany jako: liczba dwójkowa, kod Graya, kod BCD, kod 1 z n,
   kod siedmiosegmentowy i bit parzystości.
   Na diodach: cztery starsze pokazują liczbę dwójkowo, cztery młodsze w kodzie Graya. */
#include "start.h"

/* Kody segmentów dla cyfr szesnastkowych: bit 0 = segment a, ..., bit 6 = segment g. */
static const uint8_t segmenty[16] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,     /* 0 1 2 3 4 5 6 7 */
    0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71      /* 8 9 A b C d E F */
};

static uint8_t bin_na_gray(uint8_t x)
{
    return (uint8_t)(x ^ (x >> 1));
}

static uint8_t bin_na_bcd(uint8_t x)                /* dla x od 0 do 99 */
{
    return (uint8_t)(((x / 10) << 4) | (x % 10));
}

static uint8_t parzystosc(uint8_t x)                /* 1, gdy liczba jedynek jest nieparzysta */
{
    x ^= x >> 4;
    x ^= x >> 2;
    x ^= x >> 1;
    return x & 1;
}

static void wyslij_bity(uint16_t x, uint8_t ile)    /* ile najmłodszych bitów, od najstarszego */
{
    while (ile > 0) {
        ile--;
        wyslij_znak(((x >> ile) & 1) ? '1' : '0');
    }
}

static char cyfra_hex(uint8_t x)                    /* x od 0 do 15 */
{
    return (char)((x < 10) ? ('0' + x) : ('A' + x - 10));
}

int main(void)
{
    uint8_t n, gray, kod;

    start_init();

    while (1) {
        for (n = 0; n < 16; n++) {
            gray = bin_na_gray(n);
            kod = segmenty[n];

            wyslij_znak(cyfra_hex(n));
            wyslij_tekst("  bin ");
            wyslij_bity(n, 4);
            wyslij_tekst("  gray ");
            wyslij_bity(gray, 4);
            wyslij_tekst("  bcd ");
            wyslij_bity(bin_na_bcd(n), 8);
            wyslij_tekst("  1zn ");
            wyslij_bity((uint16_t)(1U << n), 16);
            wyslij_tekst("  7seg ");
            wyslij_znak(cyfra_hex(kod >> 4));
            wyslij_znak(cyfra_hex(kod & 0x0F));
            wyslij_tekst("  parz ");
            wyslij_znak((char)('0' + parzystosc(n)));
            wyslij_tekst("\r\n");

            pokaz_bajt((uint8_t)((n << 4) | gray));
            czekaj_ms(1000);
        }
        wyslij_tekst("\r\n");
    }
}
