/* Rozdział 41.1: najprostsze użycie DMA – kopiowanie tablicy z pamięci do pamięci.
   Kanał 1 DMA1 przenosi 16 bajtów bez udziału procesora. Blue Pill. */
#include <stdint.h>
#include "stm32f103xb.h"
#include "start.h"
#include "liczby.h"

#define N   16U

static const uint8_t zrodlo[N] = { 1, 2, 3, 5, 8, 13, 21, 34, 55, 89, 144, 233, 121, 98, 219, 61 };
static uint8_t cel[N];

static void dma_kopiuj(const uint8_t *skad, uint8_t *dokad, uint16_t ile)
{
    RCC->AHBENR |= RCC_AHBENR_DMA1EN;
    DMA1_Channel1->CCR = 0;                         /* kanał wyłączony: wolno zmieniać nastawy */
    DMA1_Channel1->CPAR = (uint32_t)skad;           /* adres „peryferyjny”: tu źródło */
    DMA1_Channel1->CMAR = (uint32_t)dokad;          /* adres w pamięci: tu cel */
    DMA1_Channel1->CNDTR = ile;                     /* licznik elementów */
    DMA1->IFCR = DMA_IFCR_CGIF1;                    /* skasuj flagi kanału 1 */
    DMA1_Channel1->CCR = DMA_CCR_MEM2MEM            /* bez żądań: przenoś najszybciej, jak się da */
                       | DMA_CCR_PINC | DMA_CCR_MINC    /* oba adresy rosną po każdym elemencie */
                       | DMA_CCR_EN;                /* PSIZE = MSIZE = 00: elementy 8-bitowe;
                                                       DIR = 0: kierunek z CPAR do CMAR */
}

int main(void)
{
    uint8_t i, zgodnych = 0;

    start_init();
    dma_kopiuj(zrodlo, cel, N);
    while (!(DMA1->ISR & DMA_ISR_TCIF1)) {          /* czekaj na koniec przesyłania */
    }
    for (i = 0; i < N; i++) {
        if (cel[i] == zrodlo[i]) {
            zgodnych++;
        }
    }
    wyslij_tekst("DMA: zgodnych bajtow ");
    wyslij_liczbe(zgodnych);
    wyslij_tekst(", licznik ");
    wyslij_liczbe(DMA1_Channel1->CNDTR);
    wyslij_tekst(", ostatnie ");
    wyslij_liczbe(cel[N - 1U]);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
