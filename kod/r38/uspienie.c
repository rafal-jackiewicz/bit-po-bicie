/* Rozdział 38.3 i 38.7–38.10: uśpienie z okresowym wybudzaniem, mniej więcej co sekundę.

                 STC8H8K64U          ATmega328P            PIC18F45K22        Blue Pill
     tryb        Power-down          Power-down            Sleep              Sleep (WFI)
     budzik      licznik WKT         watchdog (przerw.)    watchdog           przerwanie TIM2    */
#include <stdint.h>
#include "start.h"
#include "liczby.h"

#if defined(__SDCC)     /* ===== STC8H8K64U ==================================================== */
#include "stc8h.h"

static void budzik_init(void)
{
    WKTCL = 0xCF;                       /* 2000 taktów po 16 / 32 kHz = 1 s; wpisuje się 1999 */
    WKTCH = 0x80 | 0x07;                /* WKTEN i starsze bity liczby 0x07CF */
}

static void spij(void)
{
    PCON |= 0x02;                       /* PD: zatrzymaj zegar */
    __asm
        nop
        nop
    __endasm;                           /* po wybudzeniu program idzie dalej od tego miejsca */
}

static void budzik_stop(void)
{
    WKTCH = 0x00;
}

#elif defined(__AVR__)  /* ===== ATmega328P ==================================================== */
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/sleep.h>
#include <avr/wdt.h>

EMPTY_INTERRUPT(WDT_vect)               /* przerwanie służy tylko do wybudzenia */

static void budzik_init(void)
{
    /* wyłącz zegar nieużywanym układom: I2C, trzy timery, SPI, ADC; zostaje UART */
    PRR = (1 << PRTWI) | (1 << PRTIM2) | (1 << PRTIM0) | (1 << PRTIM1)
        | (1 << PRSPI) | (1 << PRADC);
    ACSR = (1 << ACD);                  /* komparator analogowy wyłączony */
    cli();
    wdt_reset();
    MCUSR = 0;
    WDTCSR = (1 << WDCE) | (1 << WDE);  /* otwórz na cztery takty zapis nastaw watchdoga */
    WDTCSR = (1 << WDIE) | (1 << WDP2) | (1 << WDP1);   /* samo przerwanie, okres 1 s */
    sei();
}

static void spij(void)
{
    WDTCSR |= (1 << WDIE);              /* nastaw budzik (konieczne, gdy WDE = 1: patrz tekst) */
    SMCR = (1 << SM1) | (1 << SE);      /* tryb Power-down, zezwolenie na uśpienie */
    sleep_cpu();                        /* instrukcja SLEEP */
    SMCR = 0;                           /* po wybudzeniu: cofnij zezwolenie */
}

static void budzik_stop(void)
{
    wdt_disable();
}

#elif defined(__XC8)    /* ===== PIC18F45K22: bity konfiguracyjne WDTEN = SWON, WDTPS = 256 ==== */
#include <xc.h>

static void budzik_init(void)
{
    OSCCONbits.IDLEN = 0;               /* SLEEP zatrzymuje także zegar układów peryferyjnych */
    WDTCONbits.SWDTEN = 1;              /* watchdog: 4 ms * 256 = 1,02 s */
}

static void spij(void)
{
    SLEEP();                            /* zeruje watchdoga i usypia; tu watchdog budzi */
    NOP();
}

static void budzik_stop(void)
{
    WDTCONbits.SWDTEN = 0;              /* bez tego watchdog zresetuje pracujący program */
}

#else                   /* ===== Blue Pill: tryb Sleep, wybudza przerwanie TIM2 ================ */
#include "stm32f103xb.h"

static volatile uint8_t tyk;

static void budzik_init(void)
{
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;
    TIM2->PSC = 8000 - 1;               /* 8 MHz / 8000 = 1 kHz */
    TIM2->ARR = 1000 - 1;               /* 1000 taktów: 1 s */
    TIM2->EGR = TIM_EGR_UG;             /* przepisz preskaler */
    TIM2->SR = 0;
    TIM2->DIER = TIM_DIER_UIE;
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CR1 = TIM_CR1_CEN;
    SCB->SCR &= ~SCB_SCR_SLEEPDEEP_Msk; /* zwykły Sleep: staje tylko zegar rdzenia */
}

void TIM2_IRQHandler(void)
{
    TIM2->SR = ~TIM_SR_UIF;
    tyk = 1;
}

static void spij(void)
{
    tyk = 0;
    while (!tyk) {                      /* budzi każde przerwanie: sprawdź, czy to było nasze */
        __WFI();
    }
}

static void budzik_stop(void)
{
    TIM2->CR1 = 0;
}
#endif

int main(void)
{
    uint8_t i;

    start_init();
    wyslij_tekst("start\r\n");
    budzik_init();
    for (i = 1; i <= 5; i++) {
        czekaj_ms(5);                   /* daj nadajnikowi UART dokończyć ostatni znak */
        spij();
        wyslij_tekst("pobudka ");
        wyslij_liczbe(i);
        wyslij_tekst("\r\n");
    }
    budzik_stop();                      /* koniec spania: budzik nie jest już potrzebny */
    wyslij_tekst("koniec\r\n");
    while (1) {
    }
}
