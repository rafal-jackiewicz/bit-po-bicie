/* Rozdział 43: rachunki bez sprzętu – kolejność działań, skalowanie liniowe, kalibracja,
   tablice z interpolacją, termistor NTC, wykrywanie uszkodzeń, budżet błędu.
   Wydruk przez UART zestawu. */
#include <stdint.h>
#include "start.h"
#include "liczby.h"
#include "skala.h"
#include "tablica.h"
#include "czujnik.h"
#include "budzet.h"

static void ze_znakiem(int32_t x)
{
    if (x < 0) {
        wyslij_znak('-');
        x = -x;
    }
    wyslij_liczbe((uint32_t)x);
}

/* Liczba ze stałym przecinkiem dziesiętnym: 253 z jedną cyfrą po przecinku to "25,3". */
static void dziesietnie(int32_t x, uint8_t cyfr)
{
    uint32_t dzielnik = 1, calosc, ulamek;
    uint8_t i;

    for (i = 0; i < cyfr; i++) {
        dzielnik *= 10UL;
    }
    if (x < 0) {
        wyslij_znak('-');
        x = -x;
    }
    calosc = (uint32_t)x / dzielnik;
    ulamek = (uint32_t)x % dzielnik;
    wyslij_liczbe(calosc);
    wyslij_znak(',');
    while (cyfr-- > 1U) {
        dzielnik /= 10UL;
        wyslij_znak((char)('0' + (uint8_t)(ulamek / dzielnik)));
        ulamek %= dzielnik;
    }
    wyslij_znak((char)('0' + (uint8_t)ulamek));
}

/* --- 43.2: kolejność działań -------------------- */

static void kolejnosc(void)
{
    static const uint16_t kody[] = { 3000 };
    static const int16_t ujemne[] = { -26, 26 };
    uint16_t kod = kody[0], u_ref = 3300, w16;
    uint8_t i;

    wyslij_tekst("kod 3000, 12 bitow, 3300 mV: dokladnie 2416,99 mV\r\n  (kod * 3300) / 4096 = ");
    wyslij_liczbe(((uint32_t)kod * u_ref) / 4096UL);
    wyslij_tekst("\r\n  kod * (3300 / 4096) = ");
    wyslij_liczbe((uint32_t)kod * (u_ref / 4096U));
    wyslij_tekst("\r\n  (kod / 4096) * 3300 = ");
    wyslij_liczbe((uint32_t)(kod / 4096U) * u_ref);
    w16 = (uint16_t)(kod * u_ref);                      /* iloczyn obcięty do 16 bitów */
    wyslij_tekst("\r\n  iloczyn w 16 bitach = ");
    wyslij_liczbe(w16);
    wyslij_tekst(", po dzieleniu ");
    wyslij_liczbe(w16 / 4096U);
    wyslij_tekst("\r\n  z zaokragleniem     = ");
    wyslij_liczbe(((uint32_t)kod * u_ref + 2048UL) / 4096UL);
    wyslij_tekst("\r\nzaokraglanie liczb ujemnych, dzielenie przez 10\r\n");
    for (i = 0; i < 2; i++) {
        wyslij_tekst("  ");
        ze_znakiem(ujemne[i]);
        wyslij_tekst(": samo / daje ");
        ze_znakiem(ujemne[i] / 10);
        wyslij_tekst(", (x + 5) / 10 daje ");
        ze_znakiem((ujemne[i] + 5) / 10);
        wyslij_tekst(", dziel_zaokr daje ");
        ze_znakiem(dziel_zaokr(ujemne[i], 10));
        wyslij_tekst("\r\n");
    }
}

/* --- 43.1: czujnik liniowy z przesunięciem -------------------- */

/* MCP9700: 500 mV przy 0 st. C, 10 mV na stopień. ADC 12-bitowy, odniesienie 3300 mV.
   Wynik w dziesiątych częściach stopnia: 1 mV to 0,1 st. C. */
static int16_t mcp_dwa_kroki(uint16_t kod)
{
    int16_t mv = (int16_t)dziel_zaokr((int32_t)kod * 3300L, 4096L);

    return (int16_t)(mv - 500);
}

static int16_t mcp_jeden_krok(uint16_t kod)
{
    return (int16_t)dziel_zaokr((int32_t)kod * 3300L - 500L * 4096L, 4096L);
}

