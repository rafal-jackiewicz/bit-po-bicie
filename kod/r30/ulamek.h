/* Rozdział 30.4: korekcja ułamkowa. Okres ma trwać N + r/d zliczeń, a licznik umie tylko
   całkowite. Rozkładamy więc r dodatkowych zliczeń równomiernie na d kolejnych okresów. */
#ifndef ULAMEK_H
#define ULAMEK_H
#include <stdint.h>

typedef struct {
    uint16_t reszta;            /* zebrane dotąd części ułamkowe, zawsze mniej niż d */
    uint16_t r;                 /* licznik ułamka: tyle dokładamy w każdym okresie */
    uint16_t d;                 /* mianownik ułamka */
} ulamek_t;

/* Wywoływana raz na okres. Zwraca 1, gdy w tym okresie trzeba dołożyć jedną jednostkę. */
static uint8_t ulamek_krok(ulamek_t *u)
{
    u->reszta = (uint16_t)(u->reszta + u->r);
    if (u->reszta >= u->d) {
        u->reszta = (uint16_t)(u->reszta - u->d);
        return 1;
    }
    return 0;
}

#endif
