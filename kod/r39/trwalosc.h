/* Rozdział 39.2–39.4: rachunki trwałości i podziału zapisu na strony. Bez sprzętu. */
#ifndef TRWALOSC_H
#define TRWALOSC_H
#include <stdint.h>

/* Czas życia pamięci w dniach.
   cykle: gwarantowana liczba kasowań jednej strony (lub zapisów jednej komórki EEPROM);
   miejsc: ile zapisów przypada na jedno kasowanie tej samej strony (1 – stałe miejsce);
   na_dobe: liczba zapisów na dobę */
static inline uint32_t zycie_dni(uint32_t cykle, uint16_t miejsc, uint32_t na_dobe)
{
    return cykle / na_dobe * miejsc + cykle % na_dobe * miejsc / na_dobe;
}

/* Liczba miejsc na rekordy: stron * (rozmiar strony / rozmiar rekordu) */
static inline uint16_t miejsc_w_dzienniku(uint8_t stron, uint16_t strona, uint8_t rekord)
{
    return (uint16_t)(stron * (strona / rekord));
}

/* Pamięć ze stronami zapisu (24Cxx, -> 39.7): ile bajtów można wysłać w jednej operacji,
   zaczynając od podanego adresu, żeby nie przekroczyć granicy strony. Strona = 2^k bajtów. */
static inline uint8_t ile_do_konca_strony(uint16_t adres, uint8_t zostalo, uint8_t strona)
{
    uint8_t wolne = (uint8_t)(strona - (adres & (uint16_t)(strona - 1U)));

    return (zostalo < wolne) ? zostalo : wolne;
}

#endif