static void liniowe(void)
{
    static const uint16_t kody[] = { 372, 621, 931, 1241, 2172 };
    uint8_t i;

    wyslij_tekst("MCP9700, kod -> temperatura: dwa kroki, jeden krok\r\n");
    for (i = 0; i < 5; i++) {
        wyslij_tekst("  ");
        wyslij_liczbe(kody[i]);
        wyslij_tekst(": ");
        dziesietnie(mcp_dwa_kroki(kody[i]), 1);
        wyslij_tekst("  ");
        dziesietnie(mcp_jeden_krok(kody[i]), 1);
        wyslij_tekst("\r\n");
    }
}

/* --- 43.3: kalibracja -------------------- */

static void kalibracja(void)
{
    static const int16_t punkty[] = { 640, 0, 1255, 500 };      /* (kod, 0,1 st. C) razy dwa */
    static const uint16_t kody[] = { 640, 931, 1255, 2172 };
    static const uint16_t v25[] = { 1340, 1430, 1520 };         /* mV: min, typ, max z noty */
    static const int16_t f4[] = { 1000, 943, 1208 };            /* kod, TS_CAL1, TS_CAL2 */
    skala_t s;
    uint8_t i;
    int16_t t;

    /* jeden punkt: w 25,0 st. C układ pokazał 26,8 */
    t = (int16_t)(250 - 268);
    wyslij_tekst("kalibracja jednopunktowa: poprawka ");
    dziesietnie(t, 1);
    wyslij_tekst(", odczyt 31,5 -> ");
    dziesietnie(315 + t, 1);

    /* dwa punkty */
    skala_z_punktow(&s, punkty[0], punkty[1], punkty[2], punkty[3], 4095);
    wyslij_tekst("\r\nkalibracja dwupunktowa: kod 640 w 0,0 i kod 1255 w 50,0\r\n  a = ");
    ze_znakiem(s.a);
    wyslij_tekst(", b = ");
    ze_znakiem(s.b);
    wyslij_tekst(", q = ");
    wyslij_liczbe(s.q);
    wyslij_tekst("\r\n");
    for (i = 0; i < 4; i++) {
        wyslij_tekst("  kod ");
        wyslij_liczbe(kody[i]);
        wyslij_tekst(": ze wspolczynnikow ");
        dziesietnie(skala_licz(&s, kody[i]), 1);
        wyslij_tekst(", wprost ze wzoru ");
        dziesietnie(skaluj(kody[i], punkty[0], punkty[2], punkty[1], punkty[3]), 1);
        wyslij_tekst(", bez kalibracji ");
        dziesietnie(mcp_jeden_krok(kody[i]), 1);
        wyslij_tekst("\r\n");
    }

    /* czujnik wewnętrzny STM32F103: T = (V25 - U) / 4,3 mV + 25; napięcie 1400 mV */
    wyslij_tekst("czujnik w STM32F103, 1400 mV, V25 = min, typ, max:");
    for (i = 0; i < 3; i++) {
        wyslij_tekst("  ");
        dziesietnie(250 + dziel_zaokr(((int32_t)v25[i] - 1400L) * 100L, 43L), 1);
    }
    /* czujnik wewnętrzny STM32F411: dwa punkty zapisane fabrycznie, 30 i 110 st. C */
    wyslij_tekst("\r\nczujnik w STM32F411, TS_CAL1 = 943, TS_CAL2 = 1208, kod 1000: ");
    dziesietnie(skaluj(f4[0], f4[1], f4[2], 300, 1100), 1);
    wyslij_tekst("\r\n");
}

/* --- 43.4-43.6: tablice i termistor -------------------- */

