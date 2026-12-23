/* Rozdział 48.7: model sterownika HD44780 do uruchamiania w symulatorze, bez wyświetlacza.
   Dostarcza makra dla lcd.h. Czas jest wirtualny: płynie tylko w LCD_CZEKAJ_US().
   Model pilnuje czasów z noty katalogowej: rozkaz wysłany, zanim sterownik skończył poprzedni,
   zwiększa licznik ml_za_wczesnie i przepada. */
#ifndef MODEL_LCD_H
#define MODEL_LCD_H
#include <stdint.h>

#define ML_START_8BITOW     0U      /* tuż po włączeniu zasilania */
#define ML_START_4BITY      1U      /* sterownik został w trybie 4-bitowym (reset procesora) */
#define ML_START_W_POLOWIE  2U      /* jak wyżej, a do tego czeka na drugi półbajt */

static uint32_t ml_czas;            /* mikrosekundy */
static uint32_t ml_wolny_od;        /* od tej chwili sterownik przyjmuje następny rozkaz */
static uint8_t ml_rs, ml_e, ml_linie;
static uint8_t ml_4bity, ml_mam_polowe, ml_polowa;
static uint8_t ml_dwa_wiersze, ml_wlaczony;
static uint8_t ml_adres, ml_w_cgram;
static uint8_t ml_ddram[104];       /* adresy 0x00...0x67 */
static uint8_t ml_cgram[64];
static uint16_t ml_za_wczesnie, ml_rozkazow;

static void ml_zasilanie(uint8_t stan)
{
    uint8_t i;

    ml_czas = 0;
    ml_wolny_od = (stan == ML_START_8BITOW) ? 40000UL : 0;
    ml_rs = 0; ml_e = 0; ml_linie = 0;
    ml_4bity = (uint8_t)(stan != ML_START_8BITOW);
    ml_mam_polowe = (uint8_t)(stan == ML_START_W_POLOWIE);
    ml_polowa = 0;
    ml_dwa_wiersze = 0; ml_wlaczony = 0;
    ml_adres = 0; ml_w_cgram = 0;
    ml_za_wczesnie = 0; ml_rozkazow = 0;
    for (i = 0; i < 104U; i++) {
        ml_ddram[i] = (uint8_t)' ';
    }
    for (i = 0; i < 64U; i++) {
        ml_cgram[i] = 0;
    }
}

static void ml_nastepny_adres(void)
{
    ml_adres++;
    if (ml_w_cgram) {
        ml_adres &= 0x3FU;
    } else if (ml_dwa_wiersze) {
        if (ml_adres == 0x28U) {
            ml_adres = 0x40U;       /* koniec pierwszego wiersza: dalej jest drugi */
        } else if (ml_adres == 0x68U) {
            ml_adres = 0x00U;
        }
    } else if (ml_adres == 0x50U) {
        ml_adres = 0x00U;
    }
}

static void ml_wykonaj(uint8_t rs, uint8_t b)
{
    uint32_t trwa = 37UL;
    uint8_t i;

    if (ml_czas < ml_wolny_od) {
        ml_za_wczesnie++;
        return;
    }
    ml_rozkazow++;
    if (rs) {
        if (ml_w_cgram) {
            ml_cgram[ml_adres & 0x3FU] = (uint8_t)(b & 0x1FU);
        } else if (ml_adres < 104U) {
            ml_ddram[ml_adres] = b;
        }
        ml_nastepny_adres();
        trwa = 41UL;                                /* 37 us i 4 us na licznik adresu */
    } else if (b & 0x80U) {
        ml_adres = (uint8_t)(b & 0x7FU);
        ml_w_cgram = 0;
    } else if (b & 0x40U) {
        ml_adres = (uint8_t)(b & 0x3FU);
        ml_w_cgram = 1;
    } else if (b & 0x20U) {
        ml_4bity = (uint8_t)((b & 0x10U) == 0);
        ml_dwa_wiersze = (uint8_t)((b & 0x08U) != 0);
    } else if (b & 0x10U) {
        /* przesuwanie kursora i ekranu: model pomija */
    } else if (b & 0x08U) {
        ml_wlaczony = (uint8_t)((b & 0x04U) != 0);
    } else if (b & 0x04U) {
        /* tryb wprowadzania: model zakłada przesuwanie kursora w prawo */
    } else if (b & 0x02U) {
        ml_adres = 0; ml_w_cgram = 0;
        trwa = 1520UL;
    } else if (b & 0x01U) {
        for (i = 0; i < 104U; i++) {
            ml_ddram[i] = (uint8_t)' ';
        }
        ml_adres = 0; ml_w_cgram = 0;
        trwa = 1520UL;
    }
    ml_wolny_od = ml_czas + trwa;
}

/* Zbocze opadające E: sterownik zatrzaskuje stan linii. */
static void ml_ustaw_e(uint8_t x)
{
    if (ml_e && !x) {
        if (!ml_4bity) {
            ml_wykonaj(ml_rs, (uint8_t)(ml_linie << 4));    /* D0...D3 niepodłączone: zera */
        } else if (!ml_mam_polowe) {
            ml_polowa = ml_linie;
            ml_mam_polowe = 1;
        } else {
            ml_mam_polowe = 0;
            ml_wykonaj(ml_rs, (uint8_t)((ml_polowa << 4) | ml_linie));
        }
    }
    ml_e = x;
}

#define LCD_RS(x)           (ml_rs = (uint8_t)(x))
#define LCD_E(x)            ml_ustaw_e((uint8_t)(x))
#define LCD_DANE(p)         (ml_linie = (uint8_t)((p) & 0x0FU))
#define LCD_CZEKAJ_US(us)   (ml_czas += (uint32_t)(us))

#endif
