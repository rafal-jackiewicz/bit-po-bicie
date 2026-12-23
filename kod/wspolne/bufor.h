/* Bufor kołowy bajtów (rozdział 16.3, Dodatek D).
   Rozmiar jest potęgą dwójki, więc indeks zawija się maską. Indeksy biegną swobodnie w całym
   zakresie uint8_t i są maskowane dopiero przy sięganiu do tablicy; dzięki temu liczba elementów
   to zwykła różnica modulo 256, a bufor wykorzystuje wszystkie komórki.
   Rozmiar zmienia się, definiując BUFOR_ROZMIAR przed dołączeniem pliku.
   Jedna strona może wstawiać w przerwaniu, a druga pobierać w pętli głównej (albo odwrotnie)
   bez wyłączania przerwań, o ile każdą czynność wykonuje tylko jedna strona (rozdział 17.7). */
#ifndef BUFOR_H
#define BUFOR_H
#include <stdint.h>

#ifndef BUFOR_ROZMIAR
#define BUFOR_ROZMIAR   16U
#endif
#define BUFOR_MASKA     (BUFOR_ROZMIAR - 1U)

#if (BUFOR_ROZMIAR & BUFOR_MASKA) != 0 || BUFOR_ROZMIAR < 2U || BUFOR_ROZMIAR > 128U
#error "BUFOR_ROZMIAR musi byc potega dwojki od 2 do 128"
#endif

typedef struct {                    /* pola volatile: bufor łączy przerwanie z pętlą główną */
    volatile uint8_t dane[BUFOR_ROZMIAR];
    volatile uint8_t zapis;         /* ile bajtów wstawiono (modulo 256); zmienia wstawiający */
    volatile uint8_t odczyt;        /* ile bajtów pobrano (modulo 256); zmienia pobierający */
} bufor_t;

static inline void bufor_init(bufor_t *b)
{
    b->zapis = 0;
    b->odczyt = 0;
}

static inline uint8_t bufor_ile(const bufor_t *b)       /* liczba elementów: 0..BUFOR_ROZMIAR */
{
    return (uint8_t)(b->zapis - b->odczyt);
}

static inline uint8_t bufor_pusty(const bufor_t *b)
{
    return (uint8_t)(b->zapis == b->odczyt);
}

static inline uint8_t bufor_pelny(const bufor_t *b)
{
    return (uint8_t)(bufor_ile(b) == BUFOR_ROZMIAR);
}

static inline uint8_t bufor_wstaw(bufor_t *b, uint8_t x)    /* 1 = wstawiono, 0 = bufor pełny */
{
    if (bufor_pelny(b)) {
        return 0;
    }
    b->dane[b->zapis & BUFOR_MASKA] = x;                /* najpierw dane, */
    b->zapis++;                                         /* potem indeks; po 255 następuje 0 */
    return 1;
}

static inline uint8_t bufor_pobierz(bufor_t *b, uint8_t *x) /* 1 = pobrano, 0 = bufor pusty */
{
    if (bufor_pusty(b)) {
        return 0;
    }
    *x = b->dane[b->odczyt & BUFOR_MASKA];
    b->odczyt++;
    return 1;
}

#endif
