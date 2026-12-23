/* Rozdział 41.3: ADC w trybie ciągłym z DMA w trybie kołowym. Próbki trafiają do bufora bez
   udziału procesora; przerwania połowy i końca bufora oddają programowi gotową połowę.
   Blue Pill, wejście PA1. Tylko kompilacja (Renode nie ma modelu ADC serii F1). */
#include <stdint.h>
#include "stm32f103xb.h"
#include "start.h"
#include "liczby.h"

#define N           512U                /* 15 873 próbek/s: połowa bufora co 16 ms */

static volatile uint16_t probki[N];
static volatile uint8_t gotowa;         /* 1: pierwsza połowa, 2: druga połowa */

void DMA1_Channel1_IRQHandler(void)
{
    uint32_t flagi = DMA1->ISR;

    DMA1->IFCR = flagi & (DMA_IFCR_CHTIF1 | DMA_IFCR_CTCIF1);   /* kasowanie zapisem jedynki */
    if (flagi & DMA_ISR_HTIF1) {
        gotowa = 1;                     /* DMA pisze teraz do drugiej połowy */
    }
    if (flagi & DMA_ISR_TCIF1) {
        gotowa = 2;                     /* DMA wróciło na początek */
    }
}

static void adc_dma_init(void)
{
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN | RCC_APB2ENR_IOPAEN;
    RCC->CFGR = (RCC->CFGR & ~RCC_CFGR_ADCPRE) | RCC_CFGR_ADCPRE_DIV2;  /* 8 MHz / 2 = 4 MHz */
    GPIOA->CRL &= ~(0xFUL << 4);                    /* PA1: wejście analogowe */

    DMA1_Channel1->CPAR = (uint32_t)&ADC1->DR;      /* źródło: zawsze ten sam rejestr */
    DMA1_Channel1->CMAR = (uint32_t)probki;         /* cel: kolejne komórki bufora */
    DMA1_Channel1->CNDTR = N;
    DMA1_Channel1->CCR = DMA_CCR_PSIZE_0 | DMA_CCR_MSIZE_0  /* elementy 16-bitowe */
                       | DMA_CCR_MINC               /* rośnie tylko adres w pamięci */
                       | DMA_CCR_CIRC               /* tryb kołowy */
                       | DMA_CCR_HTIE | DMA_CCR_TCIE
                       | DMA_CCR_EN;
    NVIC_EnableIRQ(DMA1_Channel1_IRQn);

    ADC1->SMPR2 = 7UL << 3;                         /* kanał 1: próbkowanie 239,5 taktu */
    ADC1->SQR3 = 1;                                 /* jedna konwersja w sekwencji: kanał 1 */
    ADC1->CR2 = ADC_CR2_ADON;                       /* zasilanie przetwornika */
    czekaj_ms(1);
    ADC1->CR2 |= ADC_CR2_CAL;                       /* kalibracja (-> 36) */
    while (ADC1->CR2 & ADC_CR2_CAL) {
    }
    ADC1->CR2 |= ADC_CR2_CONT | ADC_CR2_DMA;        /* praca ciągła, żądanie DMA po każdej próbce */
    ADC1->CR2 |= ADC_CR2_ADON;                      /* drugi zapis ADON: start */
}

static uint16_t srednia(const volatile uint16_t *p, uint16_t ile)
{
    uint32_t suma = 0;
    uint16_t i;

    for (i = 0; i < ile; i++) {
        suma += p[i];
    }
    return (uint16_t)(suma / ile);
}

int main(void)
{
    start_init();
    adc_dma_init();
    while (1) {
        uint8_t ktora = gotowa;

        if (ktora) {
            gotowa = 0;                 /* program ma 16 ms na tę połowę, potem DMA ją nadpisze */
            wyslij_liczbe(srednia(ktora == 1 ? &probki[0] : &probki[N / 2U], N / 2U));
            wyslij_tekst("\r\n");
        }
    }
}
