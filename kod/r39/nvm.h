/* Rozdział 39.7–39.10: mały blok danych w pamięci nieulotnej czterech rodzin.

                 STC8H8K64U          ATmega328P        PIC18F45K22       Blue Pill
     pamięć      EEPROM (IAP)        EEPROM            EEPROM            ostatnia strona Flash
     kasowanie   sektor 512 B        bajt, samo        bajt, samo        strona 1 KB
   Wspólny interfejs: nvm_wczytaj() i nvm_zapisz() dla bloku do 255 bajtów od początku obszaru.
   nvm_zapisz() zwraca 0, gdy zapis się powiódł. */
#ifndef NVM_H
#define NVM_H
#include <stdint.h>

#if defined(__SDCC)     /* ===== STC8H8K64U: Flash z kasowaniem sektorami, przez IAP =========== */
#include "stc8h.h"

#define IAP_CZYTAJ      1
#define IAP_PROGRAMUJ   2
#define IAP_KASUJ       3

/* Jedno polecenie IAP; zwraca odczytany bajt. Procesor stoi, dopóki polecenie trwa. */
static uint8_t iap(uint8_t polecenie, uint16_t adres, uint8_t bajt)
{
    IAP_CONTR = 0x80;                   /* IAPEN */
    IAP_TPS = 24;                       /* zegar 24 MHz */
    IAP_CMD = polecenie;
    IAP_ADDRH = (uint8_t)(adres >> 8);
    IAP_ADDRL = (uint8_t)adres;
    IAP_DATA = bajt;
    IAP_TRIG = 0x5A;                    /* sekwencja odblokowująca */
    IAP_TRIG = 0xA5;
    __asm
        nop
    __endasm;
    bajt = IAP_DATA;
    return bajt;
}

static uint8_t iap_koniec(void)         /* wyłącz IAP; zwraca niezerową wartość po błędzie */
{
    uint8_t blad = IAP_CONTR & 0x10;    /* CMD_FAIL */

    IAP_CONTR = 0;
    IAP_CMD = 0;
    IAP_TRIG = 0;
    return blad;
}

static void nvm_wczytaj(uint8_t *bufor, uint8_t n)
{
    uint8_t i;

    for (i = 0; i < n; i++) {
        bufor[i] = iap(IAP_CZYTAJ, i, 0);
    }
    iap_koniec();
}

static uint8_t nvm_zapisz(const uint8_t *bufor, uint8_t n)
{
    uint8_t i;

    iap(IAP_KASUJ, 0, 0);               /* cały sektor 0: 512 bajtów, 4–6 ms */
    for (i = 0; i < n; i++) {
        iap(IAP_PROGRAMUJ, i, bufor[i]);
    }
    return iap_koniec();
}

#elif defined(__AVR__)  /* ===== ATmega328P: EEPROM, 1024 bajty ================================ */
#include <avr/io.h>
#include <avr/interrupt.h>

static uint8_t ee_czytaj(uint16_t adres)
{
    while (EECR & (1 << EEPE)) {        /* poprzedni zapis jeszcze trwa */
    }
    EEAR = adres;
    EECR |= (1 << EERE);                /* odczyt: wynik od razu w EEDR */
    return EEDR;
}

static void ee_pisz(uint16_t adres, uint8_t bajt)
{
    uint8_t sreg;

    if (ee_czytaj(adres) == bajt) {     /* bez zmian: nie zużywaj komórki */
        return;
    }
    EEAR = adres;
    EEDR = bajt;
    sreg = SREG;
    cli();                              /* dwa zapisy muszą paść w odstępie do 4 taktów */
    EECR |= (1 << EEMPE);               /* odblokuj */
    EECR |= (1 << EEPE);                /* zapisz: kasowanie i programowanie, 3,4 ms */
    SREG = sreg;
}

static void nvm_wczytaj(uint8_t *bufor, uint8_t n)
{
    uint8_t i;

    for (i = 0; i < n; i++) {
        bufor[i] = ee_czytaj(i);
    }
}

static uint8_t nvm_zapisz(const uint8_t *bufor, uint8_t n)
{
    uint8_t i;

    for (i = 0; i < n; i++) {
        ee_pisz(i, bufor[i]);
    }
    return 0;
}

