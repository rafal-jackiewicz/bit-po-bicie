/* Rozdział 41.4: odbiór ramek o zmiennej długości. USART1 odbiera przez DMA w trybie kołowym,
   a przerwanie IDLE (cisza na linii przez czas jednej ramki znaku) mówi, że ramka się skończyła.
   Program odsyła każdą ramkę z jej długością. Blue Pill, RX = PA10.
   Tylko kompilacja (model UART w Renode nie zgłasza żądań DMA). */
#include <stdint.h>
#include "stm32f103xb.h"
#include "start.h"
#include "liczby.h"
#include "dma_model.h"

#define N   64U                         /* potęga dwójki, większa niż najdłuższa ramka */

static volatile uint8_t bufor[N];
static volatile uint8_t koniec_ramki;
static uint16_t odczyt;                 /* dokąd program już przeczytał */

void USART1_IRQHandler(void)
{
    if (USART1->SR & USART_SR_IDLE) {
        (void)USART1->DR;               /* flagę IDLE kasuje odczyt SR, a potem DR */
        koniec_ramki = 1;
    }
}

static void odbior_init(void)
{
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;
    GPIOA->CRH = (GPIOA->CRH & ~(0xFUL << 8)) | (0x4UL << 8);   /* PA10: wejście pływające */

    DMA1_Channel5->CPAR = (uint32_t)&USART1->DR;    /* USART1_RX to żądanie kanału 5 */
    DMA1_Channel5->CMAR = (uint32_t)bufor;
    DMA1_Channel5->CNDTR = N;
    DMA1_Channel5->CCR = DMA_CCR_MINC | DMA_CCR_CIRC | DMA_CCR_EN;  /* bajty, tryb kołowy */

    USART1->CR3 |= USART_CR3_DMAR;                  /* odbiornik zgłasza żądania DMA */
    USART1->CR1 |= USART_CR1_RE | USART_CR1_IDLEIE;
    NVIC_EnableIRQ(USART1_IRQn);
}

int main(void)
{
    start_init();
    odbior_init();
    while (1) {
        if (koniec_ramki) {
            uint16_t ile;

            koniec_ramki = 0;
            ile = dma_nowych(N, (uint16_t)DMA1_Channel5->CNDTR, odczyt);
            wyslij_liczbe(ile);
            wyslij_tekst(": ");
            while (ile--) {
                wyslij_znak((char)bufor[odczyt]);
                odczyt = (uint16_t)((odczyt + 1U) & (N - 1U));
            }
            wyslij_tekst("\r\n");
        }
    }
}
