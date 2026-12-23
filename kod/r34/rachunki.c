/* Rozdział 34.1–34.4: rachunki bez sprzętu.
   1. Pierścień dwóch rejestrów: wymiana bajtów takt po takcie.
   2. SPI programowe w czterech trybach na tle modelu układu podrzędnego.
   3. Dobór dzielnika zegara i czas przesłania bloku. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "pierscien.h"
#include "podrzedny.h"
#include "dzielniki.h"
#include "mcp3008.h"

static void wyslij_hex(uint8_t x)
{
    static const char CYFRY[] = "0123456789ABCDEF";

    wyslij_znak(CYFRY[x >> 4]);
    wyslij_znak(CYFRY[x & 0x0FU]);
}

static void wyslij_bity(uint8_t x)
{
    uint8_t i;

    for (i = 0; i < 8; i++) {
        wyslij_znak((x & 0x80U) ? '1' : '0');
        x <<= 1;
    }
}

/* --- 2. Linie SPI programowego prowadzą do modelu, a nie do pinów ---------------------- */
static podrzedny_t uklad;
static uint8_t linia_mosi, linia_sck;
static uint8_t miso_przed_zboczem;          /* to widzi nadrzędny, gdy próbkuje na zboczu */
static char slad_sck[18], slad_mosi[18];    /* stan linii: spoczynek i po każdym z 16 zboczy */
static uint8_t slad_n;

static void zegar(uint8_t poziom)
{
    linia_sck = poziom;
    miso_przed_zboczem = uklad.miso;        /* układ podrzędny reaguje z opóźnieniem */
    podrzedny_zegar(&uklad, poziom, linia_mosi);
    if (slad_n < 17) {
        slad_sck[slad_n] = poziom ? '1' : '0';
        slad_mosi[slad_n] = linia_mosi ? '1' : '0';
        slad_n++;
    }
}

#define SPI_SCK(poziom)     zegar((uint8_t)(poziom))
#define SPI_MOSI(poziom)    (linia_mosi = (uint8_t)((poziom) != 0))
#define SPI_MISO()          (miso_przed_zboczem)
#include "spi_prog.h"

static void wymiana(uint8_t tryb_nad, uint8_t tryb_pod)
{
    uint8_t odebrany, u_podrzednego;

    slad_n = 0;
    linia_mosi = 0;
    spi_prog_spoczynek(tryb_nad);
    podrzedny_wybierz(&uklad, tryb_pod, linia_sck, 0x3C);
    odebrany = spi_prog_transfer(tryb_nad, 0xA3);
    u_podrzednego = podrzedny_zwolnij(&uklad);
    slad_sck[slad_n] = 0;
    slad_mosi[slad_n] = 0;
    wyslij_tekst("nadrzedny tryb ");
    wyslij_znak((char)('0' + tryb_nad));
    wyslij_tekst(", podrzedny tryb ");
    wyslij_znak((char)('0' + tryb_pod));
    wyslij_tekst("\r\n  SCK  ");
    wyslij_tekst(slad_sck);
    wyslij_tekst("\r\n  MOSI ");
    wyslij_tekst(slad_mosi);
    wyslij_tekst("\r\n  nadrzedny odebral ");
    wyslij_hex(odebrany);
    wyslij_tekst(", podrzedny odebral ");
    wyslij_hex(u_podrzednego);
    wyslij_tekst("\r\n");
}

/* --- 3. Dzielniki ------------------------------------------------------------------------ */
static void wiersz(const char *nazwa, uint32_t f_clk, uint32_t dzielnik)
{
    uint32_t f_sck = f_clk / dzielnik;

    wyslij_tekst("  ");
    wyslij_tekst(nazwa);
    wyslij_tekst(": dzielnik ");
    wyslij_liczbe(dzielnik);
    wyslij_tekst(", f_SCK = ");
    wyslij_liczbe(f_sck);
    wyslij_tekst(" Hz, 1024 bajty w ");
    wyslij_liczbe(spi_czas_us(1024UL, f_sck));
    wyslij_tekst(" us\r\n");
}

static void dzielniki(uint32_t f_max)
{
    wyslij_tekst("f_max = ");
    wyslij_liczbe(f_max);
    wyslij_tekst(" Hz\r\n");
    wiersz("STC8H 24 MHz", 24000000UL, 1UL << spi_wykladnik(24000000UL, f_max, 2, 5));
    wiersz("ATmega 16 MHz", 16000000UL, 1UL << spi_wykladnik(16000000UL, f_max, 1, 7));
    wiersz("PIC18 16 MHz", 16000000UL, spi_dzielnik_krok(16000000UL, f_max, 4));
    wiersz("STM32 8 MHz", 8000000UL, 1UL << spi_wykladnik(8000000UL, f_max, 1, 8));
    wiersz("STM32 72 MHz", 72000000UL, 1UL << spi_wykladnik(72000000UL, f_max, 1, 8));
}

int main(void)
{
    static pierscien_t p;
    uint8_t i;

    start_init();
    wyslij_tekst("takt nadrzedny podrzedny\r\n");
    p.nadrzedny = 0xA3;
    p.podrzedny = 0x3C;
    for (i = 0; i <= 8; i++) {
        wyslij_znak((char)('0' + i));
        wyslij_tekst("    ");
        wyslij_bity(p.nadrzedny);
        wyslij_tekst("  ");
        wyslij_bity(p.podrzedny);
        wyslij_tekst("\r\n");
        pierscien_takt(&p);
    }
    p.nadrzedny = 0xA3;
    p.podrzedny = 0x3C;
    for (i = 0; i < 8; i++) {
        pierscien_takt_lsb(&p);
    }
    wyslij_tekst("LSB pierwszy: ");
    wyslij_hex(p.nadrzedny);
    wyslij_znak(' ');
    wyslij_hex(p.podrzedny);
    wyslij_tekst("\r\nodwroc_bity(A3) = ");
    wyslij_hex(odwroc_bity(0xA3));
    wyslij_tekst(", odwroc_bity(01) = ");
    wyslij_hex(odwroc_bity(0x01));
    wyslij_tekst("\r\n");

    for (i = 0; i < 4; i++) {
        wymiana(i, i);
    }
    wymiana(0, 3);                      /* to samo zbocze próbkujące: działa */
    wymiana(0, 1);                      /* przeciwne zbocze próbkujące: przesunięcie o bit */

    dzielniki(3600000UL);
    dzielniki(1000000UL);

    wyslij_tekst("MCP3008 kanal 5: polecenie ");
    wyslij_hex(mcp3008_polecenie(5));
    wyslij_tekst(", odebrane 02 9A -> kod ");
    wyslij_liczbe(mcp3008_wynik(0x02, 0x9A));
    wyslij_tekst(", ");
    wyslij_liczbe(kod_na_mv(mcp3008_wynik(0x02, 0x9A), 5000));
    wyslij_tekst(" mV\r\nkoniec\r\n");
    while (1) {
    }
}
