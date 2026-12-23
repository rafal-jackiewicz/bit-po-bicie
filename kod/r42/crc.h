/* Rozdział 42: CRC liczone bit po bicie i wersja ogólna z parametrami. */
#ifndef CRC_H
#define CRC_H
#include <stdint.h>

/* CRC-8, wielomian x^8 + x^2 + x + 1 (0x07), wartość początkowa 0. */
static inline uint8_t crc8_bit(const uint8_t *dane, uint16_t n)
{
    uint8_t crc = 0;
    uint8_t i;

    while (n--) {
        crc ^= *dane++;                 /* dopisz osiem bitów wiadomości do rejestru */
        for (i = 0; i < 8; i++) {
            if (crc & 0x80U) {          /* wysuwa się jedynka: odejmij (XOR) dzielnik */
                crc = (uint8_t)((uint8_t)(crc << 1) ^ 0x07U);
            } else {
                crc = (uint8_t)(crc << 1);
            }
        }
    }
    return crc;
}

/* Jeden krok CRC-16 o wielomianie 0x1021: dołącz bajt do dotychczasowej reszty.
   Tak liczy się CRC danych, które przychodzą po kawałku. */
static inline uint16_t crc16_krok(uint16_t crc, uint8_t bajt)
{
    uint8_t i;

    crc ^= (uint16_t)((uint16_t)bajt << 8);
    for (i = 0; i < 8; i++) {
        if (crc & 0x8000U) {
            crc = (uint16_t)((crc << 1) ^ 0x1021U);
        } else {
            crc = (uint16_t)(crc << 1);
        }
    }
    return crc;
}

/* CRC-16 z wybraną wartością początkową (0xFFFF: CCITT-FALSE, 0: XMODEM). */
static inline uint16_t crc16_od(uint16_t crc, const uint8_t *dane, uint16_t n)
{
    while (n--) {
        crc = crc16_krok(crc, *dane++);
    }
    return crc;
}

static inline uint16_t crc16_bit(const uint8_t *dane, uint16_t n)
{
    return crc16_od(0xFFFFU, dane, n);
}

/* CRC-16 w wersji odbitej (MODBUS): bity idą od najmłodszego, rejestr przesuwa się w prawo,
   a wielomian 0x8005 jest zapisany od końca: 0xA001. */
static inline uint16_t crc16_modbus(const uint8_t *dane, uint16_t n)
{
    uint16_t crc = 0xFFFFU;
    uint8_t i;

    while (n--) {
        crc ^= *dane++;
        for (i = 0; i < 8; i++) {
            if (crc & 1U) {
                crc = (uint16_t)((crc >> 1) ^ 0xA001U);
            } else {
                crc >>= 1;
            }
        }
    }
    return crc;
}

/* CRC-32 (Ethernet, ZIP, PNG): wersja odbita, wielomian 0x04C11DB7 zapisany od końca. */
static inline uint32_t crc32_bit(const uint8_t *dane, uint16_t n)
{
    uint32_t crc = 0xFFFFFFFFUL;
    uint8_t i;

    while (n--) {
        crc ^= *dane++;
        for (i = 0; i < 8; i++) {
            if (crc & 1UL) {
                crc = (crc >> 1) ^ 0xEDB88320UL;
            } else {
                crc >>= 1;
            }
        }
    }
    return crc ^ 0xFFFFFFFFUL;
}

/* --- wersja ogólna: sześć parametrów opisuje każde spotykane CRC do 32 bitów -------------------- */

typedef struct {
    uint8_t szerokosc;                  /* liczba bitów reszty: 8, 16 albo 32 */
    uint32_t wielomian;                 /* bez najstarszego wyrazu, zapis zwykły (nie odbity) */
    uint32_t poczatek;                  /* wartość początkowa rejestru */
    uint8_t odbij_wejscie;              /* 1: bajty wchodzą od najmłodszego bitu */
    uint8_t odbij_wynik;                /* 1: odwróć kolejność bitów wyniku */
    uint32_t xor_koncowy;               /* wartość dodawana (XOR) do wyniku na końcu */
} crc_param_t;

/* Odwróć kolejność `bitow` najmłodszych bitów. */
static inline uint32_t odbij(uint32_t x, uint8_t bitow)
{
    uint32_t w = 0;

    while (bitow--) {
        w = (w << 1) | (x & 1UL);
        x >>= 1;
    }
    return w;
}

static inline uint32_t crc_ogolne(const crc_param_t *p, const uint8_t *dane, uint16_t n)
{
    uint32_t szczyt = 1UL << (p->szerokosc - 1U);       /* maska najstarszego bitu rejestru */
    uint32_t maska = (szczyt << 1) - 1UL;               /* dla 32 bitów: 0 - 1 = 0xFFFFFFFF */
    uint32_t crc = p->poczatek;
    uint8_t i, b;

    while (n--) {
        b = *dane++;
        if (p->odbij_wejscie) {
            b = (uint8_t)odbij(b, 8);
        }
        crc ^= (uint32_t)b << (p->szerokosc - 8U);
        for (i = 0; i < 8; i++) {
            if (crc & szczyt) {
                crc = (crc << 1) ^ p->wielomian;
            } else {
                crc <<= 1;
            }
        }
        crc &= maska;
    }
    if (p->odbij_wynik) {
        crc = odbij(crc, p->szerokosc);
    }
    return (crc ^ p->xor_koncowy) & maska;
}

/* CRC liczone przez moduł sprzętowy STM32F103: wielomian 0x04C11DB7, początek 0xFFFFFFFF,
   bez odbić i bez XOR końcowego, dane wchodzą całymi słowami 32-bitowymi od najstarszego bitu. */
static inline uint32_t crc32_stm32_krok(uint32_t crc, uint32_t slowo)
{
    uint8_t i;

    crc ^= slowo;
    for (i = 0; i < 32; i++) {
        if (crc & 0x80000000UL) {
            crc = (crc << 1) ^ 0x04C11DB7UL;
        } else {
            crc <<= 1;
        }
    }
    return crc;
}

#endif
