/* Rozdział 34.9: ramka 16-bitowa w STM32. Dwa układy 74HC595 połączone w łańcuch
   (QH' pierwszego do SER drugiego) dostają 16 bitów jedną wymianą.
   SPI2: PB13 – SCK, PB15 – MOSI, PB12 – RCLK obu układów. Tylko do kompilacji. */
#include <stdint.h>
#include "stm32f103xb.h"
#include "start.h"

static void spi16_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_SPI2EN;
    GPIOB->BSRR = GPIO_BSRR_BS12;
    GPIOB->CRH = (GPIOB->CRH & 0x0000FFFFU) | 0xB4B30000U;
    /* DFF: ramka 16-bitowa; BR = 010: f_PCLK / 8 = 1 MHz; tryb 0.
       Bit DFF wolno zmieniać tylko przy wyłączonym SPE. */
    SPI2->CR1 = SPI_CR1_DFF | SPI_CR1_SSM | SPI_CR1_SSI | SPI_CR1_MSTR | (2U << SPI_CR1_BR_Pos);
    SPI2->CR1 |= SPI_CR1_SPE;
}

static uint16_t spi16_transfer(uint16_t slowo)
{
    while (!(SPI2->SR & SPI_SR_TXE)) {
    }
    SPI2->DR = slowo;                   /* 16 taktów zegara, najstarszy bit pierwszy */
    while (!(SPI2->SR & SPI_SR_RXNE)) {
    }
    return (uint16_t)SPI2->DR;
}

/* Starszy bajt trafia do dalszego układu łańcucha, młodszy do bliższego */
static void hc595x2_zapisz(uint16_t wyjscia)
{
    GPIOB->BSRR = GPIO_BSRR_BR12;
    spi16_transfer(wyjscia);
    GPIOB->BSRR = GPIO_BSRR_BS12;
}

int main(void)
{
    uint16_t wzor = 0x0001;

    start_init();
    spi16_init();
    while (1) {
        hc595x2_zapisz(wzor);
        wzor = (uint16_t)((wzor << 1) | (wzor >> 15));
        czekaj_ms(100);
    }
}
