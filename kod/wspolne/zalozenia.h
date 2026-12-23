/* Asercja statyczna: warunek sprawdzany przez kompilator (rozdział 19.5, Dodatek D).
   ZALOZENIE(warunek, nazwa) zatrzymuje budowanie programu, gdy warunek jest fałszywy.
   Nazwa jest jednym słowem i trafia do komunikatu o błędzie. Przykład:
       ZALOZENIE(sizeof(ramka_t) == 8, rozmiar_ramki);
   Makra wolno używać poza funkcjami i wewnątrz nich; nie generuje żadnego kodu. */
#ifndef ZALOZENIA_H
#define ZALOZENIA_H

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L && !defined(__SDCC)
#define ZALOZENIE(warunek, nazwa)   _Static_assert(warunek, #nazwa)
#else   /* starszy standard, a także SDCC 4.0, w którym _Static_assert daje tylko ostrzeżenie */
#define ZALOZENIE(warunek, nazwa)   typedef char zalozenie_##nazwa[(warunek) ? 1 : -1]
#endif

#endif
