/* Rozdział 25: rdzeń Cortex-M3 od środka. Program tylko dla STM32F103 (Blue Pill, arm-none-eabi-gcc).
   Pokazuje flagi rejestru APSR po dodawaniu, mapę pamięci, tablicę wektorów, adres rejestru jako
   sumę bazy i przesunięcia, włączanie zegara peryferium, bit-banding i instrukcje bitowe Thumb-2. */
#include "stm32f1xx.h"
#include "start.h"

/* --- 25.1: flagi po dodawaniu -------------------------------------------------------------------
   Pierwszy parametr przychodzi w r0, drugi w r1, wynik wraca w r0 (standard AAPCS).
   Instrukcja adds dodaje i ustawia flagi; mrs kopiuje rejestr stanu programu do r0. */
uint32_t apsr_po_dodaniu(uint32_t a, uint32_t b);
__asm__(".syntax unified            \n"
        ".thumb_func                \n"
        ".global apsr_po_dodaniu    \n"
        "apsr_po_dodaniu:           \n"
        "    adds  r0, r0, r1       \n"
        "    mrs   r0, apsr         \n"
        "    bx    lr               \n");

/* --- 25.5: bit-banding ---------------------------------------------------------------------------
   Każdy bit obszaru 0x20000000–0x200FFFFF ma własne słowo w obszarze aliasów od 0x22000000:
   adres aliasu = baza aliasów + przesunięcie bajtu * 32 + numer bitu * 4 */
#define ALIAS(aliasy, obszar, adres, bit) \
    (*(volatile uint32_t *)((aliasy) + ((uint32_t)(adres) - (obszar)) * 32U + (bit) * 4U))
#define BITBAND_RAM(adres, bit)     ALIAS(0x22000000UL, 0x20000000UL, adres, bit)
#define BITBAND_PER(adres, bit)     ALIAS(0x42000000UL, 0x40000000UL, adres, bit)

/* --- 25.6: działania, dla których Thumb-2 ma osobne instrukcje ------------------------------------ */
union ramka {                       /* pola bitowe: kompilator użyje instrukcji bfi i ubfx */
    struct {
        uint32_t typ     : 4;
        uint32_t dlugosc : 8;
        uint32_t adres   : 12;
        uint32_t flagi   : 8;
    } pola;
    uint32_t calosc;
};

#define OSOBNO __attribute__((noinline))     /* nie wklejaj funkcji w miejsce wywołania */

OSOBNO static uint32_t pole(uint32_t x)             { return (x >> 4) & 0xFFU; }
OSOBNO static uint32_t zera_wiodace(uint32_t x)     { return (uint32_t)__builtin_clz(x); }
OSOBNO static uint32_t odwroc_bajty(uint32_t x)     { return __builtin_bswap32(x); }
OSOBNO static uint32_t odwroc_bity(uint32_t x)      { return __RBIT(x); }
OSOBNO static uint32_t podziel(uint32_t a, uint32_t b)  { return a / b; }
OSOBNO static uint64_t pomnoz(uint32_t a, uint32_t b)   { return (uint64_t)a * b; }
OSOBNO static void wstaw(volatile union ramka *r, uint32_t d)   { r->pola.dlugosc = d; }

static volatile uint32_t zmienna = 0x12345678UL;
static volatile uint32_t slowo;
static volatile uint32_t mala = 0x00012345UL, duza = 2000000000UL, siedem = 7;
static volatile union ramka ramka;
static const uint32_t stala = 0xCAFEF00DUL;

static void hex32(const char *przed, uint32_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_tekst(przed);
    for (int i = 28; i >= 0; i -= 4) {
        wyslij_znak(cyfry[(x >> i) & 0x0FU]);
    }
}

