/* Rozdział 45.9: przypadek, w którym SDCC 4.0.0 (--model-large --stack-auto) wytwarza błędny kod.
   Funkcja log2_q11 wbudowana w dużą funkcję z instrukcją switch daje inne wyniki niż ta sama
   funkcja wywołana osobno. Program liczy obie wersje dla 2000 argumentów i wypisuje, ile razy
   wyniki się różnią. Na ATmega, PIC18 i STM32 wychodzi 0. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "funkcje.h"

static uint16_t duza_funkcja(uint8_t wariant, uint16_t n)
{
    uint16_t kat = (uint16_t)(n * 331U + 7U);
    uint32_t duza = (uint32_t)n * 2147483UL + 5UL;
    int16_t x = (int16_t)(n * 29U - 20000U), y = (int16_t)(n * 13U - 9000U);
    int16_t s, c;
    uint16_t m;

    switch (wariant) {
    case 0:  return (uint16_t)(kat + (uint16_t)duza + (uint16_t)x + (uint16_t)y);
    case 1:  return (uint16_t)sin_tab(kat);
    case 2:  return (uint16_t)sin_interp(kat);
    case 3:  return (uint16_t)sin_wiel(kat);
    case 4:  cordic_sincos(kat, &s, &c);
             return (uint16_t)s;
    case 5:  return pierwiastek32(duza);
    case 6:  return (uint16_t)(cordic_biegunowe(x, y, &m) + m);
    case 7:  return log2_q11(duza);
    default: return (uint16_t)exp2_q11(kat);
    }
}

static uint16_t osobno(uint32_t x)
{
    return log2_q11(x);
}

int main(void)
{
    uint16_t n, rozne = 0;

    start_init();
    for (n = 0; n < 2000U; n++) {
        uint32_t d = (uint32_t)n * 2147483UL + 5UL;
        uint16_t a = duza_funkcja(7, n), b = osobno(d);

        if (a != b) {
            rozne++;
            if (rozne <= 3U) {
                wyslij_tekst("x = ");
                wyslij_liczbe(d);
                wyslij_tekst(": w duzej funkcji ");
                wyslij_liczbe(a);
                wyslij_tekst(", osobno ");
                wyslij_liczbe(b);
                wyslij_tekst("\r\n");
            }
        }
    }
    wyslij_tekst("rozne wyniki: ");
    wyslij_liczbe(rozne);
    wyslij_tekst(" z 2000\r\nkoniec\r\n");
    while (1) {
    }
}
