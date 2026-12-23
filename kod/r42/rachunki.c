/* Rozdział 42: rachunki bez sprzętu – odległość Hamminga, proste sumy kontrolne, dzielenie
   wielomianów, CRC bitowe, ogólne i tablicowe, liczenie błędów niewykrytych.
   Wydruk przez UART zestawu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sumy.h"
#include "crc.h"
#include "crc_tablice.h"

#if defined(__SDCC)
#define W_XDATA     __xdata
#else
#define W_XDATA
#endif

static void hex(uint32_t x, uint8_t cyfr)
{
    static const char znaki[] = "0123456789ABCDEF";

    wyslij_tekst("0x");
    while (cyfr--) {
        wyslij_znak(znaki[(uint8_t)(x >> (4U * cyfr)) & 0x0FU]);
    }
}

static void dwojkowo(uint32_t x, uint8_t bitow)
{
    while (bitow--) {
        wyslij_znak(((x >> bitow) & 1UL) ? '1' : '0');
    }
}

/* --- 42.1: odległość Hamminga -------------------- */

/* Trzy sposoby zapisania czterech bitów danych d3..d0. */
static uint8_t koduj(uint8_t rodzaj, uint8_t d)
{
    uint8_t d0 = d & 1U, d1 = (d >> 1) & 1U, d2 = (d >> 2) & 1U, d3 = (d >> 3) & 1U;

    if (rodzaj == 0) {
        return d;                                       /* bez nadmiaru: 4 bity */
    }
    if (rodzaj == 1) {
        return (uint8_t)(d | (parzystosc(d) << 4));     /* bit parzystości: 5 bitów */
    }
    return (uint8_t)(d | ((d0 ^ d1 ^ d3) << 4)          /* kod Hamminga (7,4): trzy bity */
                       | ((d0 ^ d2 ^ d3) << 5)          /* parzystości, każdy pilnuje */
                       | ((d1 ^ d2 ^ d3) << 6));        /* innej trójki bitów danych */
}

/* Najmniejsza odległość między dwoma różnymi słowami kodu. */
static uint8_t odleglosc_min(uint8_t rodzaj)
{
    uint8_t a, b, d, najmniejsza = 8;

    for (a = 0; a < 16; a++) {
        for (b = (uint8_t)(a + 1U); b < 16; b++) {
            d = odleglosc(koduj(rodzaj, a), koduj(rodzaj, b));
            if (d < najmniejsza) {
                najmniejsza = d;
            }
        }
    }
    return najmniejsza;
}

static void hamming(void)
{
    static const char *const nazwy[] = { "4 bity bez nadmiaru", "4 bity + parzystosc",
                                         "kod Hamminga (7,4) " };
    uint8_t i;

    wyslij_tekst("odleglosc Hamminga\r\n  0x35 i 0x36: ");
    wyslij_liczbe(odleglosc(0x35, 0x36));
    wyslij_tekst("   0x00 i 0xFF: ");
    wyslij_liczbe(odleglosc(0x00, 0xFF));
    wyslij_tekst("\r\nnajmniejsza odleglosc kodu\r\n");
    for (i = 0; i < 3; i++) {
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[i]);
        wyslij_tekst(": ");
        wyslij_liczbe(odleglosc_min(i));
        wyslij_tekst("\r\n");
    }
}

/* --- 42.2: proste sumy -------------------- */

static void trzy_sumy(const char *tekst)
{
    uint8_t n = 0;

    while (tekst[n]) {
        n++;
    }
    wyslij_tekst("  ");
    wyslij_tekst(tekst);
    wyslij_tekst(": suma ");
    hex(suma8((const uint8_t *)tekst, n), 2);
    wyslij_tekst("  XOR ");
    hex(suma_xor((const uint8_t *)tekst, n), 2);
    wyslij_tekst("  Fletcher ");
    hex(fletcher16((const uint8_t *)tekst, n), 4);
    wyslij_tekst("  CRC-16 ");
    hex(crc16_bit((const uint8_t *)tekst, n), 4);
    wyslij_tekst("\r\n");
}

static void sumy(void)
{
    wyslij_tekst("sumy kontrolne napisu i trzech jego przeklaman\r\n");
    trzy_sumy("TEMP=25");
    trzy_sumy("TEPM=25");               /* dwa bajty zamienione miejscami */
    trzy_sumy("TEMP=16");               /* dwa błędy, które się znoszą */
    trzy_sumy("TEMP=35");               /* jeden bit */
}

/* --- 42.4: dzielenie wielomianów krok po kroku -------------------- */

static void dzielenie(void)
{
    uint32_t r = 0x34ECUL << 3;         /* wiadomość 11010011101100 i trzy dopisane zera */
    uint8_t poz, i;

    wyslij_tekst("dzielenie 11010011101100 000 przez 1011\r\n  ");
    dwojkowo(r, 17);
    wyslij_tekst("\r\n");
    for (poz = 16; poz >= 3; poz--) {
        if ((r >> poz) & 1UL) {
            wyslij_tekst("  ");
            for (i = 16; i > poz; i--) {
                wyslij_znak(' ');
            }
            wyslij_tekst("1011\r\n  ");
            r ^= 0x0BUL << (poz - 3U);
            dwojkowo(r, 17);
            wyslij_tekst("\r\n");
        }
    }
    wyslij_tekst("  reszta: ");
    dwojkowo(r, 3);
    wyslij_tekst("\r\n");
}