static void liczba(const char *przed, uint32_t x)
{
    char cyfry[10];
    uint32_t n = 0;
    wyslij_tekst(przed);
    do {
        cyfry[n++] = (char)('0' + x % 10U);
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void flagi(uint32_t a, uint32_t b)
{
    uint32_t apsr = apsr_po_dodaniu(a, b);
    hex32("0x", a);
    hex32(" + 0x", b);
    hex32(" = 0x", a + b);
    liczba(":  N=", (apsr >> 31) & 1U);
    liczba(" Z=", (apsr >> 30) & 1U);
    liczba(" C=", (apsr >> 29) & 1U);
    liczba(" V=", (apsr >> 28) & 1U);
    wyslij_tekst("\r\n");
}

int main(void)
{
    uint32_t lokalna = 0;

    start_init();

    wyslij_tekst("flagi APSR po dodawaniu\r\n");
    flagi(0x00000012UL, 0x00000034UL);
    flagi(0x7FFFFFFFUL, 0x00000001UL);
    flagi(0xFFFFFFFFUL, 0x00000001UL);
    flagi(0x80000000UL, 0x80000000UL);

    wyslij_tekst("mapa pamieci\r\n");
    hex32("funkcja main   0x", (uint32_t)&main);
    hex32("\r\nstala          0x", (uint32_t)&stala);
    hex32("\r\nzmienna        0x", (uint32_t)&zmienna);
    hex32("\r\nzmienna lokalna 0x", (uint32_t)&lokalna);
    hex32("\r\nrejestr GPIOC->ODR 0x", (uint32_t)&GPIOC->ODR);
    hex32("\r\nrejestr SysTick->CTRL 0x", (uint32_t)&SysTick->CTRL);
    wyslij_tekst("\r\n");

    wyslij_tekst("tablica wektorow\r\n");
    hex32("slowo 0 (poczatkowy wskaznik stosu) 0x", *(const uint32_t *)0x08000000UL);
    hex32("\r\nslowo 1 (adres procedury resetu)    0x", *(const uint32_t *)0x08000004UL);
    wyslij_tekst("\r\n");

    wyslij_tekst("adres rejestru = baza + przesuniecie\r\n");
    hex32("APB2PERIPH_BASE 0x", APB2PERIPH_BASE);
    hex32(", GPIOC 0x", (uint32_t)GPIOC);
    liczba(", przesuniecie ODR ", (uint32_t)&GPIOC->ODR - (uint32_t)GPIOC);
    wyslij_tekst("\r\n");

    wyslij_tekst("zegar peryferium\r\n");
    RCC->APB1ENR &= ~RCC_APB1ENR_USART2EN;
    USART2->BRR = 1234;
    liczba("USART2 bez zegara: po zapisie 1234 odczyt BRR = ", USART2->BRR);
    RCC->APB1ENR |= RCC_APB1ENR_USART2EN;
    USART2->BRR = 1234;
    liczba(", z zegarem: ", USART2->BRR);
    wyslij_tekst("\r\n");

    wyslij_tekst("bit-banding\r\n");
    slowo = 0;
    hex32("slowo pod adresem 0x", (uint32_t)&slowo);
    hex32(", alias bitu 5: 0x", (uint32_t)&BITBAND_RAM(&slowo, 5));
    BITBAND_RAM(&slowo, 5) = 1;
    hex32("\r\npo zapisie 1 do aliasu: slowo = 0x", slowo);
    liczba(", odczyt aliasu bitu 5: ", BITBAND_RAM(&slowo, 5));
    hex32("\r\nalias bitu 13 rejestru GPIOC->ODR: 0x", (uint32_t)&BITBAND_PER(&GPIOC->ODR, 13));
    BITBAND_PER(&GPIOC->ODR, 13) = 1;
    hex32("\r\npo zapisie 1 do aliasu: GPIOC->ODR = 0x", GPIOC->ODR);
    wyslij_tekst("\r\n");

    wyslij_tekst("instrukcje bitowe\r\n");
    hex32("pole bitow 4-11 liczby 0x12345678: 0x", pole(zmienna));
    liczba("\r\nzera wiodace liczby 0x00012345: ", zera_wiodace(mala));
    hex32("\r\nodwrocenie bajtow 0x12345678: 0x", odwroc_bajty(zmienna));
    hex32("\r\nodwrocenie bitow 0x12345678: 0x", odwroc_bity(zmienna));
    wstaw(&ramka, 0xAB);
    hex32("\r\nramka po wpisaniu dlugosci 0xAB: 0x", ramka.calosc);
    liczba("\r\n2000000000 / 7 = ", podziel(duza, siedem));
    {
        uint64_t p = pomnoz(duza, siedem);
        hex32("\r\n2000000000 * 7 = 0x", (uint32_t)(p >> 32));
        hex32("", (uint32_t)p);
    }
    wyslij_tekst("\r\n");

    wyslij_tekst("identyfikacja\r\n");
    hex32("CPUID 0x", SCB->CPUID);
    wyslij_tekst("\r\n");

    for (;;) {
        pokaz_bajt(0x0F);
        czekaj_ms(500);
        pokaz_bajt(0x00);
        czekaj_ms(500);
    }
}
