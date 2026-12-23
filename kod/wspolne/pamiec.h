/* Stałe w pamięci programu dla czterech rodzin (rozdział 18.3, Dodatek D).
   Tablicę deklarujemy tak:   static const W_FLASH uint8_t tablica[] = { ... };
   i czytamy zwykłym indeksowaniem: tablica[i]. Na żadnym z czterech układów nie zajmuje RAM. */
#ifndef PAMIEC_H
#define PAMIEC_H

#if defined(__SDCC)
#define W_FLASH     __code      /* 8051: pamięć programu; SDCC umieszcza tam const i bez tego */
#elif defined(__AVR__)
#define W_FLASH     __flash     /* AVR: bez tego słowa tablica const zajmuje także RAM */
#else
#define W_FLASH                 /* XC8 i ARM: samo const wystarcza */
#endif

#endif