#elif defined(__XC8)    /* ===== PIC18F45K22: EEPROM, 256 bajtów =============================== */
#include <xc.h>

static uint8_t ee_czytaj(uint8_t adres)
{
    EEADR = adres;
    EECON1bits.EEPGD = 0;               /* pamięć danych, nie programu */
    EECON1bits.CFGS = 0;
    EECON1bits.RD = 1;
    return EEDATA;
}

static void ee_pisz(uint8_t adres, uint8_t bajt)
{
    uint8_t gie;

    if (ee_czytaj(adres) == bajt) {
        return;
    }
    EEADR = adres;
    EEDATA = bajt;
    EECON1bits.EEPGD = 0;
    EECON1bits.CFGS = 0;
    EECON1bits.WREN = 1;                /* zezwolenie na zapis */
    gie = INTCONbits.GIE;
    INTCONbits.GIE = 0;                 /* sekwencji nie może rozdzielić przerwanie */
    EECON2 = 0x55;                      /* sekwencja odblokowująca */
    EECON2 = 0xAA;
    EECON1bits.WR = 1;                  /* start: kasowanie i zapis, około 4 ms */
    INTCONbits.GIE = gie ? 1 : 0;
    while (EECON1bits.WR) {             /* sprzęt zeruje WR po zakończeniu */
    }
    EECON1bits.WREN = 0;
}

static void nvm_wczytaj(uint8_t *bufor, uint8_t n)
{
    uint8_t i;

    for (i = 0; i < n; i++) {
        bufor[i] = ee_czytaj(i);
    }
}

static uint8_t nvm_zapisz(const uint8_t *bufor, uint8_t n)
{
    uint8_t i;

    for (i = 0; i < n; i++) {
        ee_pisz(i, bufor[i]);
    }
    return EECON1bits.WRERR;            /* 1: zapis przerwany resetem */
}

#else                   /* ===== Blue Pill: ostatnia strona pamięci Flash (1 KB) =============== */
#include "stm32f103xb.h"

#define NVM_ADRES   0x0800FC00UL        /* strona 63 układu z 64 KB pamięci */

static void flash_czekaj(void)
{
    while (FLASH->SR & FLASH_SR_BSY) {
    }
}

static void nvm_wczytaj(uint8_t *bufor, uint8_t n)
{
    const uint8_t *p = (const uint8_t *)NVM_ADRES;  /* Flash czyta się jak zwykłą pamięć */
    uint8_t i;

    for (i = 0; i < n; i++) {
        bufor[i] = p[i];
    }
}

static uint8_t nvm_zapisz(const uint8_t *bufor, uint8_t n)
{
    volatile uint16_t *p = (volatile uint16_t *)NVM_ADRES;
    uint8_t i, blad;

    FLASH->KEYR = 0x45670123UL;         /* dwa klucze odblokowują rejestr CR */
    FLASH->KEYR = 0xCDEF89ABUL;
    flash_czekaj();
    FLASH->CR = FLASH_CR_PER;           /* kasowanie strony */
    FLASH->AR = NVM_ADRES;
    FLASH->CR = FLASH_CR_PER | FLASH_CR_STRT;
    __NOP();                            /* errata 2.2.11: BSY ustawia się z opóźnieniem jednego taktu */
    flash_czekaj();                     /* 20–40 ms */
    FLASH->CR = FLASH_CR_PG;            /* programowanie: słowami 16-bitowymi */
    for (i = 0; i < n; i += 2) {
        uint16_t slowo = bufor[i];

        if ((uint8_t)(i + 1U) < n) {
            slowo |= (uint16_t)((uint16_t)bufor[i + 1] << 8);
        } else {
            slowo |= 0xFF00U;           /* nieparzysta długość: dopełnij jedynkami */
        }
        *p++ = slowo;
        flash_czekaj();
    }
    blad = (FLASH->SR & (FLASH_SR_PGERR | FLASH_SR_WRPRTERR)) ? 1 : 0;
    FLASH->SR = FLASH_SR_PGERR | FLASH_SR_WRPRTERR | FLASH_SR_EOP;  /* flagi kasuje zapis 1 */
    FLASH->CR = FLASH_CR_LOCK;          /* zablokuj z powrotem */
    return blad;
}
#endif

#endif
