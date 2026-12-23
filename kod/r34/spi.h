/* Rozdział 34.5–34.9: sprzętowe SPI, układ nadrzędny, 8 bitów, najstarszy bit pierwszy.
   Program może przed dołączeniem pliku zdefiniować:
       SPI_TRYB    numer trybu 0..3 (bit 1 = CPOL, bit 0 = CPHA); domyślnie 0
       SPI_F_MAX   największa dopuszczalna częstotliwość zegara w Hz; domyślnie 1 MHz
   Plik dobiera najmniejszy dzielnik, przy którym f_SCK <= SPI_F_MAX.

                 STC8H8K64U     ATmega328P     PIC18F45K22     Blue Pill
     SCK         P1.5           PB5            RC3             PB13 (SPI2)
     MOSI        P1.3           PB3            RC5 (SDO1)      PB15
     MISO        P1.4           PB4            RC4 (SDI1)      PB14
     wybór (CS)  P1.6           PB2            RC2             PB12                      */
#ifndef SPI_H
#define SPI_H
#include <stdint.h>
#include "zalozenia.h"

#ifndef SPI_TRYB
#define SPI_TRYB    0
#endif
#ifndef SPI_F_MAX
#define SPI_F_MAX   1000000UL
#endif
ZALOZENIE(SPI_TRYB >= 0 && SPI_TRYB <= 3, tryb_spi);

#define DZIEL_W_GORE(a, b)      (((a) + (b) - 1UL) / (b))

static void spi_init(void);                 /* część sprzętowa */
static uint8_t spi_transfer(uint8_t bajt);  /* wyślij bajt, zwróć bajt odebrany w tym czasie */

/* Wymiana bloku: wysyła n bajtów z 'nad' i zapisuje odebrane do 'odb'.
   Wskaźnik pusty (0) oznacza: wysyłaj 0xFF albo nie zapisuj odebranych. */
static inline void spi_blok(const uint8_t *nad, uint8_t *odb, uint8_t n)
{
    uint8_t i, bajt;

    for (i = 0; i < n; i++) {
        bajt = spi_transfer(nad ? nad[i] : 0xFFU);
        if (odb) {
            odb[i] = bajt;
        }
    }
}

#if defined(__SDCC)     /* ===== STC8H8K64U ==================================================== */
#include "stc8h.h"

#define F_CLK           24000000UL
#if   F_CLK / 4UL <= SPI_F_MAX
#define SPI_SPR         0x00U               /* SYSclk / 4 */
#elif F_CLK / 8UL <= SPI_F_MAX
#define SPI_SPR         0x01U               /* SYSclk / 8 */
#elif F_CLK / 16UL <= SPI_F_MAX
#define SPI_SPR         0x02U               /* SYSclk / 16 */
#elif F_CLK / 32UL <= SPI_F_MAX
#define SPI_SPR         0x03U               /* SYSclk / 32 */
#else
#error "SPI_F_MAX za male dla dzielnikow STC8H"
#endif

__sbit __at (0x96) SPI_CS;                  /* P1.6 */
#define SPI_WYBIERZ()   (SPI_CS = 0)
#define SPI_ZWOLNIJ()   (SPI_CS = 1)

static void spi_init(void)
{
    SPI_CS = 1;
    P1M0 |= 0x68;                           /* P1.3, P1.5, P1.6: wyjścia przeciwsobne */
    P1M1 &= ~0x78;                          /* P1.4: tryb zwykły 8051, służy za wejście */
    SPSTAT = 0xC0;                          /* skasuj SPIF i WCOL wpisaniem jedynek */
    SPCTL = (uint8_t)(0xD0U | (SPI_TRYB << 2) | SPI_SPR);   /* SSIG, SPEN, MSTR; CPOL, CPHA */
}

static uint8_t spi_transfer(uint8_t bajt)
{
    SPDAT = bajt;                           /* zapis rozpoczyna osiem taktów zegara */
    while (!(SPSTAT & 0x80)) {              /* SPIF: bajt przesłany */
    }
    SPSTAT = 0xC0;
    return SPDAT;
}

#elif defined(__AVR__)  /* ===== ATmega328P ==================================================== */
#include <avr/io.h>

#define F_CLK           16000000UL
#if   F_CLK / 2UL <= SPI_F_MAX
#define SPI_SPR         0x00U
#define SPI_2X          1U                  /* f_clk / 2 */
#elif F_CLK / 4UL <= SPI_F_MAX
#define SPI_SPR         0x00U
#define SPI_2X          0U                  /* f_clk / 4 */
#elif F_CLK / 8UL <= SPI_F_MAX
#define SPI_SPR         0x01U
#define SPI_2X          1U                  /* f_clk / 8 */
#elif F_CLK / 16UL <= SPI_F_MAX
#define SPI_SPR         0x01U
#define SPI_2X          0U                  /* f_clk / 16 */
#elif F_CLK / 32UL <= SPI_F_MAX
#define SPI_SPR         0x02U
#define SPI_2X          1U                  /* f_clk / 32 */
#elif F_CLK / 64UL <= SPI_F_MAX
#define SPI_SPR         0x02U
#define SPI_2X          0U                  /* f_clk / 64 */
#elif F_CLK / 128UL <= SPI_F_MAX
#define SPI_SPR         0x03U
#define SPI_2X          0U                  /* f_clk / 128 */
#else
#error "SPI_F_MAX za male dla dzielnikow ATmega"
#endif