/* --- 42.5-42.7: wartości CRC -------------------- */

static const char wzor[] = "123456789";

static const crc_param_t katalog[] = {
    {  8, 0x07UL,       0x00UL,       0, 0, 0x00UL },           /* CRC-8 */
    {  8, 0x31UL,       0x00UL,       1, 1, 0x00UL },           /* CRC-8 magistrali 1-Wire */
    { 16, 0x1021UL,     0xFFFFUL,     0, 0, 0x0000UL },         /* CRC-16/CCITT-FALSE */
    { 16, 0x1021UL,     0x0000UL,     0, 0, 0x0000UL },         /* CRC-16/XMODEM */
    { 16, 0x1021UL,     0x0000UL,     1, 1, 0x0000UL },         /* CRC-16/KERMIT */
    { 16, 0x8005UL,     0xFFFFUL,     1, 1, 0x0000UL },         /* CRC-16/MODBUS */
    { 32, 0x04C11DB7UL, 0xFFFFFFFFUL, 1, 1, 0xFFFFFFFFUL },     /* CRC-32 */
    { 32, 0x04C11DB7UL, 0xFFFFFFFFUL, 0, 0, 0x00000000UL }      /* CRC-32/MPEG-2 */
};
static const char *const nazwy_crc[] = {
    "CRC-8          ", "CRC-8 1-Wire   ", "CRC-16 CCITT   ", "CRC-16 XMODEM  ",
    "CRC-16 KERMIT  ", "CRC-16 MODBUS  ", "CRC-32         ", "CRC-32 MPEG-2  "
};

static W_XDATA uint8_t bufor[16];

