/* Rozdział 47.6: ramki czujników DHT22 (AM2302) i DS18B20 – od czasów do liczb. */
#ifndef RAMKI_H
#define RAMKI_H
#include <stdint.h>

/* --- DHT22: 40 bitów, każdy to 50 us stanu niskiego i 26–28 us (zero) albo 70 us (jedynka)
       stanu wysokiego. Mierzymy odstęp między zboczami opadającymi: około 77 albo 120 us. --- */

#define DHT22_PROG_US   96U         /* odstęp krótszy: zero, dłuższy: jedynka */
#define DHT22_MIN_US    58U         /* poniżej i powyżej tych granic to nie jest bit */
#define DHT22_MAX_US    150U

/* 40 odstępów -> 5 bajtów, najstarszy bit pierwszy. Zwraca 0, gdy któryś odstęp jest
   spoza zakresu albo nie zgadza się suma kontrolna. */
static inline uint8_t dht22_dekoduj(const uint8_t *odstepy, uint8_t *bajty)
{
    uint8_t i, b = 0;

    for (i = 0; i < 40U; i++) {
        if (odstepy[i] < DHT22_MIN_US || odstepy[i] > DHT22_MAX_US) {
            return 0;
        }
        b = (uint8_t)((uint8_t)(b << 1) | (uint8_t)(odstepy[i] >= DHT22_PROG_US));
        if ((i & 7U) == 7U) {
            bajty[i >> 3] = b;
        }
    }
    return (uint8_t)((uint8_t)(bajty[0] + bajty[1] + bajty[2] + bajty[3]) == bajty[4]);
}

static inline uint16_t dht22_wilgotnosc(const uint8_t *bajty)       /* w 0,1 % */
{
    return (uint16_t)(((uint16_t)bajty[0] << 8) | bajty[1]);
}

/* Temperatura w 0,1 st. C. Czujnik podaje znak i moduł, nie kod U2 (-> 4.4). */
static inline int16_t dht22_temperatura(const uint8_t *bajty)
{
    int16_t modul = (int16_t)((((uint16_t)bajty[2] & 0x7FU) << 8) | bajty[3]);

    return (int16_t)((bajty[2] & 0x80U) ? -modul : modul);
}

/* --- DS18B20: dziewięć bajtów pamięci, ostatni to CRC-8 magistrali 1-Wire ------------------- */

/* CRC-8 o wielomianie x^8 + x^5 + x^4 + 1 w wersji odbitej (-> 42.6): stała 0x8C. */
static inline uint8_t ow_crc8(const uint8_t *dane, uint8_t n)
{
    uint8_t crc = 0, i;

    while (n--) {
        crc ^= *dane++;
        for (i = 0; i < 8U; i++) {
            if (crc & 1U) {
                crc = (uint8_t)((crc >> 1) ^ 0x8CU);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

/* Temperatura w 0,01 st. C z dwóch pierwszych bajtów pamięci. Wynik czujnika jest liczbą
   U2 w formacie Q12.4 (-> 8.2); mnożymy przez 100/16 = 25/4 z zaokrągleniem. Bity poniżej
   ustawionej rozdzielczości (bajt konfiguracji, bity 6 i 5) są nieokreślone: zerujemy je. */
static inline int16_t ds18b20_temperatura(const uint8_t *pamiec)
{
    static const uint8_t maski[4] = { 0xF8U, 0xFCU, 0xFEU, 0xFFU };    /* 9, 10, 11, 12 bitów */
    uint8_t mlodszy = (uint8_t)(pamiec[0] & maski[(pamiec[4] >> 5) & 3U]);
    int16_t kod = (int16_t)(((uint16_t)pamiec[1] << 8) | mlodszy);
    int32_t x = (int32_t)kod * 25L;

    return (int16_t)((x + ((x >= 0) ? 2L : -2L)) / 4L);
}

#endif
