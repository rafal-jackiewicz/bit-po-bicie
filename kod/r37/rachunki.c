/* Rozdział 37: rachunki DAC bez sprzętu – model, PWM z filtrem RC, drabinka R-2R,
   akumulator fazy, komparator z histerezą. Wydruk jest taki sam na czterech rodzinach. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "dac_rachunki.h"
#include "r2r.h"
#include "sinus_tab.h"

static void pokaz(const char *opis, uint32_t x)
{
    wyslij_tekst(opis);
    wyslij_liczbe(x);
}

static void pokaz_setne(const char *opis, uint32_t x)      /* x / 100 z dwiema cyframi ułamka */
{
    pokaz(opis, x / 100UL);
    wyslij_znak(',');
    wyslij_znak((char)('0' + (uint8_t)(x / 10UL % 10UL)));
    wyslij_znak((char)('0' + (uint8_t)(x % 10UL)));
}

static void model(void)
{
    static const uint8_t bity[] = { 5, 8, 10, 12 };
    static const uint16_t zadane[] = { 1000, 2500, 3300, 5000 };
    uint8_t i, j;

    wyslij_tekst("U_ref = 5000 mV; zadane napiecie -> kod -> napiecie\r\n");
    for (i = 0; i < 4; i++) {
        pokaz("  n = ", bity[i]);
        wyslij_znak(':');
        for (j = 0; j < 4; j++) {
            uint16_t kod = dac_kod(zadane[j], 5000, bity[i]);

            pokaz("  ", zadane[j]);
            pokaz(" -> ", kod);
            pokaz(" -> ", dac_mv(kod, 5000, bity[i]));
        }
        wyslij_tekst("\r\n");
    }
}

/* Symulacja filtru RC za wyjściem PWM: okres to 256 kroków, RC = 2^k kroków.
   Napięcie w ułamku U_ref ze skalą 2^24. W każdym kroku y += (x - y) / 2^k (-> 44.4). */
static void filtr(uint8_t wypelnienie, uint8_t k)
{
    uint32_t y = (uint32_t)wypelnienie << 16;       /* start od wartości średniej */
    uint32_t min = 0xFFFFFFFFUL, maks = 0;
    uint16_t okres, i;

    for (okres = 0; okres < 6; okres++) {
        for (i = 0; i < 256; i++) {
            uint32_t x = (i < wypelnienie) ? (1UL << 24) : 0;

            if (x >= y) {
                y += (x - y) >> k;
            } else {
                y -= (y - x) >> k;
            }
            if (okres >= 4) {                       /* stan ustalony: dwa ostatnie okresy */
                if (y < min) { min = y; }
                if (y > maks) { maks = y; }
            }
        }
    }
    pokaz("  wypelnienie ", wypelnienie);
    pokaz("/256, RC = ", (1UL << k) / 256UL);
    pokaz(" T: srodek ", (((min >> 1) + (maks >> 1)) >> 8) * 625UL >> 13);     /* * 5000 / 2^24 */
    pokaz(" mV, tetnienia ", ((maks - min) >> 8) * 625UL >> 13);
    pokaz(" mV, ze wzoru ", (uint32_t)5000UL * wypelnienie / 256UL * (256UL - wypelnienie) / (1UL << k));
    wyslij_tekst(" mV\r\n");
}

static void pwm_rc(void)
{
    static const uint16_t rc_us[] = { 128, 512, 2048, 8192 };
    uint8_t i;

    wyslij_tekst("filtr RC za PWM, U_ref = 5000 mV:\r\n");
    filtr(128, 10);
    filtr(128, 12);
    filtr(128, 14);
    filtr(64, 14);
    filtr(13, 14);
    wyslij_tekst("PWM 8 bitow, 62,5 kHz (T = 16 us):\r\n");
    for (i = 0; i < 4; i++) {
        pokaz("  RC = ", rc_us[i]);
        pokaz(" us: tetnienia ", pwm_tetnienia_mv(5000, 16, rc_us[i]));
        pokaz(" mV, ustalanie ", rc_ustalanie_us(rc_us[i], 8));
        wyslij_tekst(" us\r\n");
    }
}

