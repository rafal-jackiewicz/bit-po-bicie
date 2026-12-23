/* Rozdział 50.5: najmniejszy przykład błędu kompilatora SDCC 4.0.0, na który trafił termostat.
   Funkcja filtru wykładniczego z rozdziału 44 zwraca zły wynik, gdy NIE jest inline,
   a program jest budowany z opcjami --model-large --stack-auto. Stan filtru zapisuje dobrze;
   zła jest tylko zwracana wartość (drugie odczytanie f->stan przez wskaźnik).

     sdcc -mmcs51 --model-large --stack-auto -DFUNKCJA=static ...            5990 37582 28217
     sdcc -mmcs51 --model-large --stack-auto "-DFUNKCJA=static inline" ...   16230 16078 15929
     sdcc -mmcs51 --model-large -DFUNKCJA=static ...                         16230 16078 15929

   Poprawne są liczby 16230, 16078, 15929 (tak liczą avr-gcc, XC8, arm-none-eabi-gcc i gcc na PC).
   Plik nie należy do programu termostatu i nie buduje go polecenie make. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"

#ifndef FUNKCJA
#define FUNKCJA static
#endif

typedef struct {
    int32_t stan;
    uint8_t k;
} wykl_t;

FUNKCJA int16_t wykl_krok(wykl_t *f, int16_t x)
{
    f->stan += (int32_t)x - (f->stan >> f->k);
    return (int16_t)(f->stan >> f->k);
}

static wykl_t filtr;

int main(void)
{
    uint8_t i;

    start_init();
    filtr.k = 6;
    filtr.stan = (int32_t)16384 << 6;
    for (i = 0; i < 3U; i++) {
        liczba((uint16_t)wykl_krok(&filtr, 6533));
    }
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
