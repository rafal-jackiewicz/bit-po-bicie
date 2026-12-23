/* Rozdział 49.5: model enkodera mechanicznego. Każda zmiana stanu to zmiana jednego wyjścia;
   zanim styk się ustali, wyjście to drga, czyli kilka razy wraca do starego stanu.
   Liczbę odbić (0..3) wybiera generator LFSR (-> 47.1), więc przebieg jest powtarzalny. */
#ifndef MODEL_ENK_H
#define MODEL_ENK_H
#include <stdint.h>
#include "pamiec.h"

#define MODEL_PROBEK    7U          /* najwięcej próbek na jedną zmianę stanu */

static const W_FLASH uint8_t MODEL_STANY[4] = { 0U, 1U, 3U, 2U };   /* 00, 01, 11, 10 */

typedef struct {
    uint8_t faza;           /* numer stanu w cyklu: 0..3 */
    uint16_t los;           /* stan generatora LFSR, różny od zera */
} model_enk_t;

static inline void model_enk_init(model_enk_t *m)
{
    m->faza = 0;
    m->los = 0xACE1U;
}

static inline uint8_t model_enk_stan(const model_enk_t *m)
{
    return MODEL_STANY[m->faza];
}

/* Jedna zmiana stanu w kierunku kier (+1 albo -1). Wpisuje do tablicy kolejne próbki
   wyjść: nowy stan, potem dla każdego odbicia stary i znów nowy. Zwraca liczbę próbek. */
static inline uint8_t model_enk_zmiana(model_enk_t *m, int8_t kier, uint8_t drgania,
                                       uint8_t *probki)
{
    uint8_t stary = MODEL_STANY[m->faza], nowy, odbic = 0, n = 0;

    m->faza = (uint8_t)((m->faza + (uint8_t)kier) & 3U);    /* cykl modulo 4 (-> 16.2) */
    nowy = MODEL_STANY[m->faza];
    if (drgania) {
        m->los = (uint16_t)((m->los >> 1) ^ ((m->los & 1U) ? 0xB400U : 0U));
        odbic = (uint8_t)(m->los & 3U);
    }
    probki[n++] = nowy;
    while (odbic--) {
        probki[n++] = stary;
        probki[n++] = nowy;
    }
    return n;
}

#endif
