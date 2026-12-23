/* Rozdział 49.8: automat przycisku. Z przefiltrowanego stanu przycisku (1 = wciśnięty)
   wytwarza dwa zdarzenia: naciśnięcie krótkie (przy zwolnieniu) i długie (po upływie
   PRZYCISK_DLUGO milisekund trzymania). Wywoływany co 1 ms. */
#ifndef PRZYCISK_H
#define PRZYCISK_H
#include <stdint.h>

#ifndef PRZYCISK_DLUGO
#define PRZYCISK_DLUGO  1000U       /* ms */
#endif

enum { PR_PUSZCZONY, PR_WCISNIETY, PR_DLUGO };              /* stany */
enum { PR_NIC, PR_KROTKIE, PR_DLUGIE };                     /* wynik kroku */

typedef struct {
    uint8_t stan;
    uint16_t czas;          /* ile milisekund trwa naciśnięcie */
} przycisk_t;

static inline void przycisk_init(przycisk_t *p)
{
    p->stan = PR_PUSZCZONY;
    p->czas = 0;
}

static inline uint8_t przycisk_krok(przycisk_t *p, uint8_t wcisniety)
{
    switch (p->stan) {
    case PR_PUSZCZONY:
        if (wcisniety) {
            p->stan = PR_WCISNIETY;
            p->czas = 0;
        }
        break;
    case PR_WCISNIETY:
        if (!wcisniety) {
            p->stan = PR_PUSZCZONY;
            return PR_KROTKIE;
        }
        if (++p->czas >= PRZYCISK_DLUGO) {
            p->stan = PR_DLUGO;
            return PR_DLUGIE;
        }
        break;
    default:                            /* PR_DLUGO: czekamy na zwolnienie */
        if (!wcisniety) {
            p->stan = PR_PUSZCZONY;
        }
        break;
    }
    return PR_NIC;
}

#endif
