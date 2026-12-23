/* Rozdział 36: rachunki ADC bez sprzętu – kwantyzacja, LSB, SNR, aliasing, nadpróbkowanie, nastawy.
   Wydruk jest taki sam na czterech rodzinach. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "adc_rachunki.h"
#include "nadprobkowanie.h"

/* x / dzielnik z częścią ułamkową; dzielnik to 10, 100 albo 1000 */
static void wyslij_ulamek(uint32_t x, uint16_t dzielnik, uint8_t cyfry)
{
    uint32_t ulamek = x % dzielnik;
    uint16_t waga = (uint16_t)(dzielnik / 10U);

    wyslij_liczbe(x / dzielnik);
    wyslij_znak(',');
    while (cyfry-- > 0) {
        wyslij_znak((char)('0' + (uint8_t)(ulamek / waga)));
        ulamek %= waga;
        waga = (uint16_t)(waga / 10U);
    }
}

static void pokaz(const char *opis, uint32_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

static void kwantyzacja(void)
{
    static const uint16_t napiecia[] = { 0, 4, 5, 2500, 3299, 3300, 4995, 5000 };
    uint8_t i;

    wyslij_tekst("U_ref = 5000 mV, n = 10\r\n");
    for (i = 0; i < 8; i++) {
        uint16_t kod = adc_kod(napiecia[i], 5000, 10);

        pokaz("  U = ", napiecia[i]);
        pokaz(" mV -> kod ", kod);
        pokaz(" -> ", adc_na_mv(kod, 5000, 10));
        wyslij_tekst(" mV\r\n");
    }
}

static void rozdzielczosc(void)
{
    static const uint8_t bity[] = { 8, 10, 12, 16 };
    uint8_t i;

    for (i = 0; i < 4; i++) {
        pokaz("n = ", bity[i]);
        pokaz(": LSB przy 5 V = ", adc_lsb_uv(5000, bity[i]));
        pokaz(" uV, przy 3,3 V = ", adc_lsb_uv(3300, bity[i]));
        wyslij_tekst(" uV, SNR = ");
        wyslij_ulamek(snr_setne_db(bity[i]), 100, 2);
        wyslij_tekst(" dB\r\n");
    }
}

static void aliasing(void)
{
    static const uint16_t f[] = { 100, 400, 500, 600, 900, 1000, 1100, 2300 };
    static const uint16_t siec[] = { 50, 60 };          /* sygnał i częstotliwość próbkowania */
    uint8_t i;

    wyslij_tekst("f_s = 1000 Hz:");
    for (i = 0; i < 8; i++) {
        pokaz("  ", f[i]);
        pokaz("->", alias_hz(f[i], 1000));
    }
    wyslij_tekst("\r\n");
    pokaz("siec 50 Hz probkowana 60 razy na sekunde: ", alias_hz(siec[0], siec[1]));
    wyslij_tekst(" Hz\r\n");
}

static void nadprobkowanie(void)
{
    uint16_t x, z;

    wyslij_tekst("k = 4, 256 probek; wszystko w szesnastych czesciach LSB\r\n");
    wyslij_tekst("wejscie   bez szumu   z szumem   z szumem + 8\r\n");
    for (x = 40; x <= 48; x += 2) {     /* od 2,5 do 3,0 LSB co 1/8 LSB */
        z = nadprobkuj(x, 4, 1);
        pokaz("  ", x);
        pokaz("         ", nadprobkuj(x, 4, 0));
        pokaz("          ", z);
        pokaz("          ", z + 8UL);   /* poprawka o pół LSB: średni błąd kwantyzacji */
        wyslij_tekst("\r\n");
    }
}

static void nastawy(void)
{
    static const uint32_t zegary[] = { 1000000UL, 8000000UL, 16000000UL, 20000000UL };
    static const uint16_t polowki[] = STM32_SMP_POLOWKI;
    uint8_t i;

    for (i = 0; i < 4; i++) {
        uint8_t p = avr_adps(zegary[i], 200000UL);
        uint8_t d = pic_dzielnik_tad(zegary[i], 1000);

        pokaz("f = ", zegary[i]);
        pokaz(" Hz: ATmega ADPS = ", p);
        pokaz(", zegar ADC ", zegary[i] >> p);
        pokaz(" Hz, pomiar ", 13UL * 1000000UL / (zegary[i] >> p));
        pokaz(" us; PIC18 F_osc/", d);
        pokaz(", T_AD = ", (uint32_t)d * 1000000UL / (zegary[i] / 1000UL));
        wyslij_tekst(" ns\r\n");
    }
    wyslij_tekst("STM32F103, zegar ADC 14 MHz:\r\n");
    for (i = 0; i < 8; i++) {
        uint32_t t = stm32_t_probk_ns(polowki[i], 14000000UL);

        pokaz("  SMP = ", i);
        wyslij_tekst(": ");
        wyslij_ulamek(polowki[i] * 5UL, 10, 1);
        pokaz(" okresu, t_s = ", t);
        pokaz(" ns, pomiar ", stm32_t_probk_ns((uint16_t)(polowki[i] + 25U), 14000000UL));
        wyslij_tekst(" ns, R_maks = ");
        if (stm32_r_maks_om(t) > 50000L) {
            wyslij_tekst("ponad 50000");
        } else {
            wyslij_liczbe((uint32_t)stm32_r_maks_om(t));
        }
        wyslij_tekst(" om\r\n");
    }
    pokaz("ladowanie, 10 bitow, 13,5 pF: 1,7 kom -> ", t_ladowania_ns(1700, 135, 10));
    pokaz(" ns, 11,7 kom -> ", t_ladowania_ns(11700, 135, 10));
    pokaz(" ns, 101,7 kom -> ", t_ladowania_ns(101700UL, 135, 10));
    wyslij_tekst(" ns\r\n");
}

static void wzorzec_i_temperatura(void)
{
    static const uint16_t kody[] = { 1638, 1489, 1365 };
    static const uint16_t u[] = { 1430, 1387, 1300, 1559 };
    uint8_t i;

    wyslij_tekst("wzorzec 1200 mV, n = 12:");
    for (i = 0; i < 3; i++) {
        pokaz("  kod ", kody[i]);
        pokaz(" -> ", adc_odniesienie_mv(kody[i], 1200, 12));
        wyslij_tekst(" mV");
    }
    wyslij_tekst("\r\nczujnik STM32:");
    for (i = 0; i < 4; i++) {
        int16_t t = stm32_temp_dziesiate(u[i]);

        pokaz("  ", u[i]);
        wyslij_tekst(" mV -> ");
        if (t < 0) {
            wyslij_znak('-');
            t = (int16_t)-t;
        }
        wyslij_ulamek((uint32_t)t, 10, 1);
        wyslij_tekst(" C");
    }
    wyslij_tekst("\r\n");
}

int main(void)
{
    start_init();
    kwantyzacja();
    rozdzielczosc();
    aliasing();
    nadprobkowanie();
    nastawy();
    wzorzec_i_temperatura();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
