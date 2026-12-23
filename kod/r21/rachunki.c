/* Rozdział 21: rachunki elektryczne dla linijki diod zestawu startowego.
   Program liczy rezystor diody, prąd ośmiu diod i porównuje go z limitem układu z dokumentacji.
   Wszystkie obliczenia są całkowite: mV, uA, omy. */
#include "start.h"
#include "elektryka.h"

/* Limity z dokumentacji producentów. Status tych liczb jest różny: patrz tabela w 21.3. */
#if defined(__SDCC)
#define UKLAD           "STC8H8K64U"
#define ZASILANIE_mV    5000U
#define LIMIT_PINU_uA   20000UL     /* prąd jednego pinu */
#define LIMIT_SUMY_uA   70000UL     /* zalecany prąd całego układu */
#elif defined(__AVR__)
#define UKLAD           "ATmega328P"
#define ZASILANIE_mV    5000U
#define LIMIT_PINU_uA   20000UL     /* prąd, dla którego podano napięcia wyjściowe */
#define LIMIT_SUMY_uA   150000UL    /* suma prądów wypływających z jednej grupy pinów */
#elif defined(__XC8)
#define UKLAD           "PIC18F45K22"
#define ZASILANIE_mV    5000U
#define LIMIT_PINU_uA   25000UL     /* wartość graniczna jednego pinu */
#define LIMIT_SUMY_uA   185000UL    /* wartość graniczna prądu wypływającego ze wszystkich portów */
#else
#define UKLAD           "STM32F103"
#define ZASILANIE_mV    3300U
#define LIMIT_PINU_uA   8000UL      /* prąd, dla którego podano napięcia wyjściowe */
#define LIMIT_SUMY_uA   150000UL    /* wartość graniczna prądu zasilania, razem z poborem układu */
#endif

#define DIODA_mV        2000U       /* napięcie przewodzenia czerwonej diody */
#define PRAD_DIODY_uA   10000UL     /* prąd, którego nie chcemy przekroczyć */
#define REZYSTOR_om     330UL       /* rezystor użyty w zestawie startowym */

static void liczba(const char *przed, uint32_t x, const char *po)
{
    char cyfry[10];
    uint8_t n = 0;
    wyslij_tekst(przed);
    do {
        cyfry[n++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
    wyslij_tekst(po);
}

int main(void)
{
    uint16_t na_rezystorze = ZASILANIE_mV - DIODA_mV;
    uint32_t r_min, prad, suma, r_bazy;

    start_init();
    liczba(UKLAD ", zasilanie ", ZASILANIE_mV, " mV\r\n");

    /* rezystor diody */
    r_min = rezystor_om(na_rezystorze, PRAD_DIODY_uA);
    liczba("rezystor diody: co najmniej ", r_min, " om");
    liczba(", z szeregu E24: ", e24_w_gore(r_min), " om\r\n");

    /* rezystor zestawu startowego */
    prad = prad_uA(na_rezystorze, REZYSTOR_om);
    liczba("przy ", REZYSTOR_om, " om: ");
    liczba("", prad, " uA");
    liczba(", ", moc_uW(na_rezystorze, prad) / 1000UL, " mW w rezystorze\r\n");

    /* bilans prądów */
    suma = 8UL * prad;
    liczba("osiem diod: ", suma, " uA");
    liczba(", limit ", LIMIT_SUMY_uA, " uA: ");
    wyslij_tekst((prad <= LIMIT_PINU_uA && suma <= LIMIT_SUMY_uA) ? "w normie\r\n" : "ZA DUZO\r\n");

    /* pozostałe rachunki rozdziału */
    liczba("dzielnik 10k/20k: ", dzielnik_mV(5000U, 10000UL, 20000UL), " mV\r\n");
    r_bazy = rezystor_bazy_om(ZASILANIE_mV, 70000UL, 100U, 3U);
    liczba("rezystor bazy: najwyzej ", r_bazy, " om");
    liczba(", z szeregu E24: ", e24_w_dol(r_bazy), " om\r\n");
    liczba("stala czasowa 10k i 100 nF: ", tau_us(10000UL, 100UL), " us\r\n");

    /* cztery młodsze diody migają, gdy bilans jest w normie; cztery starsze, gdy nie */
    for (;;) {
        pokaz_bajt((prad <= LIMIT_PINU_uA && suma <= LIMIT_SUMY_uA) ? 0x0F : 0xF0);
        czekaj_ms(500);
        pokaz_bajt(0x00);
        czekaj_ms(500);
    }
}
