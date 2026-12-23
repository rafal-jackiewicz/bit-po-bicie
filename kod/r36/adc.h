/* Rozdział 36.8–36.12: przetwornik analogowo-cyfrowy czterech rodzin, pomiar na żądanie.
     adc_init()          – włącz przetwornik, ustaw zegar i pin wejściowy
     adc_czytaj(kanal)   – jeden pomiar; wynik dosunięty do prawej albo ADC_BLAD
     adc_suma(kanal, k)  – suma 2^k pomiarów
   Każda rodzina podaje: ADC_BITY, ADC_U_REF_MV (wartość nominalna), ADC_KANAL_WEJSCIE,
   ADC_KANAL_WZORZEC i ADC_WZORZEC_MV (wewnętrzne napięcie wzorcowe). */
#ifndef ADC_H
#define ADC_H
#include <stdint.h>
#include "start.h"
#include "zalozenia.h"
#include "adc_rachunki.h"

#define ADC_BLAD        0xFFFFU         /* przetwornik nie skończył pomiaru w limicie czasu */
#define ADC_LIMIT       20000U

static uint8_t adc_blad_czasu;          /* 1 – oczekiwanie przekroczyło limit */

/* Czekaj, aż warunek przestanie być prawdziwy, ale nie w nieskończoność (-> 25.10) */
#define ADC_CZEKAJ_DOPOKI(warunek)                              \
    do {                                                        \
        uint16_t limit_ = ADC_LIMIT;                            \
        while (warunek) {                                       \
            if (--limit_ == 0) {                                \
                adc_blad_czasu = 1;                             \
                break;                                          \
            }                                                   \
        }                                                       \
    } while (0)

#if defined(__SDCC)                     /* ---- STC8H8K64U: 12 bitów, wejście P1.0 (kanał 0) ---- */
#include "stc8h.h"
#define ADC_BITY            12
#define ADC_U_REF_MV        5000U       /* wyprowadzenie Vref+ połączone z zasilaniem */
#define ADC_KANAL_WEJSCIE   0
#define ADC_KANAL_WZORZEC   15          /* wewnętrzne źródło 1,19 V */
#define ADC_WZORZEC_MV      1190U
#define F_CLK               24000000UL
#define ADC_SPEED           2           /* zegar ADC = f_clk / 2 / (SPEED + 1) = 4 MHz */

static void adc_init(void)
{
    P_SW2 |= EAXFR;                     /* ADCTIM leży w obszarze rozszerzonym */
    P1M1 |= 0x01;                       /* P1.0: wejście o wysokiej impedancji */
    P1M0 &= ~0x01;
    ADCTIM = 0x3F;                      /* próbkowanie 32 takty, razem 47 taktów na pomiar */
    ADCCFG = 0x20 | ADC_SPEED;          /* RESFMT = 1: wynik dosunięty do prawej */
    ADC_CONTR = 0x80;                   /* ADC_POWER: włącz zasilanie przetwornika */
    czekaj_ms(2);                       /* nota: około 1 ms na ustalenie */
}

static uint16_t adc_czytaj(uint8_t kanal)
{
    ADC_CONTR = (uint8_t)(0xC0U | (kanal & 0x0FU));     /* ADC_POWER, ADC_START, kanał */
    ADC_CZEKAJ_DOPOKI(!(ADC_CONTR & 0x20));             /* ADC_FLAG: pomiar skończony */
    ADC_CONTR &= ~0x20;                                 /* flagę kasuje program */
    if (adc_blad_czasu) {
        adc_blad_czasu = 0;             /* następny pomiar zaczyna od nowa */
        return ADC_BLAD;
    }
    return (uint16_t)(((uint16_t)ADC_RES << 8) | ADC_RESL);
}

#elif defined(__AVR__)                  /* ---- ATmega328P: 10 bitów, wejście PC0 (ADC0) ---- */
#include <avr/io.h>
#define ADC_BITY            10
#define ADC_U_REF_MV        5000U       /* odniesienie: AVCC */
#define ADC_KANAL_WEJSCIE   0
#define ADC_KANAL_WZORZEC   14          /* wewnętrzne źródło 1,1 V */
#define ADC_WZORZEC_MV      1100U
#define F_CLK               16000000UL
#define ADC_ADPS            7           /* 16 MHz / 2^7 = 125 kHz: w przedziale 50–200 kHz */
ZALOZENIE((F_CLK >> ADC_ADPS) <= 200000UL && (F_CLK >> ADC_ADPS) >= 50000UL, zegar_adc);

static void adc_init(void)
{
    DIDR0 = (1 << ADC0D);               /* PC0: wyłącz bufor wejścia cyfrowego */
    ADMUX = (1 << REFS0);               /* odniesienie AVCC, wynik dosunięty do prawej, kanał 0 */
    ADCSRA = (1 << ADEN) | ADC_ADPS;    /* włącz przetwornik, preskaler 128 */
}

static uint16_t adc_czytaj(uint8_t kanal)
{
    ADMUX = (uint8_t)((1 << REFS0) | (kanal & 0x0FU));
    ADCSRA |= (1 << ADSC);              /* start pomiaru; sprzęt zeruje ADSC po zakończeniu */
    ADC_CZEKAJ_DOPOKI(ADCSRA & (1 << ADSC));
    if (adc_blad_czasu) {
        adc_blad_czasu = 0;             /* następny pomiar zaczyna od nowa */
        return ADC_BLAD;
    }
    return ADC;                         /* kompilator czyta ADCL, potem ADCH */
}

