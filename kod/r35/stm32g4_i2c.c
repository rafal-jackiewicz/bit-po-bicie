/* Rozdział 35.10: nowszy model I2C (serie G0, G4, L4 i inne) na przykładzie STM32G431.
   Plik sam definiuje potrzebne rejestry, żeby nie wymagał nagłówków serii G4.
   Zegar modułu 16 MHz (HSI), 100 kHz. Tylko do kompilacji; nie dla Blue Pill. */
#include <stdint.h>

typedef struct {
    volatile uint32_t CR1, CR2, OAR1, OAR2, TIMINGR, TIMEOUTR, ISR, ICR, PECR, RXDR, TXDR;
} i2c_nowy_t;
#define I2C_NOWY        ((i2c_nowy_t *)0x40005400UL)    /* I2C1 */

#define CR1_PE          (1UL << 0)
#define CR2_RD_WRN      (1UL << 10)     /* 1 – odczyt */
#define CR2_START       (1UL << 13)
#define CR2_STOP        (1UL << 14)
#define CR2_AUTOEND     (1UL << 25)     /* STOP samoczynnie po NBYTES bajtach */
#define CR2_NBYTES_POS  16
#define ISR_TXIS        (1UL << 1)      /* trzeba wpisać następny bajt */
#define ISR_RXNE        (1UL << 2)      /* odebrano bajt */
#define ISR_NACKF       (1UL << 4)      /* brak potwierdzenia */
#define ISR_STOPF       (1UL << 5)      /* wysłano STOP */
#define ISR_TC          (1UL << 6)      /* przesłano NBYTES bajtów, AUTOEND = 0 */

/* TIMINGR składa się z pięciu pól (-> 13.5). Czasy w okresach zegara po preskalerze. */
#define TIMINGR(presc, scldel, sdadel, sclh, scll)                                  \
    (((uint32_t)(presc) << 28) | ((uint32_t)(scldel) << 20) | ((uint32_t)(sdadel) << 16) | \
     ((uint32_t)(sclh) << 8) | (uint32_t)(scll))

/* 16 MHz / (3 + 1) = 4 MHz, okres 250 ns. Stan niski (19 + 1) * 250 ns = 5 us,
   stan wysoki (15 + 1) * 250 ns = 4 us; z opóźnieniami synchronizacji okres ok. 10 us. */
#define TIMINGR_100K    TIMINGR(3, 4, 2, 15, 19)        /* 0x30420F13 */

static void i2c_init(void)
{
    I2C_NOWY->CR1 = 0;                  /* nastawy czasowe wolno zmieniać tylko przy PE = 0 */
    I2C_NOWY->TIMINGR = TIMINGR_100K;
    I2C_NOWY->CR1 = CR1_PE;
}

/* Odczyt n bajtów (n <= 255) spod 7-bitowego adresu. Zwraca 0, gdy się udało. */
static uint8_t i2c_czytaj(uint8_t adres, uint8_t *bufor, uint8_t n)
{
    uint8_t i = 0;

    /* Jeden zapis opisuje całą wymianę: adres, kierunek, liczbę bajtów, START i STOP */
    I2C_NOWY->CR2 = ((uint32_t)adres << 1) | CR2_RD_WRN | ((uint32_t)n << CR2_NBYTES_POS) |
                    CR2_AUTOEND | CR2_START;
    while (!(I2C_NOWY->ISR & ISR_STOPF)) {      /* w prawdziwym programie: z limitem czasu */
        if ((I2C_NOWY->ISR & ISR_RXNE) && i < n) {
            bufor[i++] = (uint8_t)I2C_NOWY->RXDR;
        }
    }
    I2C_NOWY->ICR = ISR_STOPF | ISR_NACKF;      /* flagi kasuje wpisanie jedynki do ICR */
    return (uint8_t)(i != n);
}

static uint8_t bufor[2];

int main(void)
{
    i2c_init();
    while (1) {
        i2c_czytaj(0x48, bufor, 2);
    }
}
