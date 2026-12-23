/* Rozdział 38: rachunki bez sprzętu – okresy watchdogów, dobór nastaw IWDG, okno WWDG,
   średni pobór prądu, czas pracy na baterii, ładunek na zadanie. Wydruk przez UART zestawu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "energia.h"

static void pokaz(const char *opis, uint32_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

static void pokaz_dzies(const char *opis, uint32_t x)       /* x / 10 z jedną cyfrą ułamka */
{
    pokaz(opis, x / 10UL);
    wyslij_znak(',');
    wyslij_znak((char)('0' + (uint8_t)(x % 10UL)));
}

static void okresy(void)
{
    uint8_t i;

    wyslij_tekst("okres watchdoga w ms\r\n  STC8H 24 MHz, WDT_PS 0..7:");
    for (i = 0; i < 8; i++) {
        pokaz(" ", stc8h_wdt_ms(24000, i));
    }
    wyslij_tekst("\r\n  CH552, licznik od zera:");
    pokaz(" 24 MHz ", ch552_wdt_ms(24000, 0));
    pokaz(", 6 MHz ", ch552_wdt_ms(6000, 0));
    wyslij_tekst("\r\n  ATmega, WDP 0..9:");
    for (i = 0; i < 10; i++) {
        pokaz(" ", avr_wdt_ms(i));
    }
    wyslij_tekst("\r\n  PIC18, WDTPS 0, 4, 8, 12, 15:");
    for (i = 0; i < 16; i += 4) {
        pokaz(" ", pic_wdt_ms(i));
    }
    pokaz(" ", pic_wdt_ms(15));
    wyslij_tekst("\r\n");
}

static void iwdg(void)
{
    static const uint16_t zadane[] = { 10, 100, 1000, 10000, 26000, 30000 };
    uint8_t i, pr;

    wyslij_tekst("IWDG, f_LSI = 40 kHz (od 30 do 60 kHz)\r\n");
    for (i = 0; i < 6; i++) {
        uint16_t rlr = iwdg_dobierz(zadane[i], 40000, &pr);

        pokaz("  t >= ", zadane[i]);
        if (rlr == IWDG_BRAK) {
            wyslij_tekst(" ms: poza zakresem\r\n");
        } else {
            uint32_t t = iwdg_ms(pr, rlr, 40000);

            pokaz(" ms: PR = ", pr);
            pokaz(", RLR = ", rlr);
            pokaz(", okres ", t);
            pokaz(" ms, naprawde od ", okres_przy_f(t, 40000, 60000));
            pokaz(" do ", okres_przy_f(t, 40000, 30000));
            wyslij_tekst(" ms\r\n");
        }
    }
}

static void wwdg(void)
{
    static const uint16_t f_khz[] = { 8000, 36000 };
    uint8_t i, tb;

    wyslij_tekst("WWDG: takt i najdluzszy okres (T = 0x7F)\r\n");
    for (i = 0; i < 2; i++) {
        pokaz("  PCLK1 = ", f_khz[i]);
        wyslij_tekst(" kHz:");
        for (tb = 0; tb < 4; tb++) {
            uint32_t takt = wwdg_takt_us(f_khz[i], tb);

            pokaz("  ", takt);
            pokaz(" us / ", wwdg_najpozniej_us(takt, 0x7F) / 1000UL);
            wyslij_tekst(" ms");
        }
        wyslij_tekst("\r\n");
    }
    pokaz("  okno przy 8 MHz, WDGTB = 3, T = 0x7F, W = 0x5F: od ",
          wwdg_najwczesniej_us(wwdg_takt_us(8000, 3), 0x7F, 0x5F) / 1000UL);
    pokaz(" do ", wwdg_najpozniej_us(wwdg_takt_us(8000, 3), 0x7F) / 1000UL);
    wyslij_tekst(" ms\r\n");
}

/* Prądy typowe z not katalogowych, w dziesiątych częściach mikroampera */
#define N_UKLADOW   4
static const char *const nazwa[N_UKLADOW] = {
    "ATmega328P, 3 V, 4 MHz, Power-down + WDT",
    "PIC18F45K22, 3 V, 16 MHz, Sleep + WDT   ",
    "STM32F103, 3,3 V, 8 MHz, Stop           ",
    "STM32F103, 3,3 V, 8 MHz, Standby + IWDG ",
};
static const uint32_t i_akt[N_UKLADOW] = { 17000, 22000, 40000, 40000 };
static const uint32_t i_sen[N_UKLADOW] = { 42, 135, 140, 34 };

static void bilans(void)
{
    static const uint32_t okres_ms[] = { 1000, 10000, 60000, 600000 };
    uint8_t i, j;

    wyslij_tekst("sredni prad [uA]: 50 ms pracy co 1 s, 10 s, 60 s, 600 s\r\n");
    for (i = 0; i < N_UKLADOW; i++) {
        wyslij_tekst("  ");
        wyslij_tekst(nazwa[i]);
        for (j = 0; j < 4; j++) {
            pokaz_dzies("  ", prad_sredni(i_akt[i], 50, i_sen[i], okres_ms[j]));
        }
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("czas pracy [dni], 50 ms co 60 s: CR2032 (220 mAh) i 2 x AA (2500 mAh), 80%\r\n");
    for (i = 0; i < N_UKLADOW; i++) {
        uint32_t i_sr = prad_sredni(i_akt[i], 50, i_sen[i], 60000);

        wyslij_tekst("  ");
        wyslij_tekst(nazwa[i]);
        pokaz("  ", czas_pracy_h(220, 80, i_sr) / 24UL);
        pokaz("  ", czas_pracy_h(2500, 80, i_sr) / 24UL);
        wyslij_tekst("\r\n");
    }
    pokaz("  bez usypiania (ATmega, 1,7 mA): CR2032 ", czas_pracy_h(220, 80, 17000) / 24UL);
    pokaz(" dni, 2 x AA ", czas_pracy_h(2500, 80, 17000) / 24UL);
    wyslij_tekst(" dni\r\n");
}

static void zadanie(void)
{
    static const uint32_t f_khz[] = { 125, 1000, 8000, 64000 };
    static const uint32_t i_ua[] = { 480, 900, 4000, 23900 };
    uint8_t i;

    wyslij_tekst("STM32F103: milion taktow zegara przy roznych czestotliwosciach\r\n");
    for (i = 0; i < 4; i++) {
        pokaz("  f = ", f_khz[i]);
        pokaz(" kHz: I = ", i_ua[i]);
        pokaz(" uA, t = ", 1000000UL / f_khz[i]);
        pokaz(" ms, Q = ", ladunek_uc(i_ua[i], 1000, f_khz[i]));
        wyslij_tekst(" uC\r\n");
    }
}

int main(void)
{
    start_init();
    okresy();
    iwdg();
    wwdg();
    bilans();
    zadanie();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