static void tablice(void)
{
    static const uint16_t kody[] = { 928, 783, 600, 512, 300, 271, 100, 65, 45 };
    static const uint8_t odcinki[] = { 0, 2, 15, 26, 29 };
    uint8_t i, k;
    int16_t t;

    wyslij_tekst("termistor: kod -> tablica rownomierna, tablica wedlug temperatury\r\n");
    for (i = 0; i < 9; i++) {
        wyslij_tekst("  ");
        wyslij_liczbe(kody[i]);
        wyslij_tekst(": ");
        dziesietnie(interp_rowno(ntc_temp, NTC_PUNKTOW, NTC_KOD0, NTC_PRZES, (int16_t)kody[i]), 1);
        wyslij_tekst("  ");
        dziesietnie(interp_punkty(ntc_wezel_kod, ntc_wezel_temp, NTC_WEZLOW, (int16_t)kody[i]), 1);
        wyslij_tekst("\r\n");
    }
    wyslij_tekst("rozdzielczosc: setne czesci stopnia na jeden kod ADC\r\n");
    for (i = 0; i < 5; i++) {
        k = odcinki[i];
        t = (int16_t)(ntc_temp[k] - ntc_temp[k + 1U]);          /* 0,1 st. C na 32 kody */
        wyslij_tekst("  kody ");
        wyslij_liczbe((uint32_t)NTC_KOD0 + 32UL * k);
        wyslij_tekst("-");
        wyslij_liczbe((uint32_t)NTC_KOD0 + 32UL * (k + 1UL));
        wyslij_tekst(" (okolo ");
        dziesietnie(ntc_temp[k], 1);
        wyslij_tekst("): ");
        wyslij_liczbe((uint32_t)dziel_zaokr((int32_t)t * 10L, 32L));
        wyslij_tekst("\r\n");
    }
}

/* --- 43.7: uszkodzenia -------------------- */

static void uszkodzenia(void)
{
    static const uint16_t kody[] = { 0, 5, 20, 38, 512, 994, 1005, 1020, 1023 };
    static const char *const nazwy[] = { "dobry", "ZWARCIE", "PRZERWA", "poza zakresem" };
    ntc_stan_t stan;
    int16_t t;
    uint8_t i;

    wyslij_tekst("wykrywanie uszkodzen\r\n");
    for (i = 0; i < 9; i++) {
        t = 0;
        stan = ntc_temperatura(kody[i], &t);
        wyslij_tekst("  kod ");
        wyslij_liczbe(kody[i]);
        wyslij_tekst(": ");
        wyslij_tekst(nazwy[stan]);
        if (stan == NTC_DOBRY || stan == NTC_POZA_ZAKRESEM) {
            wyslij_tekst(", ");
            dziesietnie(t, 1);
        }
        wyslij_tekst("\r\n");
    }
}

/* --- 43.8: budżet błędu -------------------- */

/* Błąd temperatury [0,01 K] od względnego błędu rezystancji [0,01 %] przy czułości TCR [0,01 %/K]. */
static uint16_t blad_z_rezystancji(uint16_t blad, uint16_t tcr)
{
    return (uint16_t)dziel_zaokr((int32_t)blad * 100L, tcr);
}

static void budzet(void)
{
    /* trzy punkty pracy: temperatura, TCR z noty [0,01 %/K], błąd od tolerancji B [0,01 %],
       numer odcinka tablicy */
    static const int16_t temp[] = { -400, 250, 1200 };
    static const uint16_t tcr[] = { 662, 438, 267 };
    static const uint16_t od_b[] = { 279, 0, 242 };
    static const uint8_t odcinek[] = { 29, 14, 0 };
    uint16_t s[5];
    uint8_t i, j;
    int16_t nachylenie;

    wyslij_tekst("budzet bledu [0,01 st. C]: termistor, B, rezystor, ADC 2 LSB, kwantyzacja\r\n");
    for (i = 0; i < 3; i++) {
        nachylenie = (int16_t)(ntc_temp[odcinek[i]] - ntc_temp[odcinek[i] + 1U]);
        s[0] = blad_z_rezystancji(200, tcr[i]);         /* tolerancja R25: 2% */
        s[1] = blad_z_rezystancji(od_b[i], tcr[i]);     /* tolerancja stałej B */
        s[2] = blad_z_rezystancji(100, tcr[i]);         /* rezystor dzielnika: 1% */
        s[3] = (uint16_t)dziel_zaokr((int32_t)nachylenie * 20L, 32L);   /* 2 LSB */
        s[4] = (uint16_t)dziel_zaokr((int32_t)nachylenie * 5L, 32L);    /* pół LSB */
        wyslij_tekst("  ");
        dziesietnie(temp[i], 1);
        wyslij_tekst(":");
        for (j = 0; j < 5; j++) {
            wyslij_tekst(" ");
            wyslij_liczbe(s[j]);
        }
        wyslij_tekst("  suma ");
        wyslij_liczbe(budzet_suma(s, 5));
        wyslij_tekst("  pierwiastek z sumy kwadratow ");
        wyslij_liczbe(budzet_rss(s, 5));
        wyslij_tekst("\r\n");
    }
}

int main(void)
{
    start_init();
    kolejnosc();
    liniowe();
    kalibracja();
    tablice();
    uszkodzenia();
    budzet();
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