static void wartosci(void)
{
    const uint8_t *w = (const uint8_t *)wzor;
    uint16_t crc;
    uint32_t sprzet;
    uint8_t i;

    wyslij_tekst("CRC napisu 123456789, wersja ogolna\r\n");
    for (i = 0; i < 8; i++) {
        wyslij_tekst("  ");
        wyslij_tekst(nazwy_crc[i]);
        hex(crc_ogolne(&katalog[i], w, 9), (uint8_t)(katalog[i].szerokosc / 4U));
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("te same wartosci z funkcji wyspecjalizowanych\r\n  crc8_bit ");
    hex(crc8_bit(w, 9), 2);
    wyslij_tekst("  crc16_bit ");
    hex(crc16_bit(w, 9), 4);
    wyslij_tekst("  crc16_modbus ");
    hex(crc16_modbus(w, 9), 4);
    wyslij_tekst("  crc32_bit ");
    hex(crc32_bit(w, 9), 8);
    wyslij_tekst("\r\n  crc16_tab ");
    hex(crc16_tab(w, 9), 4);
    wyslij_tekst("  crc16_polbajty ");
    hex(crc16_polbajty(w, 9), 4);
    wyslij_tekst("\r\n");

    /* CRC liczone w dwóch kawałkach */
    crc = crc16_od(0xFFFFU, w, 4);
    crc = crc16_od(crc, w + 4, 5);
    wyslij_tekst("w dwoch kawalkach (4 + 5 bajtow): ");
    hex(crc, 4);

    /* Wiadomość z dopisanym CRC dzieli się bez reszty */
    for (i = 0; i < 9; i++) {
        bufor[i] = w[i];
    }
    bufor[9] = (uint8_t)(crc >> 8);
    bufor[10] = (uint8_t)crc;
    wyslij_tekst("\r\nCRC wiadomosci z dopisanym CRC: ");
    hex(crc16_bit(bufor, 11), 4);

    /* Po co wartość początkowa: zera na początku wiadomości */
    bufor[0] = 0;
    bufor[1] = 0;
    bufor[2] = 0x12;
    bufor[3] = 0x34;
    wyslij_tekst("\r\nzera na poczatku, poczatek 0x0000:  12 34 -> ");
    hex(crc16_od(0, bufor + 2, 2), 4);
    wyslij_tekst("  00 00 12 34 -> ");
    hex(crc16_od(0, bufor, 4), 4);
    wyslij_tekst("\r\nzera na poczatku, poczatek 0xFFFF:  12 34 -> ");
    hex(crc16_od(0xFFFFU, bufor + 2, 2), 4);
    wyslij_tekst("  00 00 12 34 -> ");
    hex(crc16_od(0xFFFFU, bufor, 4), 4);

    /* Model modułu sprzętowego STM32F103: dwa słowa 0x31323334 i 0x35363738 */
    sprzet = crc32_stm32_krok(0xFFFFFFFFUL, 0x31323334UL);
    sprzet = crc32_stm32_krok(sprzet, 0x35363738UL);
    wyslij_tekst("\r\nmodel modulu CRC w STM32, slowa 0x31323334 0x35363738: ");
    hex(sprzet, 8);
    wyslij_tekst("\r\n  to samo wersja ogolna (MPEG-2) z bajtow 12345678:    ");
    hex(crc_ogolne(&katalog[7], w, 8), 8);
    wyslij_tekst("\r\n");
}

/* --- 42.2 i 42.8: ile błędów przechodzi niezauważonych -------------------- */

#define DANYCH 4U
enum { R_SUMA, R_XOR, R_FLETCHER, R_CRC8, R_CRC16, R_ILE };

static W_XDATA uint8_t ramka[DANYCH + 2U];

static uint8_t kontrolnych(uint8_t rodzaj)
{
    return (rodzaj == R_FLETCHER || rodzaj == R_CRC16) ? 2U : 1U;
}

static uint16_t kontrolna(uint8_t rodzaj)
{
    switch (rodzaj) {
    case R_SUMA:     return suma8(ramka, DANYCH);
    case R_XOR:      return suma_xor(ramka, DANYCH);
    case R_FLETCHER: return fletcher16(ramka, DANYCH);
    case R_CRC8:     return crc8_bit(ramka, DANYCH);
    default:         return crc16_bit(ramka, DANYCH);
    }
}

static uint16_t zapisana(uint8_t rodzaj)
{
    if (kontrolnych(rodzaj) == 2U) {
        return (uint16_t)(((uint16_t)ramka[DANYCH] << 8) | ramka[DANYCH + 1U]);
    }
    return ramka[DANYCH];
}

static void przygotuj(uint8_t rodzaj)
{
    uint16_t k;

    ramka[0] = 0x12;
    ramka[1] = 0x00;
    ramka[2] = 0xA5;
    ramka[3] = 0x7E;
    k = kontrolna(rodzaj);
    if (kontrolnych(rodzaj) == 2U) {
        ramka[DANYCH] = (uint8_t)(k >> 8);
        ramka[DANYCH + 1U] = (uint8_t)k;
    } else {
        ramka[DANYCH] = (uint8_t)k;
    }
}

static void odwroc(uint8_t bit)         /* przekłam jeden bit ramki; drugie wywołanie go naprawia */
{
    ramka[bit >> 3] ^= (uint8_t)(0x80U >> (bit & 7U));
}

static void wynik(const char *opis, uint16_t niewykryte, uint16_t wszystkie)
{
    wyslij_tekst(opis);
    wyslij_liczbe(niewykryte);
    wyslij_znak('/');
    wyslij_liczbe(wszystkie);
}

static void eksperyment(void)
{
    static const char *const nazwy[] = { "suma    ", "XOR     ", "Fletcher", "CRC-8   ", "CRC-16  " };
    uint8_t rodzaj, bitow, a, b, k, wzorzec, j;
    uint16_t zle, razem;

    wyslij_tekst("bledy niewykryte / wszystkie, ramka 12 00 A5 7E + bajty kontrolne\r\n");
    for (rodzaj = 0; rodzaj < R_ILE; rodzaj++) {
        przygotuj(rodzaj);
        bitow = (uint8_t)(8U * (DANYCH + kontrolnych(rodzaj)));
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[rodzaj]);

        zle = 0;                                        /* wszystkie błędy jednego bitu */
        for (a = 0; a < bitow; a++) {
            odwroc(a);
            if (kontrolna(rodzaj) == zapisana(rodzaj)) {
                zle++;
            }
            odwroc(a);
        }
        wynik("  1 bit: ", zle, bitow);

        zle = 0;                                        /* wszystkie pary bitów */
        razem = 0;
        for (a = 0; a < bitow; a++) {
            odwroc(a);
            for (b = (uint8_t)(a + 1U); b < bitow; b++) {
                odwroc(b);
                if (kontrolna(rodzaj) == zapisana(rodzaj)) {
                    zle++;
                }
                razem++;
                odwroc(b);
            }
            odwroc(a);
        }
        wynik("  2 bity: ", zle, razem);

        zle = 0;                                        /* wszystkie paczki błędów do 8 bitów: */
        razem = 0;                                      /* wzorzec zaczyna się jedynką */
        for (a = 0; a < bitow; a++) {
            for (k = 0; k < 128; k++) {
                wzorzec = (uint8_t)(2U * k + 1U);
                for (j = 0; j < 8; j++) {
                    if (((wzorzec >> j) & 1U) && (uint8_t)(a + j) >= bitow) {
                        break;                          /* paczka wystaje poza ramkę */
                    }
                }
                if (j < 8) {
                    continue;
                }
                for (j = 0; j < 8; j++) {
                    if ((wzorzec >> j) & 1U) {
                        odwroc((uint8_t)(a + j));
                    }
                }
                if (kontrolna(rodzaj) == zapisana(rodzaj)) {
                    zle++;
                }
                razem++;
                for (j = 0; j < 8; j++) {
                    if ((wzorzec >> j) & 1U) {
                        odwroc((uint8_t)(a + j));
                    }
                }
            }
        }
        wynik("  paczki do 8 bitow: ", zle, razem);
        wyslij_tekst("\r\n");
    }
}

int main(void)
{
    start_init();
    hamming();
    sumy();
    dzielenie();
    wartosci();
    eksperyment();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