static void drabinka(void)
{
    static const uint8_t kody[] = { 0, 1, 2, 64, 127, 128, 129, 255 };
    uint8_t i;

    wyslij_tekst("drabinka R-2R, 8 bitow, 5 V (napiecia w 0,1 mV):\r\n  kod      ");
    for (i = 0; i < 8; i++) {
        pokaz("  ", kody[i]);
    }
    wyslij_tekst("\r\n  idealna  ");
    for (i = 0; i < 8; i++) {
        pokaz("  ", r2r_wyjscie(kody[i], 8, 50000UL, 0));
    }
    wyslij_tekst("\r\n  MSB +1%  ");
    for (i = 0; i < 8; i++) {
        pokaz("  ", r2r_wyjscie(kody[i], 8, 50000UL, 10));
    }
    wyslij_tekst("\r\n  MSB -1%  ");
    for (i = 0; i < 8; i++) {
        pokaz("  ", r2r_wyjscie(kody[i], 8, 50000UL, -10));
    }
    wyslij_tekst("\r\n");
}

static void dds(void)
{
    static const uint16_t f[] = { 1, 50, 440, 1000, 5000 };
    static const uint16_t f_s[] = { 23437, 62500, 15625, 31250 };
    static const uint16_t kroki[] = { 4096, 8192, 10000 };
    uint16_t faza, krok;
    uint8_t i, j;

    wyslij_tekst("f_s = 10000 Hz, akumulator 16 bitow:\r\n");
    for (i = 0; i < 5; i++) {
        krok = DDS_KROK(f[i], 10000UL);
        pokaz("  f = ", f[i]);
        pokaz(" Hz: krok ", krok);
        pokaz_setne(", naprawde ", dds_f_setne(krok, 10000UL));
        wyslij_tekst(" Hz\r\n");
    }
    for (i = 0; i < 3; i++) {
        pokaz("krok ", kroki[i]);
        wyslij_znak(':');
        faza = 0;
        for (j = 0; j < 12; j++) {
            faza = (uint16_t)(faza + kroki[i]);
            pokaz(" ", SINUS[faza >> 8]);
        }
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("440 Hz w czterech rodzinach:\r\n");
    for (i = 0; i < 4; i++) {
        krok = DDS_KROK(440UL, (uint32_t)f_s[i]);
        pokaz("  f_s = ", f_s[i]);
        pokaz(": krok ", krok);
        pokaz_setne(", f = ", dds_f_setne(krok, f_s[i]));
        wyslij_tekst(" Hz, probki");
        faza = 0;
        for (j = 0; j < 8; j++) {
            faza = (uint16_t)(faza + krok);
            pokaz(" ", SINUS[faza >> 8]);
        }
        wyslij_tekst("\r\n");
    }
}

/* Sygnał rosnący od 1000 do 2000 mV z nałożonym zakłóceniem +-40 mV; liczymy zmiany wyjścia */
static void histereza(void)
{
    static const int8_t zaklocenie[] = { 0, 40, -30, 20, -40, 35, -10, 25, -35, 10 };
    static const uint16_t polowa[] = { 0, 20, 50 };
    uint8_t h;

    wyslij_tekst("prog 1500 mV, zaklocenie +-40 mV:\r\n");
    for (h = 0; h < 3; h++) {
        uint16_t u, zmiany = 0;
        uint8_t stan = 0, nowy, i = 0;

        for (u = 1000; u <= 2000; u += 2) {
            uint16_t x = (uint16_t)((int16_t)u + zaklocenie[i]);

            i = (uint8_t)((i + 1U) % 10U);
            nowy = komparator(stan, x, (uint16_t)(1500U - polowa[h]), (uint16_t)(1500U + polowa[h]));
            if (nowy != stan) {
                zmiany++;
                stan = nowy;
            }
        }
        pokaz("  histereza ", 2UL * polowa[h]);
        pokaz(" mV: zmian ", zmiany);
        wyslij_tekst("\r\n");
    }
}

int main(void)
{
    start_init();
    model();
    pwm_rc();
    drabinka();
    dds();
    histereza();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
