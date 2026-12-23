/* Rozdział 41: rachunki bez sprzętu – model kanału DMA, bufor kołowy odbioru, przepustowość
   ADC z DMA, nastawy czasu bitu CAN, filtry akceptacji. Wydruk przez UART zestawu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "dma_model.h"
#include "can_rachunki.h"

#if defined(__SDCC)
#define W_XDATA     __xdata
#else
#define W_XDATA
#endif

static void pokaz(const char *opis, uint32_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

static void hex(uint32_t x, uint8_t cyfr)
{
    static const char znaki[] = "0123456789ABCDEF";

    while (cyfr--) {
        wyslij_znak(znaki[(uint8_t)(x >> (4U * cyfr)) & 0x0FU]);
    }
}

#define ROZMIAR 16U
static W_XDATA uint8_t bufor[ROZMIAR];

static void dma(void)
{
    static const char tekst[] = "ALA MA KOTA, A KOT MA ALE.";
    dma_t d;
    uint8_t i, z;

    wyslij_tekst("DMA, tryb zwykly: 20 zadan przy liczniku 16\r\n ");
    dma_start(&d, bufor, ROZMIAR, 0);
    for (i = 0; i < 20; i++) {
        z = dma_zadanie(&d, (uint8_t)tekst[i]);
        if (z) {
            pokaz(z == DMA_POLOWA ? "  polowa po " : "  koniec po ", i + 1U);
        }
    }
    pokaz("  licznik ", d.licznik);
    wyslij_tekst("  bufor: ");
    for (i = 0; i < ROZMIAR; i++) {
        wyslij_znak((char)bufor[i]);
    }
    wyslij_tekst("\r\nDMA, tryb kolowy: 26 zadan przy liczniku 16\r\n ");
    dma_start(&d, bufor, ROZMIAR, 1);
    for (i = 0; i < 26; i++) {
        z = dma_zadanie(&d, (uint8_t)tekst[i]);
        if (z) {
            pokaz(z == DMA_POLOWA ? "  polowa po " : "  koniec po ", i + 1U);
        }
    }
    pokaz("  licznik ", d.licznik);
    wyslij_tekst("  bufor: ");
    for (i = 0; i < ROZMIAR; i++) {
        wyslij_znak((char)bufor[i]);
    }
    wyslij_tekst("\r\n");
}

/* Odbiór ramek o zmiennej długości: po każdej ramce (przerwa na linii) program sprawdza,
   ile bajtów przybyło, i wyjmuje je z bufora kołowego. */
static void ramki(void)
{
    static const char *const ramka[] = { "START", "POMIAR 1234", "STOP", "KONIEC PRACY" };
    dma_t d;
    uint16_t odczyt = 0;
    uint8_t r, i;

    wyslij_tekst("odbior ramek przez DMA w trybie kolowym, bufor 16\r\n");
    dma_start(&d, bufor, ROZMIAR, 1);
    for (r = 0; r < 4; r++) {
        uint16_t ile;

        for (i = 0; ramka[r][i] != 0; i++) {
            dma_zadanie(&d, (uint8_t)ramka[r][i]);
        }
        ile = dma_nowych(ROZMIAR, d.licznik, odczyt);       /* tu: przerwanie IDLE */
        pokaz("  licznik ", d.licznik);
        pokaz(d.licznik < 10 ? "   pozycja " : "  pozycja ", dma_pozycja(ROZMIAR, d.licznik));
        pokaz(ile < 10 ? "   nowych  " : "  nowych ", ile);
        wyslij_tekst("  [");
        while (ile--) {
            wyslij_znak((char)bufor[odczyt]);
            odczyt = (uint16_t)((odczyt + 1U) & (ROZMIAR - 1U));
        }
        wyslij_tekst("]\r\n");
    }
}

static void adc(void)
{
    static const uint16_t probkowanie[] = { 3, 111, 479 };    /* 1,5; 55,5; 239,5 taktu */
    uint8_t i;

    wyslij_tekst("ADC z DMA, zegar ADC 4 MHz: f_s, bufor dla polowy co 10 ms, przerwan/s\r\n");
    for (i = 0; i < 3; i++) {
        uint32_t fs = adc_fs(4000000UL, probkowanie[i]);
        uint16_t n = adc_bufor(fs, 10);

        pokaz("  ", fs);
        pokaz(" Hz   bufor ", n);
        pokaz("   przerwan ", (2UL * fs) / n);
        pokaz(" zamiast ", fs);
        wyslij_tekst("\r\n");
    }
}

static void can_bit(void)
{
    static const uint32_t zegar[] = { 8000000UL, 36000000UL };
    static const uint32_t predkosc[] = { 125000UL, 250000UL, 500000UL, 1000000UL, 800000UL };
    can_bit_t w;
    uint8_t z, p;

    wyslij_tekst("CAN: zegar, predkosc -> BRP, BS1, BS2, N, punkt [promile], BTR, tolerancja [ppm]\r\n");
    for (z = 0; z < 2; z++) {
        for (p = 0; p < 5; p++) {
            pokaz("  ", zegar[z] / 1000000UL);
            pokaz(" MHz  ", predkosc[p] / 1000UL);
            wyslij_tekst(" kb/s: ");
            if (!can_dobierz(zegar[z], predkosc[p], 875, &w)) {
                wyslij_tekst("brak dokladnych nastaw\r\n");
                continue;
            }
            pokaz("", w.brp);
            pokaz(", ", w.bs1);
            pokaz(", ", w.bs2);
            pokaz(", ", w.n);
            pokaz(", ", w.punkt);
            wyslij_tekst(", 0x");
            hex(can_btr(&w, 1), 8);
            pokaz(", ", can_tolerancja_ppm(&w, 1));
            wyslij_tekst("\r\n");
        }
    }
}

static void can_filtry(void)
{
    static const uint16_t grupa_a[] = { 0x120, 0x121, 0x122, 0x123 };
    static const uint16_t grupa_b[] = { 0x100, 0x180, 0x200 };
    static const uint16_t proby[] = { 0x120, 0x123, 0x124, 0x320 };
    uint16_t wzorzec, maska;
    uint8_t i;

    wyslij_tekst("CAN, filtry: grupa -> wzorzec, maska, ile identyfikatorow przechodzi\r\n");
    can_maska_grupy(grupa_a, 4, &wzorzec, &maska);
    wyslij_tekst("  120..123:      0x");
    hex(wzorzec, 3);
    wyslij_tekst(", 0x");
    hex(maska, 3);
    pokaz(", ", can_ile_przechodzi(maska));
    wyslij_tekst("   rejestry: 0x");
    hex(CAN_F32_STD(wzorzec), 8);
    wyslij_tekst(", 0x");
    hex(CAN_F32_MASKA(maska), 8);
    wyslij_tekst("\r\n    proba:");
    for (i = 0; i < 4; i++) {
        wyslij_tekst("  ");
        hex(proby[i], 3);
        wyslij_tekst(can_pasuje(proby[i], wzorzec, maska) ? " tak" : " nie");
    }
    can_maska_grupy(grupa_b, 3, &wzorzec, &maska);
    wyslij_tekst("\r\n  100, 180, 200: 0x");
    hex(wzorzec, 3);
    wyslij_tekst(", 0x");
    hex(maska, 3);
    pokaz(", ", can_ile_przechodzi(maska));
    wyslij_tekst("\r\n");
}

int main(void)
{
    start_init();
    dma();
    ramki();
    adc();
    can_bit();
    can_filtry();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
