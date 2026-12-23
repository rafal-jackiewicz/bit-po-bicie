/* Rozdział 53.3: błąd zegara rozpoznany po objawach. Dwa rachunki:
   1. iloraz częstotliwości zmierzonej i oczekiwanej wskazuje dzielnik albo mnożnik, o którym
      program nie wie;
   2. co odbierze komputer, gdy układ nadaje tekst z inną prędkością, niż ustawiono w terminalu. */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---------- 1. iloraz -> podejrzany ------------------------------------------------------- */
typedef struct {
    double iloraz;                      /* zmierzona / oczekiwana */
    const char *przyczyna;
} podejrzany_t;

static const podejrzany_t podejrzani[] = {
    { 1.0 / 12.0, "8051: timer liczy zegar/12, a nastawy policzono dla trybu 1T (-> 30.7)" },
    { 1.0 / 9.0,  "STM32F103: PLL x9 nie wlaczona, rdzen pracuje na 8 MHz (-> 26.8)" },
    { 1.0 / 8.0,  "ATmega: zaprogramowany fuse CKDIV8 dzieli zegar przez 8 (-> 26.6)" },
    { 2000.0 / 8192.0,
      "8051 klasyczny: tryb 0 timera to 13 bitow bez przeladowania (-> 30.7)" },
    { 1.0 / 4.0,  "PIC18: PLL x4 wylaczona albo pominiete Fosc/4 w rachunku (-> 26.7, 30.9)" },
    { 1.0 / 2.0,  "preskaler o jeden stopien za duzy albo o polowe za dluga nastawa" },
    { 11.0592 / 12.0, "kwarc 11,0592 MHz, a w programie 12 MHz (-> 33.6)" },
    { 12.0 / 11.0592, "kwarc 12 MHz, a w programie 11,0592 MHz (-> 33.6)" },
    { 2.0,        "STM32: preskaler APB1 > 1 podwaja zegar timerow (-> 26.8); AVR: bit U2X0" },
    { 4.0,        "PIC18: PLL x4 wlaczona, a w programie zegar bez PLL (-> 26.7)" },
    { 8.0,        "ATmega: w programie F_CPU = 1 MHz, a uklad pracuje na 8 MHz" },
    { 12.0,       "STC8H: timer w trybie 1T, a nastawy policzono dla zegara/12 (-> 30.7)" },
};
#define PODEJRZANYCH    (sizeof podejrzani / sizeof podejrzani[0])

static void rozpoznaj(double oczekiwana, double zmierzona)
{
    double iloraz = zmierzona / oczekiwana, najblizej = 1e9;
    const podejrzany_t *kto = NULL;
    unsigned i;

    for (i = 0; i < PODEJRZANYCH; i++) {
        double odleglosc = fabs(log(iloraz / podejrzani[i].iloraz));

        if (odleglosc < najblizej) {
            najblizej = odleglosc;
            kto = &podejrzani[i];
        }
    }
    printf("  %8.1f Hz zamiast %6.1f Hz: iloraz %.4f", zmierzona, oczekiwana, iloraz);
    if (fabs(log(iloraz)) < 0.02) {
        printf("  -> zegar w porzadku (odchylka %+.1f%%)\n", (iloraz - 1.0) * 100.0);
    } else if (najblizej < 0.02) {
        printf(" = %.4f\n      %s\n", kto->iloraz, kto->przyczyna);
    } else {
        printf("  -> zaden dzielnik; szukaj w nastawach timera\n");
    }
}

/* ---------- 2. UART z niezgodną prędkością ------------------------------------------------- */
/* Poziom linii nadajnika w chwili t (w bitach nadajnika): ramki 8N1 jedna za drugą */
static int poziom(const uint8_t *tekst, unsigned n, double t)
{
    long bit = (long)floor(t);
    unsigned znak, w_ramce;

    if (t < 0.0 || bit >= (long)n * 10) {
        return 1;                       /* cisza: stan wysoki */
    }
    znak = (unsigned)(bit / 10);
    w_ramce = (unsigned)(bit % 10);
    if (w_ramce == 0) {
        return 0;                       /* bit startu */
    }
    if (w_ramce == 9) {
        return 1;                       /* bit stopu */
    }
    return (tekst[znak] >> (w_ramce - 1U)) & 1;
}

/* Odbiornik próbkuje w środku swoich bitów; k = prędkość nadajnika / prędkość odbiornika */
static void odbierz(const char *napis, double k)
{
    const uint8_t *tekst = (const uint8_t *)napis;
    unsigned n = (unsigned)strlen(napis), odebrano = 0, bledow = 0, i;
    double t = 0.0, koniec = n * 10.0, krok = 1e-3;

    printf("  k = %-6.4g", k);
    while (t < koniec && odebrano < 24) {
        uint8_t bajt = 0;

        while (t < koniec && poziom(tekst, n, t) == 1) {        /* czekaj na zbocze startu */
            t += krok;
        }
        if (t >= koniec) {
            break;
        }
        for (i = 0; i < 8; i++) {       /* środki bitów danych: 1,5; 2,5; ... bitu odbiornika */
            if (poziom(tekst, n, t + (1.5 + i) * k)) {
                bajt |= (uint8_t)(1U << i);
            }
        }
        if (poziom(tekst, n, t + 9.5 * k) == 0) {
            bledow++;                   /* w miejscu bitu stopu jest zero: błąd ramki */
        }
        printf(" %02X", bajt);
        odebrano++;
        t += 9.5 * k;                   /* odbiornik kończy ramkę w środku bitu stopu */
        while (t < koniec && poziom(tekst, n, t) == 0) {        /* doczekaj stanu wysokiego */
            t += krok;
        }
    }
    printf("   (bledow ramki: %u)\n", bledow);
}

int main(void)
{
    static const double k[] = { 1.0, 1.03, 1.06, 0.94, 2.0, 0.5, 8.0, 0.125, 12.0 / 11.0592 };
    unsigned i;

    printf("1. Wzorzec z zegar.c: dioda 0 powinna dawac 500 Hz\n");
    rozpoznaj(500.0, 500.0);
    rozpoznaj(500.0, 62.5);
    rozpoznaj(500.0, 122.07);
    rozpoznaj(500.0, 1000.0);
    rozpoznaj(500.0, 6000.0);
    rozpoznaj(500.0, 460.8);
    rozpoznaj(500.0, 125.0);
    rozpoznaj(500.0, 55.6);
    rozpoznaj(500.0, 493.0);
    rozpoznaj(500.0, 310.0);

    printf("\n2. Uklad nadaje \"OK\\r\\n\" (4F 4B 0D 0A); k = predkosc nadajnika / odbiornika\n");
    for (i = 0; i < sizeof k / sizeof k[0]; i++) {
        odbierz("OK\r\n", k[i]);
    }
    printf("\n3. To samo dla znaku 'U' (55) nadanego cztery razy\n");
    for (i = 0; i < sizeof k / sizeof k[0]; i++) {
        odbierz("UUUU", k[i]);
    }
    return 0;
}
