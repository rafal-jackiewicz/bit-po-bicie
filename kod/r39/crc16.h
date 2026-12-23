/* Rozdział 39: suma kontrolna CRC-16 (wielomian 0x1021, wartość początkowa 0xFFFF), wersja bitowa.
   Jak działa i jak ją przyspieszyć tablicą: rozdział 42. */
#ifndef CRC16_H
#define CRC16_H
#include <stdint.h>

static uint16_t crc16(const uint8_t *dane, uint8_t n)
{
    uint16_t crc = 0xFFFF;
    uint8_t i;

    while (n--) {
        crc ^= (uint16_t)((uint16_t)*dane++ << 8);
        for (i = 0; i < 8; i++) {
            crc = (crc & 0x8000U) ? (uint16_t)((crc << 1) ^ 0x1021U) : (uint16_t)(crc << 1);
        }
    }
    return crc;
}

#endif
