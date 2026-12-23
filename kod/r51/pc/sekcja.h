/* Rozdział 51: sekcja krytyczna dla testów na PC – nie ma przerwań, więc nic nie robi. */
#ifndef SEKCJA_H
#define SEKCJA_H
typedef int sekcja_t;
#define SEKCJA_START(s)     ((void)((s) = 0))
#define SEKCJA_KONIEC(s)    ((void)(s))
#endif
