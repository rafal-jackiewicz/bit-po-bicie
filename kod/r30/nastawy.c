/* Rozdział 30.3: zadanie odwrotne – dobór preskalera i liczby zliczeń dla zadanej częstotliwości.
   Program nie dotyka timerów: liczy nastawy dla timerów czterech rodzin i wypisuje je razem
   z błędem. Wydruk jest taki sam na każdym układzie. */
#include <stdint.h>
#include "start.h"
#include "pamiec.h"
#include "dobor.h"

/* Podziały preskalera z opisów rejestrów (-> 30.7–30.9) */
static const W_FLASH uint16_t AVR_T0[] = { 1, 8, 64, 256, 1024 };               /* także Timer 1 */
static const W_FLASH uint16_t AVR_T2[] = { 1, 8, 32, 64, 128, 256, 1024 };
static const W_FLASH uint16_t PIC_T0[] = { 1, 2, 4, 8, 16, 32, 64, 128, 256 };
static const W_FLASH uint16_t STC_T0[] = { 1, 12 };

static const W_FLASH uint32_t CZESTOTLIWOSCI[] = { 10000UL, 1000UL, 100UL, 1UL };
#define ILE_F   (sizeof(CZESTOTLIWOSCI) / sizeof(CZESTOTLIWOSCI[0]))

static void wyslij_liczbe(uint32_t x)       /* liczba dziesiętnie, bez zer wiodących */
{
    char cyfry[10];
    uint8_t ile = 0;

    do {
        cyfry[ile++] = (char)('0' + (uint8_t)(x % 10UL));
        x /= 10UL;
    } while (x != 0);
    while (ile > 0) {
        wyslij_znak(cyfry[--ile]);
    }
}

static void wypisz(uint32_t f_clk, uint32_t f, uint8_t znaleziono, const nastawa_t *w)
{
    wyslij_tekst("  ");
    wyslij_liczbe(f);
    wyslij_tekst(" Hz: ");
    if (!znaleziono) {
        wyslij_tekst("brak\r\n");
        return;
    }
    wyslij_tekst("P=");
    wyslij_liczbe(w->p);
    wyslij_tekst(" N=");
    wyslij_liczbe(w->n);
    wyslij_tekst(" blad ");
    {
        int32_t b = blad_ppm(f_clk, f, w);
        if (b < 0) {
            wyslij_znak('-');
            b = -b;
        }
        wyslij_liczbe((uint32_t)b);
    }
    wyslij_tekst(" ppm\r\n");
}

static void tabela(const char *nazwa, uint32_t f_clk, const W_FLASH uint16_t *lista,
                   uint8_t ile, uint32_t n_max)
{
    nastawa_t w;
    uint8_t i, jest;

    wyslij_tekst(nazwa);
    wyslij_tekst("\r\n");
    for (i = 0; i < ILE_F; i++) {
        uint32_t f = CZESTOTLIWOSCI[i];
        if (ile != 0) {
            jest = dobierz_z_listy(f_clk, f, lista, ile, n_max, &w);
        } else {
            jest = dobierz_dowolny(f_clk, f, n_max, 32, &w);
        }
        wypisz(f_clk, f, jest, &w);
    }
}

int main(void)
{
    start_init();
    tabela("ATmega Timer 0, 16 MHz, 8 bitow", 16000000UL, AVR_T0, 5, 256UL);
    tabela("ATmega Timer 1, 16 MHz, 16 bitow", 16000000UL, AVR_T0, 5, 65536UL);
    tabela("ATmega Timer 2, 16 MHz, 8 bitow", 16000000UL, AVR_T2, 7, 256UL);
    tabela("PIC18 Timer 0, 4 MHz, 16 bitow", 4000000UL, PIC_T0, 9, 65536UL);
    tabela("STC8H Timer 0, 24 MHz, 16 bitow", 24000000UL, STC_T0, 2, 65536UL);
    tabela("STC8H Timer 0, 11,0592 MHz", 11059200UL, STC_T0, 2, 65536UL);
    tabela("STM32 TIM2, 8 MHz, preskaler dowolny", 8000000UL, 0, 0, 65536UL);
    tabela("STM32 TIM2, 72 MHz", 72000000UL, 0, 0, 65536UL);
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