#elif defined(__XC8)                    /* ---- PIC18F45K22: 10 bitów, wejście RA0 (AN0) ---- */
#include <xc.h>
#define ADC_BITY            10
#define ADC_U_REF_MV        5000U       /* odniesienie: VDD */
#define ADC_KANAL_WEJSCIE   0
#define ADC_KANAL_WZORZEC   31          /* wewnętrzne źródło FVR, ustawione na 1,024 V */
#define ADC_WZORZEC_MV      1024U

static void adc_init(void)
{
    ANSELAbits.ANSA0 = 1;               /* RA0: pin analogowy */
    TRISAbits.TRISA0 = 1;               /* i wejście */
    VREFCON0 = 0x90;                    /* FVREN, FVRS = 01: źródło wzorcowe 1,024 V */
    ADCON1 = 0x00;                      /* odniesienia: VDD i VSS */
    ADCON2 = 0xBD;                      /* ADFM = 1 (do prawej), ACQT = 111 (20 T_AD),
                                           ADCS = 101 (F_osc / 16: T_AD = 1 us przy 16 MHz) */
    ADCON0 = 0x01;                      /* ADON: włącz przetwornik */
}

static uint16_t adc_czytaj(uint8_t kanal)
{
    ADCON0 = (uint8_t)(((kanal & 0x1FU) << 2) | 0x01U);     /* CHS = kanał, ADON */
    ADCON0bits.GO = 1;                  /* start: najpierw czas akwizycji, potem przetwarzanie */
    ADC_CZEKAJ_DOPOKI(ADCON0bits.GO);   /* sprzęt zeruje GO po zakończeniu */
    if (adc_blad_czasu) {
        adc_blad_czasu = 0;             /* następny pomiar zaczyna od nowa */
        return ADC_BLAD;
    }
    return (uint16_t)(((uint16_t)ADRESH << 8) | ADRESL);
}

#else                                   /* ---- Blue Pill: ADC1, 12 bitów, wejście PB0 (kanał 8) ---- */
#include "stm32f1xx.h"
#define ADC_BITY            12
#define ADC_U_REF_MV        3300U       /* odniesienie: VDDA */
#define ADC_KANAL_WEJSCIE   8
#define ADC_KANAL_WZORZEC   17          /* wewnętrzne źródło VREFINT, typowo 1,20 V */
#define ADC_WZORZEC_MV      1200U
#define ADC_KANAL_TEMPERATURA 16
#define ADC_SMP_WEJSCIE     3U          /* 28,5 okresu zegara ADC */
#define ADC_SMP_WEWN        6U          /* 71,5 okresu: 17,9 us przy 4 MHz (zalecane 17,1 us) */

static void adc_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_ADC1EN;
    RCC->CFGR &= ~RCC_CFGR_ADCPRE;      /* zegar ADC = PCLK2 / 2 = 4 MHz (najwyżej 14 MHz) */
    GPIOB->CRL &= ~0x0000000FU;         /* PB0: wejście analogowe (CNF = 00, MODE = 00) */
    ADC1->SMPR2 = ADC_SMP_WEJSCIE << (3 * 8);                           /* kanał 8 */
    ADC1->SMPR1 = (ADC_SMP_WEWN << (3 * 6)) | (ADC_SMP_WEWN << (3 * 7)); /* kanały 16 i 17 */
    ADC1->SQR1 = 0;                     /* L = 0: sekwencja z jednego pomiaru */
    /* włącz przetwornik i źródła wewnętrzne; wyzwalanie programowe: EXTSEL = 111, EXTTRIG */
    ADC1->CR2 = ADC_CR2_ADON | ADC_CR2_TSVREFE | ADC_CR2_EXTSEL | ADC_CR2_EXTTRIG;
    czekaj_ms(1);                       /* czas ustalenia po włączeniu */
    ADC1->CR2 |= ADC_CR2_RSTCAL;        /* kalibracja: najpierw wyzeruj rejestry kalibracji */
    ADC_CZEKAJ_DOPOKI(ADC1->CR2 & ADC_CR2_RSTCAL);
    ADC1->CR2 |= ADC_CR2_CAL;           /* potem kalibruj; sprzęt zeruje bit po zakończeniu */
    ADC_CZEKAJ_DOPOKI(ADC1->CR2 & ADC_CR2_CAL);
}

static uint16_t adc_czytaj(uint8_t kanal)
{
    ADC1->SQR3 = kanal;                 /* pierwszy (jedyny) pomiar sekwencji: ten kanał */
    ADC1->CR2 |= ADC_CR2_SWSTART;       /* start programowy */
    ADC_CZEKAJ_DOPOKI(!(ADC1->SR & ADC_SR_EOC));
    if (adc_blad_czasu) {
        adc_blad_czasu = 0;             /* następny pomiar zaczyna od nowa */
        return ADC_BLAD;
    }
    return (uint16_t)ADC1->DR;          /* odczyt DR kasuje flagę EOC */
}
#endif

/* Seria: suma 2^k pomiarów jednego kanału. Błąd choćby jednego pomiaru unieważnia serię. */
static inline uint32_t adc_suma(uint8_t kanal, uint8_t k)
{
    uint32_t suma = 0;
    uint16_t i, kod;

    for (i = 0; i < (uint16_t)(1U << k); i++) {
        kod = adc_czytaj(kanal);
        if (kod == ADC_BLAD) {
            return 0xFFFFFFFFUL;
        }
        suma += kod;
    }
    return suma;
}

/* Średnia z 2^k pomiarów, z zaokrągleniem (-> 44.2); ADC_BLAD, gdy seria się nie udała */
static inline uint16_t adc_srednia(uint8_t kanal, uint8_t k)
{
    uint32_t suma = adc_suma(kanal, k);

    if (suma == 0xFFFFFFFFUL) {
        return ADC_BLAD;
    }
    return (uint16_t)((suma + (1UL << (k - 1))) >> k);
}

#endif