#define SPI_WYBIERZ()   (PORTB &= (uint8_t)~(1 << PORTB2))
#define SPI_ZWOLNIJ()   (PORTB |= (1 << PORTB2))

static void spi_init(void)
{
    PORTB |= (1 << PORTB2);                 /* linia wyboru nieaktywna */
    DDRB |= (1 << DDB2) | (1 << DDB3) | (1 << DDB5);    /* SS, MOSI, SCK: wyjścia */
    SPCR = (uint8_t)((1 << SPE) | (1 << MSTR) | (SPI_TRYB << CPHA) | SPI_SPR);
    SPSR = (uint8_t)(SPI_2X << SPI2X);
}

static uint8_t spi_transfer(uint8_t bajt)
{
    SPDR = bajt;
    while (!(SPSR & (1 << SPIF))) {         /* SPIF kasuje odczyt SPSR, a potem SPDR */
    }
    return SPDR;
}

#elif defined(__XC8)    /* ===== PIC18F45K22: MSSP1 ============================================ */
#include <xc.h>

#define F_OSC           16000000UL
#define SPI_N           DZIEL_W_GORE(F_OSC, 4UL * SPI_F_MAX)    /* f_SCK = F_osc / (4 * N) */
ZALOZENIE(SPI_N >= 1UL && SPI_N <= 256UL, dzielnik_spi);

#if (SPI_TRYB & 1) == 0
#define SPI_CKE         0x40U               /* CKE jest odwrotnością CPHA */
#else
#define SPI_CKE         0x00U
#endif

#define SPI_WYBIERZ()   (LATCbits.LATC2 = 0)
#define SPI_ZWOLNIJ()   (LATCbits.LATC2 = 1)

static void spi_init(void)
{
    ANSELC &= ~0x3C;                        /* RC2..RC5: piny cyfrowe */
    LATCbits.LATC2 = 1;
    TRISC = (uint8_t)((TRISC & ~0x2C) | 0x10);  /* RC2, RC3, RC5: wyjścia; RC4: wejście */
    SSP1STAT = SPI_CKE;                     /* SMP = 0: próbka w środku bitu */
#if SPI_N == 1
    SSP1CON1 = (uint8_t)(0x20U | ((SPI_TRYB & 2) << 3));            /* SSPEN, CKP; F_osc / 4 */
#else
    SSP1ADD = (uint8_t)(SPI_N - 1UL);
    SSP1CON1 = (uint8_t)(0x20U | ((SPI_TRYB & 2) << 3) | 0x0AU);    /* F_osc / (4 * (SSP1ADD + 1)) */
#endif
}

static uint8_t spi_transfer(uint8_t bajt)
{
    SSP1BUF = bajt;
    while (!SSP1STATbits.BF) {              /* BF: w buforze jest odebrany bajt */
    }
    return SSP1BUF;                         /* odczyt kasuje BF */
}

#else                   /* ===== Blue Pill: SPI2 =============================================== */
#include "stm32f103xb.h"

#define F_PCLK          8000000UL           /* zegar magistrali APB1 */
#if   F_PCLK / 2UL <= SPI_F_MAX
#define SPI_BR          0U
#elif F_PCLK / 4UL <= SPI_F_MAX
#define SPI_BR          1U
#elif F_PCLK / 8UL <= SPI_F_MAX
#define SPI_BR          2U
#elif F_PCLK / 16UL <= SPI_F_MAX
#define SPI_BR          3U
#elif F_PCLK / 32UL <= SPI_F_MAX
#define SPI_BR          4U
#elif F_PCLK / 64UL <= SPI_F_MAX
#define SPI_BR          5U
#elif F_PCLK / 128UL <= SPI_F_MAX
#define SPI_BR          6U
#elif F_PCLK / 256UL <= SPI_F_MAX
#define SPI_BR          7U
#else
#error "SPI_F_MAX za male dla dzielnikow STM32"
#endif

#define SPI_WYBIERZ()   (GPIOB->BSRR = GPIO_BSRR_BR12)
#define SPI_ZWOLNIJ()   (GPIOB->BSRR = GPIO_BSRR_BS12)

static void spi_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
    GPIOB->BSRR = GPIO_BSRR_BS12;           /* linia wyboru nieaktywna */
    /* PB12: wyjście; PB13, PB15: wyjścia funkcji alternatywnej; PB14: wejście pływające */
    GPIOB->CRH = (GPIOB->CRH & 0x0000FFFFU) | 0xB4B30000U;
    /* SSM, SSI: stan linii NSS podaje program; MSTR; BR; numer trybu to bity CPOL i CPHA */
    SPI2->CR1 = SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_MSTR | (SPI_BR << SPI_CR1_BR_Pos) | SPI_TRYB;
    SPI2->CR1 |= SPI_CR1_SPE;
}

static uint8_t spi_transfer(uint8_t bajt)
{
    while (!(SPI2->SR & SPI_SR_TXE)) {      /* miejsce w rejestrze nadajnika */
    }
    SPI2->DR = bajt;
    while (!(SPI2->SR & SPI_SR_RXNE)) {     /* odebrano; odczyt DR kasuje RXNE */
    }
    return (uint8_t)SPI2->DR;
}

#endif
#endif
