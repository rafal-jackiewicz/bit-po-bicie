/* Operacje na rejestrach wspólne dla czterech rodzin (rozdział 15.10, Dodatek D).
   Są to makra, a nie funkcje: rejestru __sfr w 8051 nie da się przekazać przez wskaźnik.
   Argument r to nazwa rejestru z pliku nagłówkowego producenta, m to maska bitów. */
#ifndef REJESTR_H
#define REJESTR_H

#define BIT(n)                      (1UL << (n))

/* --- cztery wzorce podstawowe (rozdział 12) ---------------------------------------------- */
#define REJ_USTAW(r, m)             ((r) |= (m))
#define REJ_ZERUJ(r, m)             ((r) &= ~(m))
#define REJ_PRZELACZ(r, m)          ((r) ^= (m))
#define REJ_CZY_USTAWIONY(r, m)     (((r) & (m)) != 0)          /* choć jeden bit maski */
#define REJ_CZY_WSZYSTKIE(r, m)     (((r) & (m)) == (m))        /* wszystkie bity maski */

/* --- pola wielobitowe (rozdział 13) --------------------------------------------------------- */
#define REJ_POLE_ODCZYTAJ(r, maska, poz)        (((r) & (maska)) >> (poz))
#define REJ_POLE_ZAPISZ(r, maska, poz, v)       \
    ((r) = ((r) & ~(maska)) | (((v) << (poz)) & (maska)))

/* --- flagi kasowane zapisem (rozdział 15.7): jeden zapis, bez odczytu ------------------------ */
#define REJ_KASUJ_ZAPISEM_1(r, m)   ((r) = (m))                 /* W1C: jedynka kasuje, zero nic */
#define REJ_KASUJ_ZAPISEM_0(r, m)   ((r) = ~(m))                /* W0C: zero kasuje, jedynka nic */

#endif
