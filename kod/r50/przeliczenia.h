/* Rozdział 50.3: dwa przeliczenia na styku sprzętu i obliczeń. Czyste funkcje, bez rejestrów. */
#ifndef PRZELICZENIA_H
#define PRZELICZENIA_H
#include <stdint.h>

/* Kod przetwornika n-bitowego (n = 8...14) na ułamek Q15.
   Dosuwamy kod do lewej i dodajemy pół kroku: kod oznacza przedział napięć,
   a my podajemy jego środek (-> 36.2). */
static inline uint16_t adc_na_q15(uint16_t kod, uint8_t bity)
{
    return (uint16_t)((kod << (15U - bity)) + (1U << (14U - bity)));
}

/* Ułamek Q15 na nastawę licznika PWM o podanym okresie (liczba zliczeń, najwyżej 65535).
   0 daje 0, pośrodku zaokrąglenie do najbliższej (-> 32.6). Największa liczba Q15 to
   32767/32768, nie jedynka, więc pełną moc rozpoznajemy osobno: zawsze daje pełny okres. */
static inline uint16_t q15_na_nastawe(uint16_t q15, uint16_t okres)
{
    if (q15 >= 32767U) {
        return okres;
    }
    return (uint16_t)(((uint32_t)q15 * okres + 16384UL) >> 15);
}

/* Ułamek Q15 w promilach, do raportu: 32767 -> 1000 */
static inline uint16_t q15_na_promile(uint16_t q15)
{
    return q15_na_nastawe(q15, 1000U);
}

#endif
