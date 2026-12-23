/* Rozdział 53.4: rozbiór wartości rejestru na pola. Debugger pokazuje liczbę; ten program
   pokazuje, co ona znaczy. Opis rejestru to tablica pól (nazwa, pozycja, szerokość) – te same
   trzy wielkości, z których w rozdziale 13 powstawały maski.
   Użycie:  rozbierz REJESTR WARTOSC      np.  rozbierz TCCR0B 0x03
            rozbierz                      wypisuje znane rejestry */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *nazwa;
    uint8_t pozycja, szerokosc;
} pole_t;

typedef struct {
    const char *nazwa, *uklad;
    uint8_t bitow;
    pole_t pola[12];
} rejestr_t;

static const rejestr_t rejestry[] = {
    { "TCCR0A", "ATmega328P", 8,
      { { "COM0A", 6, 2 }, { "COM0B", 4, 2 }, { "WGM01:0", 0, 2 } } },
    { "TCCR0B", "ATmega328P", 8,
      { { "FOC0A", 7, 1 }, { "FOC0B", 6, 1 }, { "WGM02", 3, 1 }, { "CS0", 0, 3 } } },
    { "T2CON", "PIC18F45K22", 8,
      { { "T2OUTPS", 3, 4 }, { "TMR2ON", 2, 1 }, { "T2CKPS", 0, 2 } } },
    { "TMOD", "8051", 8,
      { { "T1_GATE", 7, 1 }, { "T1_C/T", 6, 1 }, { "T1_M", 4, 2 },
        { "T0_GATE", 3, 1 }, { "T0_C/T", 2, 1 }, { "T0_M", 0, 2 } } },
    { "SYST_CSR", "Cortex-M3", 32,
      { { "COUNTFLAG", 16, 1 }, { "CLKSOURCE", 2, 1 }, { "TICKINT", 1, 1 }, { "ENABLE", 0, 1 } } },
    { "USART_BRR", "STM32F103", 32,
      { { "DIV_Mantissa", 4, 12 }, { "DIV_Fraction", 0, 4 } } },
    { "RCC_CFGR", "STM32F103", 32,
      { { "MCO", 24, 3 }, { "USBPRE", 22, 1 }, { "PLLMUL", 18, 4 }, { "PLLXTPRE", 17, 1 },
        { "PLLSRC", 16, 1 }, { "ADCPRE", 14, 2 }, { "PPRE2", 11, 3 }, { "PPRE1", 8, 3 },
        { "HPRE", 4, 4 }, { "SWS", 2, 2 }, { "SW", 0, 2 } } },
};
#define REJESTROW   (sizeof rejestry / sizeof rejestry[0])

static uint32_t maska(uint8_t pozycja, uint8_t szerokosc)       /* wzór z 13.2 */
{
    return (szerokosc >= 32U ? 0xFFFFFFFFUL : ((1UL << szerokosc) - 1UL)) << pozycja;
}

static void dwojkowo(uint32_t x, uint8_t bitow)
{
    while (bitow--) {
        putchar(((x >> bitow) & 1U) ? '1' : '0');
    }
}

static void rozbierz(const rejestr_t *r, uint32_t wartosc)
{
    uint32_t opisane = 0, reszta;
    unsigned i;

    printf("%s (%s) = 0x%0*lX\n", r->nazwa, r->uklad, r->bitow / 4, (unsigned long)wartosc);
    for (i = 0; i < 12 && r->pola[i].nazwa != NULL; i++) {
        const pole_t *p = &r->pola[i];
        uint32_t m = maska(p->pozycja, p->szerokosc);
        uint32_t v = (wartosc & m) >> p->pozycja;

        opisane |= m;
        if (p->szerokosc == 1) {
            printf("  bit %2u      %-13s ", (unsigned)p->pozycja, p->nazwa);
        } else {
            printf("  bity %2u..%-2u %-13s ", (unsigned)(p->pozycja + p->szerokosc - 1U),
                   (unsigned)p->pozycja, p->nazwa);
        }
        dwojkowo(v, p->szerokosc);
        printf(" = %lu\n", (unsigned long)v);
    }
    reszta = wartosc & ~opisane;
    if (reszta != 0) {
        printf("  UWAGA: jedynki poza opisanymi polami: 0x%lX\n", (unsigned long)reszta);
    }
}

int main(int argc, char *argv[])
{
    unsigned i, znaleziono = 0;

    if (argc < 3) {
        printf("znane rejestry:");
        for (i = 0; i < REJESTROW; i++) {
            printf(" %s", rejestry[i].nazwa);
        }
        printf("\n");
        return argc == 1 ? 0 : 1;
    }
    for (i = 0; i < REJESTROW; i++) {
        if (strcmp(rejestry[i].nazwa, argv[1]) == 0) {
            rozbierz(&rejestry[i], (uint32_t)strtoul(argv[2], NULL, 0));
            znaleziono = 1;
        }
    }
    if (!znaleziono) {
        fprintf(stderr, "nie znam rejestru %s\n", argv[1]);
        return 1;
    }
    return 0;
}
