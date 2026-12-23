/* Rozdział 48.1: program do pomiaru rozmiaru kodu. Makro WARIANT wybiera sposób wypisania
   liczby; WARIANT=0 to sam szkielet. Buduje i zestawia wyniki skrypt rozmiary.sh. */
#include <stdint.h>
#include "start.h"
#if WARIANT >= 4
#include <stdio.h>
#endif
#include "tekst.h"

#ifndef WARIANT
#define WARIANT 0
#endif

static volatile uint16_t wejscie = 12345U;      /* volatile: kompilator nie policzy wyniku sam */
static volatile uint32_t wejscie32 = 123456789UL;
static char t[24];

int main(void)
{
    uint16_t a = wejscie;
    uint32_t b = wejscie32;

    start_init();
    t[0] = (char)('0' + (uint8_t)((a ^ (uint16_t)b) & 7U));     /* szkielet: obie zmienne użyte */
    t[1] = '\0';
#if WARIANT == 1
    (void)u16_na_tekst(a, t);
#elif WARIANT == 2
    (void)u32_na_tekst_czesci(b, t);
#elif WARIANT == 3
    (void)q_na_tekst((int32_t)b, 8, 2, t);
#elif WARIANT == 4
    (void)sprintf(t, "%u", a);
#elif WARIANT == 5
    (void)sprintf(t, "%lu", (unsigned long)b);
#elif WARIANT == 6
    (void)sprintf(t, "%.2f", (double)((float)(int32_t)b / 256.0f));
#endif
    wyslij_tekst(t);
    while (1) {
    }
}
