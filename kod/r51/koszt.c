/* Rozdział 51.3: ile kosztują rachunki miernika. Czas mierzy licznik przerwań 1 ms.
   Każda funkcja ma własne opakowanie (-> 45.9); wariant zerowy to sama pętla z wywołaniem
   pustego opakowania i odejmujemy go od pozostałych.
   Sprzęt zastępują tu zmienne: procedury przerwań miernika wywołujemy jak zwykłe funkcje,
   żeby zmierzyć, ile trwa ich treść (bez wejścia w przerwanie i powrotu). */
#include <stdint.h>
#include "start.h"
#include "sekcja.h"
#include "tyk.h"
#include "miernik.h"
#include "wyswietlacz.h"
#include "rachunek_inne.h"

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

/* --- sprzęt zastępczy: liczniki rosną przy każdym odczycie --- */
static volatile uint16_t atrapa_zbocza, atrapa_czas;
static volatile uint8_t atrapa_port;

void sprzet_init(void) { }
uint16_t sprzet_licznik_zboczy(void) { return atrapa_zbocza += 3U; }
uint16_t sprzet_licznik_czasu(void) { return atrapa_czas += 2000U; }
void sprzet_przechwyt(uint8_t wlacz) { atrapa_port = wlacz; }
void sprzet_segmenty(uint8_t kod) { atrapa_port = kod; }
void sprzet_cyfra(uint8_t maska) { atrapa_port = maska; }
void sprzet_przedrostek(uint8_t p) { atrapa_port = p; }

static const uint32_t dt_start = 400000UL;      /* stała w pamięci, nie w wywołaniu (-> 45.9) */

/* Argument n: z niego liczba okresów 1...1024 i czas 0,2...0,23 s */
static uint16_t f_pusta(uint16_t n)
{
    return n;
}

static uint16_t f_pisemnie(uint16_t n)          /* cyfry z odejmowania: ta jest w mierniku */
{
    return (uint16_t)czest_mhz((uint16_t)((n & 1023U) + 1U), dt_start + n * 33UL);
}

static uint16_t f_dzielenie(uint16_t n)         /* cyfry z dzielenia */
{
    return (uint16_t)czest_mhz_dziel((uint16_t)((n & 1023U) + 1U), dt_start + n * 33UL);
}

static uint16_t f_64(uint16_t n)                /* wynik pośredni w 64 bitach */
{
    return (uint16_t)czest_mhz_64((uint16_t)((n & 1023U) + 1U), dt_start + n * 33UL);
}

static uint16_t f_wskazanie(uint16_t n)
{
    wskazanie_t w;

    na_wskazanie(dt_start + n * 33UL, WYKL_MHZ, &w);
    return (uint16_t)(w.cyfra[0] + w.cyfra[3] + w.kropka);
}

static uint16_t f_zbocze(uint16_t n)            /* treść przerwania zbocza */
{
    m_ile_okna = m_ile;                 /* żeby nie zadziałał limit zboczy */
    miernik_zbocze((uint16_t)(n * 37U));
    return (uint16_t)m_ostatni;
}

static uint16_t f_tyk(uint16_t n)               /* treść przerwania 1 ms */
{
    (void)n;
    wyswietlacz_krok();
    miernik_tyk();
    return (uint16_t)m_zbocza;
}

static uint16_t f_tyk_bramka(uint16_t n)        /* najdłuższa droga: koniec okna i bramki */
{
    (void)n;
    m_ms_okna = OKNO_MS - 1U;
    m_ms_bramki = BRAMKA_MS - 1U;
    wyswietlacz_krok();
    miernik_tyk();
    return (uint16_t)m_zbocza;
}

#define WARIANTOW 8U

static uint16_t licz(uint8_t wariant, uint16_t n)
{
    switch (wariant) {
    case 0:  return f_pusta(n);
    case 1:  return f_pisemnie(n);
    case 2:  return f_dzielenie(n);
    case 3:  return f_64(n);
    case 4:  return f_wskazanie(n);
    case 5:  return f_zbocze(n);
    case 6:  return f_tyk(n);
    default: return f_tyk_bramka(n);
    }
}

static void liczba(uint16_t x)
{
    char cyfry[5];
    uint8_t n = 0;

    wyslij_znak(' ');
    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10U));
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

int main(void)
{
    static const char *const nazwy[WARIANTOW] = {
        "pusta petla     ", "czest_mhz       ", "czest_mhz_dziel ", "czest_mhz_64    ",
        "na_wskazanie    ", "miernik_zbocze  ", "tyk (1 ms)      ", "tyk z bramka    " };
    /* krótkie funkcje wołamy 20 000 razy, długie 2000 razy */
    static const uint16_t wywolan[WARIANTOW] = { 20000, 2000, 2000, 2000, 2000, 20000,
                                                 20000, 20000 };
    uint8_t wariant;
    uint16_t n, start, czas, suma;

    start_init();
    tyk_init();
    PRZERWANIA_WLACZ();
    wyslij_tekst("kolumny: funkcja, liczba wywolan, czas [ms], suma kontrolna\r\n");
    for (wariant = 0; wariant < WARIANTOW; wariant++) {
        m_czas = 0;
        m_zbocza = 0;
        m_ile = 0;
        m_ms_okna = 0;
        m_ms_bramki = 0;
        m_tryb = TRYB_OKRES;
        atrapa_zbocza = 0;
        atrapa_czas = 0;
        suma = 0;
        start = teraz();
        for (n = 0; n < wywolan[wariant]; n++) {
            suma = (uint16_t)(suma + licz(wariant, n));
        }
        czas = (uint16_t)(teraz() - start);     /* różnica modulo 2^16 (-> 16.5) */
        wyslij_tekst("  ");
        wyslij_tekst(nazwy[wariant]);
        liczba(wywolan[wariant]);
        liczba(czas);
        liczba(suma);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
