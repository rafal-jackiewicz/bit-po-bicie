/* Rozdział 45.1: program do pomiaru rozmiaru kodu. Makro FUNKCJA wybiera jedną funkcję;
   FUNKCJA=0 to sam szkielet programu. Buduje i zestawia wyniki skrypt rozmiary.sh. */
#include <stdint.h>
#include <math.h>
#include "start.h"
#include "liczby.h"
#include "funkcje.h"

#ifndef FUNKCJA
#define FUNKCJA 0
#endif

static volatile uint16_t wejscie = 12345U;      /* volatile: kompilator nie policzy wyniku sam */
static volatile uint32_t wejscie32 = 123456789UL;

int main(void)
{
    uint16_t a = wejscie;
    uint32_t b = wejscie32;
    uint32_t w = a ^ (uint16_t)b;       /* szkielet: obie zmienne użyte, bez rachunków */

    start_init();
#if FUNKCJA == 1
    w = (uint16_t)sin_tab(a);
#elif FUNKCJA == 2
    w = (uint16_t)sin_interp(a);
#elif FUNKCJA == 3
    w = (uint16_t)sin_wiel(a);
#elif FUNKCJA == 4
    {
        int16_t s, c;

        cordic_sincos(a, &s, &c);
        w = (uint16_t)s;
    }
#elif FUNKCJA == 5
    w = pierwiastek32(b);
#elif FUNKCJA == 6
    {
        uint16_t m;

        w = cordic_biegunowe((int16_t)a, (int16_t)b, &m);
        w += m;
    }
#elif FUNKCJA == 7
    w = log2_q11(b);
#elif FUNKCJA == 8
    w = exp2_q11(a);
#elif FUNKCJA == 9
    w = (uint16_t)(int16_t)(32767.0f * sinf((float)a * 9.5873799e-5f));
#elif FUNKCJA == 10
    w = (uint16_t)sqrtf((float)b);
#elif FUNKCJA == 11
    w = (uint16_t)(int16_t)(10430.378f * atan2f((float)(int16_t)a, (float)(int16_t)b));
#elif FUNKCJA == 12
    w = (uint16_t)(2048.0f * 1.442695f * logf((float)b));
#elif FUNKCJA == 13
    w = (uint32_t)expf(0.6931472f / 2048.0f * (float)a);
#endif
    wyslij_liczbe(w);
    while (1) {
    }
}
