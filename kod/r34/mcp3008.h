/* Rozdział 34.10: przetwornik MCP3008 (10 bitów, 8 kanałów, SPI w trybie 0 albo 3).
   Jedna wymiana to trzy bajty. Funkcje nie dotykają sprzętu. */
#ifndef MCP3008_H
#define MCP3008_H
#include <stdint.h>

#define MCP3008_START   0x01U           /* pierwszy bajt: siedem zer i bit startu */

/* Drugi bajt: bit 7 = 1 (pomiar względem masy), bity 6..4 = numer kanału */
static uint8_t mcp3008_polecenie(uint8_t kanal)
{
    return (uint8_t)(0x80U | ((kanal & 0x07U) << 4));
}

/* Wynik: dwa najstarsze bity są w dwóch najmłodszych bitach drugiego odebranego bajtu,
   osiem młodszych w trzecim bajcie */
static uint16_t mcp3008_wynik(uint8_t drugi, uint8_t trzeci)
{
    return (uint16_t)((((uint16_t)drugi & 0x03U) << 8) | trzeci);
}

/* Kod 0..1023 na miliwolty przy napięciu odniesienia u_ref_mv, z zaokrągleniem (-> 36.3) */
static uint16_t kod_na_mv(uint16_t kod, uint16_t u_ref_mv)
{
    return (uint16_t)(((uint32_t)kod * u_ref_mv + 512UL) >> 10);
}

#endif
