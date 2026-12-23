/* Rozdział 47: ile trwają funkcje rozdziału. Czas mierzy licznik przerwań 1 ms.
   Każda funkcja ma własne opakowanie (-> 45.9). */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "sekcja.h"
#include "tyk.h"
#include "lfsr.h"
#include "manchester.h"
#include "hamming.h"
#include "ramki.h"

static volatile uint16_t milisekundy;

void tyk_przerwanie(void)               /* wykonuje się w przerwaniu, co 1 ms */
{
    milisekundy++;
}

static uint16_t teraz(void)
{
    sekcja_t s;
    uint16_t t;

    SEKCJA_START(s);                    /* 16 bitów na rdzeniu 8-bitowym: atomowo (-> 17.6) */
    t = milisekundy;
    SEKCJA_KONIEC(s);
    return t;
}

static uint16_t stan16 = 0xACE1U;
static uint32_t stan32 = 0xACE1ACE1UL;
static uint8_t pamiec[9] = { 0x91, 0x01, 0x4B, 0x46, 0x7F, 0xFF, 0x0C, 0x10, 0x70 };
static const uint16_t odczepy16 = 0x002DU;      /* lfsr_odczepy(0xB400, 16) */
static const uint16_t maska16 = LFSR16_MASKA;

static uint16_t f_galois(void) { stan16 = lfsr_galois(stan16, maska16); return stan16; }
static uint16_t f_fib(void)    { stan16 = lfsr_fib(stan16, odczepy16, 16); return stan16; }
static uint16_t f_lfsr32(void) { stan32 = lfsr32_krok(stan32); return (uint16_t)stan32; }
static uint16_t f_bajt(void)   { return los_bajt(); }
static uint16_t f_xorshift(void) { stan16 = xorshift16(stan16); return stan16; }
static uint16_t f_man_koduj(uint8_t b) { return man_koduj(b); }

static uint16_t f_man_dekoduj(uint8_t b)
{
    uint8_t wynik = 0;

    (void)man_dekoduj((uint16_t)(0x6699U ^ ((uint16_t)(b & 1U) << 3)), &wynik);
    return wynik;
}

static uint16_t f_ham_koduj(uint8_t b) { return ham74_koduj((uint8_t)(b & 0x0FU)); }

static uint16_t f_ham_dekoduj(uint8_t b)
{
    uint8_t s;

    return (uint16_t)(ham74_dekoduj((uint8_t)(b & 0x7FU), &s) + s);
}

static uint16_t f_crc(uint8_t b)
{
    pamiec[2] = b;
    return ow_crc8(pamiec, 9);
}

static uint16_t licz(uint8_t wariant, uint16_t n)
{
    uint8_t b = (uint8_t)(n * 37U);

    switch (wariant) {
    case 0:  return b;
    case 1:  return f_galois();
    case 2:  return f_fib();
    case 3:  return f_lfsr32();
    case 4:  return f_bajt();
    case 5:  return f_xorshift();
    case 6:  return f_man_koduj(b);
    case 7:  return f_man_dekoduj(b);
    case 8:  return f_ham_koduj(b);
    case 9:  return f_ham_dekoduj(b);
    default: return f_crc(b);
    }
}

int main(void)
{
    static const char *const nazwy[] = {
        "sam argument      ", "lfsr_galois, 16 b ", "lfsr_fib, 16 b    ", "lfsr32_krok       ",
        "los_bajt          ", "xorshift16        ", "man_koduj         ", "man_dekoduj       ",
        "ham74_koduj       ", "ham74_dekoduj     ", "ow_crc8, 9 bajtow " };
    uint8_t wariant;
    uint16_t n, ile, start, czas, suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("kolumny: funkcja, liczba wywolan, czas [ms], suma kontrolna\r\n");
    for (wariant = 0; wariant < 11U; wariant++) {
        stan16 = 0xACE1U;
        stan32 = 0xACE1ACE1UL;
        los_ziarno(0xACE1U);
        ile = (uint16_t)((wariant == 10U) ? 1000U : 10000U);
        suma = 0;
        start = teraz();
        for (n = 0; n < ile; n++) {
            suma = (uint16_t)(suma + licz(wariant, n));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        wyslij_tekst("  ");
        wyslij_liczbe(ile);
        wyslij_tekst("  ");
        wyslij_liczbe(czas);
        wyslij_tekst("  ");
        wyslij_liczbe(suma);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
