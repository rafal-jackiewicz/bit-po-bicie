/* Rozdział 35.5–35.9: sprzętowe I2C, układ nadrzędny, cztery rodziny.
   Program może przed dołączeniem pliku zdefiniować I2C_F_SCL (domyślnie 100 kHz).
   STC8H, ATmega i PIC18 dostarczają pięć operacji podstawowych, z których plik
   i2c_wymiana.h składa wymianę. STM32F103 ma własną funkcję i2c_wymiana, bo jego
   sprzęt wymaga innej kolejności czynności przy odbiorze ostatnich bajtów.

                 STC8H8K64U     ATmega328P     PIC18F45K22     Blue Pill
     SCL         P1.5           PC5            RC3             PB6 (I2C1)
     SDA         P1.4           PC4            RC4             PB7
   Linie wymagają zewnętrznych rezystorów podciągających (rozdział 35.4). */
#ifndef I2C_H
#define I2C_H
#include <stdint.h>
#include "zalozenia.h"
#include "nastawy_i2c.h"

#ifndef I2C_F_SCL
#define I2C_F_SCL       100000UL
#endif
#define I2C_LIMIT       20000U          /* ile obiegów pętli czekamy na sprzęt */

static uint8_t i2c_blad_czasu;          /* 1 – któreś oczekiwanie przekroczyło limit */

/* Czekaj, aż warunek przestanie być prawdziwy, ale nie w nieskończoność (-> 25.10) */
#define I2C_CZEKAJ_DOPOKI(warunek)                      \
    do {                                                \
        uint16_t limit_ = I2C_LIMIT;                    \
        while (warunek) {                               \
            if (--limit_ == 0) {                        \
                i2c_blad_czasu = 1;                     \
                break;                                  \
            }                                           \
        }                                               \
    } while (0)

#if defined(__SDCC)     /* ===== STC8H8K64U ==================================================== */
#include "stc8h.h"

#define F_CLK           24000000UL
#define I2C_MSSPEED     MSSPEED_Z(F_CLK, I2C_F_SCL)     /* f_SCL = f_clk / 2 / (2 * MSSPEED + 4) */
ZALOZENIE(I2C_MSSPEED <= 63UL, nastawa_i2c);

static void i2c_init(void)
{
    P_SW2 |= EAXFR;                     /* rejestry I2C leżą w obszarze rozszerzonym */
    P1M1 |= 0x30;                       /* P1.4, P1.5: wyjścia z otwartym drenem */
    P1M0 |= 0x30;
    I2CCFG = (uint8_t)(0xC0U | I2C_MSSPEED);    /* ENI2C, MSSL: układ nadrzędny */
    I2CMSST = 0x00;
}

static void i2c_polecenie(uint8_t polecenie)   /* wykonaj jedno polecenie sterownika */
{
    I2CMSCR = polecenie;
    I2C_CZEKAJ_DOPOKI(!(I2CMSST & 0x40));       /* MSIF: polecenie wykonane */
    I2CMSST &= ~0x40;
}

static void i2c_start(void)
{
    i2c_polecenie(0x01);                /* START; w trakcie wymiany: powtórzony START */
}
#define i2c_restart()   i2c_start()

static uint8_t i2c_wyslij(uint8_t bajt)
{
    I2CTXD = bajt;
    i2c_polecenie(0x02);                /* wyślij bajt */
    i2c_polecenie(0x03);                /* odbierz bit potwierdzenia do MSACKI */
    return (uint8_t)((I2CMSST & 0x02) != 0);
}

static uint8_t i2c_odbierz(uint8_t ack)
{
    uint8_t bajt;

    i2c_polecenie(0x04);                /* odbierz bajt */
    bajt = I2CRXD;
    I2CMSST = ack ? 0x00 : 0x01;        /* MSACKO: bit potwierdzenia do wysłania */
    i2c_polecenie(0x05);
    return bajt;
}

static void i2c_stop(void)
{
    i2c_polecenie(0x06);
}

#elif defined(__AVR__)  /* ===== ATmega328P: TWI ================================================ */
#include <avr/io.h>

#define F_CLK           16000000UL
#define I2C_TWBR        TWBR_Z(F_CLK, I2C_F_SCL)        /* f_SCL = f_clk / (16 + 2 * TWBR) */
ZALOZENIE(I2C_TWBR >= 10UL && I2C_TWBR <= 255UL, nastawa_i2c);

#define TW_STAN         (TWSR & 0xF8)   /* pięć bitów kodu stanu; trzy młodsze to preskaler */

static void i2c_init(void)
{
    TWSR = 0x00;                        /* preskaler 1 */
    TWBR = (uint8_t)I2C_TWBR;
    TWCR = (1 << TWEN);
}

static void i2c_start(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTA) | (1 << TWEN);   /* wpisanie 1 do TWINT uruchamia sprzęt */
    I2C_CZEKAJ_DOPOKI(!(TWCR & (1 << TWINT)));
}
#define i2c_restart()   i2c_start()

static uint8_t i2c_wyslij(uint8_t bajt)
{
    uint8_t stan;

    TWDR = bajt;
    TWCR = (1 << TWINT) | (1 << TWEN);
    I2C_CZEKAJ_DOPOKI(!(TWCR & (1 << TWINT)));
    stan = TW_STAN;
    /* 0x20, 0x48: adres bez ACK; 0x30: dane bez ACK; 0x38: przegrany arbitraż; 0x00: błąd */
    return (uint8_t)(stan == 0x20 || stan == 0x48 || stan == 0x30 ||
                     stan == 0x38 || stan == 0x00);
}

static uint8_t i2c_odbierz(uint8_t ack)
{
    TWCR = (uint8_t)((1 << TWINT) | (1 << TWEN) | (ack ? (1 << TWEA) : 0));
    I2C_CZEKAJ_DOPOKI(!(TWCR & (1 << TWINT)));
    return TWDR;
}

static void i2c_stop(void)
{
    TWCR = (1 << TWINT) | (1 << TWSTO) | (1 << TWEN);
    I2C_CZEKAJ_DOPOKI(TWCR & (1 << TWSTO));             /* sprzęt sam zeruje TWSTO */
}

#elif defined(__XC8)    /* ===== PIC18F45K22: MSSP1 ============================================ */
#include <xc.h>

#define F_OSC           16000000UL
#define I2C_SSPADD      SSPADD_Z(F_OSC, I2C_F_SCL)      /* f_SCL = F_osc / (4 * (SSPADD + 1)) */
ZALOZENIE(I2C_SSPADD >= 3UL && I2C_SSPADD <= 255UL, nastawa_i2c);

static void i2c_init(void)
{
    ANSELC &= ~0x18;                    /* RC3, RC4: piny cyfrowe */
    TRISC |= 0x18;                      /* oba jako wejścia: liniami steruje moduł MSSP */
    SSP1ADD = (uint8_t)I2C_SSPADD;
    SSP1STAT = 0x80;                    /* SMP = 1: bez ograniczania stromości (100 kHz) */
    SSP1CON2 = 0x00;
    SSP1CON1 = 0x28;                    /* SSPEN; SSPM = 1000: I2C, układ nadrzędny */
}

static void i2c_start(void)
{
    SSP1CON2bits.SEN = 1;
    I2C_CZEKAJ_DOPOKI(SSP1CON2bits.SEN);        /* sprzęt zeruje bit po wykonaniu */
}

static void i2c_restart(void)
{
    SSP1CON2bits.RSEN = 1;
    I2C_CZEKAJ_DOPOKI(SSP1CON2bits.RSEN);
}

static uint8_t i2c_wyslij(uint8_t bajt)
{
    SSP1BUF = bajt;
    I2C_CZEKAJ_DOPOKI(SSP1STATbits.R_NOT_W);    /* w trybie nadrzędnym: trwa nadawanie */
    return SSP1CON2bits.ACKSTAT;                /* 0 – układ potwierdził */
}

static uint8_t i2c_odbierz(uint8_t ack)
{
    uint8_t bajt;

    SSP1CON2bits.RCEN = 1;
    I2C_CZEKAJ_DOPOKI(SSP1CON2bits.RCEN);
    bajt = SSP1BUF;
    SSP1CON2bits.ACKDT = ack ? 0 : 1;           /* bit potwierdzenia do wysłania */
    SSP1CON2bits.ACKEN = 1;
    I2C_CZEKAJ_DOPOKI(SSP1CON2bits.ACKEN);
    return bajt;
}

static void i2c_stop(void)
{
    SSP1CON2bits.PEN = 1;
    I2C_CZEKAJ_DOPOKI(SSP1CON2bits.PEN);
}

#else                   /* ===== Blue Pill: I2C1 =============================================== */
#include "stm32f103xb.h"
#define I2C_WLASNA_WYMIANA

#define F_PCLK1_MHZ     8UL
/* f_SCL = f_PCLK1 / (2 * CCR) */
#define I2C_CCR         CCR_STD_Z(F_PCLK1_MHZ * 1000000UL, I2C_F_SCL)
ZALOZENIE(I2C_F_SCL <= 100000UL, tylko_tryb_standardowy);
ZALOZENIE(I2C_CCR >= 4UL && I2C_CCR <= 4095UL, nastawa_i2c);

static void i2c_init(void)
{
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN;
    RCC->APB1ENR |= RCC_APB1ENR_I2C1EN;
    /* PB6, PB7: wyjścia funkcji alternatywnej z otwartym drenem */
    GPIOB->CRL = (GPIOB->CRL & 0x00FFFFFFU) | 0xEE000000U;
    I2C1->CR1 = I2C_CR1_SWRST;          /* zerowanie modułu */
    I2C1->CR1 = 0;
    I2C1->CR2 = F_PCLK1_MHZ;            /* pole FREQ: zegar magistrali w megahercach */
    I2C1->CCR = I2C_CCR;
    I2C1->TRISE = TRISE_Z(F_PCLK1_MHZ, 1000UL);
    I2C1->CR1 = I2C_CR1_PE;
}

/* Czekaj na flagę w SR1. Zwraca 0, gdy się pojawiła; 1 przy braku potwierdzenia lub limicie. */
static uint8_t i2c_czekaj_na(uint32_t flaga)
{
    uint16_t limit = I2C_LIMIT;

    while (!(I2C1->SR1 & flaga)) {
        if (I2C1->SR1 & I2C_SR1_AF) {   /* AF: nie było potwierdzenia */
            return 1;
        }
        if (--limit == 0) {
            i2c_blad_czasu = 1;
            return 1;
        }
    }
    return 0;
}

/* START i bajt adresowy. Po powrocie z 0 flaga ADDR jest ustawiona i czeka na skasowanie. */
static uint8_t i2c_adresuj(uint8_t bajt_adresowy)
{
    I2C1->CR1 |= I2C_CR1_START;
    if (i2c_czekaj_na(I2C_SR1_SB)) {    /* SB: START wysłany */
        return 1;
    }
    I2C1->DR = bajt_adresowy;           /* odczyt SR1 i zapis DR kasują SB */
    return i2c_czekaj_na(I2C_SR1_ADDR); /* ADDR: adres potwierdzony */
}

#define I2C_KASUJ_ADDR()    ((void)I2C1->SR1, (void)I2C1->SR2)  /* odczyt SR1, potem SR2 */

#include "i2c_wymiana.h"                /* kody wyników i makra bajtu adresowego */

static uint8_t i2c_wymiana(uint8_t adres, const uint8_t *nad, uint8_t n_nad,
                           uint8_t *odb, uint8_t n_odb)
{
    uint8_t i, wynik = I2C_OK;

    i2c_blad_czasu = 0;
    I2C1->SR1 = 0;                      /* skasuj stare flagi błędów */
    if (n_nad > 0 || n_odb == 0) {      /* --- część nadawcza --- */
        if (i2c_adresuj(I2C_ZAPIS(adres))) {
            wynik = I2C_BRAK_UKLADU;
        } else {
            I2C_KASUJ_ADDR();
            for (i = 0; wynik == I2C_OK && i < n_nad; i++) {
                if (i2c_czekaj_na(I2C_SR1_TXE)) {
                    wynik = I2C_ODMOWA;
                } else {
                    I2C1->DR = nad[i];
                }
            }
            if (wynik == I2C_OK && n_nad > 0 && i2c_czekaj_na(I2C_SR1_BTF)) {
                wynik = I2C_ODMOWA;     /* BTF: ostatni bajt wyszedł cały */
            }
        }
    }
    if (wynik == I2C_OK && n_odb > 0) { /* --- część odbiorcza --- */
        I2C1->CR1 |= I2C_CR1_ACK;
        if (n_odb == 2) {
            I2C1->CR1 |= I2C_CR1_POS;   /* bit ACK dotyczy następnego bajtu, nie bieżącego */
        }
        if (i2c_adresuj(I2C_ODCZYT(adres))) {
            wynik = I2C_BRAK_UKLADU;
        } else if (n_odb == 1) {
            I2C1->CR1 &= ~I2C_CR1_ACK;  /* NACK trzeba zamówić przed skasowaniem ADDR */
            I2C_KASUJ_ADDR();
            I2C1->CR1 |= I2C_CR1_STOP;
            i2c_czekaj_na(I2C_SR1_RXNE);
            odb[0] = (uint8_t)I2C1->DR;
        } else if (n_odb == 2) {
            I2C_KASUJ_ADDR();
            I2C1->CR1 &= ~I2C_CR1_ACK;
            i2c_czekaj_na(I2C_SR1_BTF); /* oba bajty odebrane, zegar wstrzymany */
            I2C1->CR1 |= I2C_CR1_STOP;
            odb[0] = (uint8_t)I2C1->DR;
            odb[1] = (uint8_t)I2C1->DR;
        } else {
            I2C_KASUJ_ADDR();
            for (i = 0; i + 3U < n_odb; i++) {
                i2c_czekaj_na(I2C_SR1_RXNE);
                odb[i] = (uint8_t)I2C1->DR;
            }
            i2c_czekaj_na(I2C_SR1_BTF); /* bajt n-3 w DR, bajt n-2 w rejestrze przesuwnym */
            I2C1->CR1 &= ~I2C_CR1_ACK;
            odb[i++] = (uint8_t)I2C1->DR;
            i2c_czekaj_na(I2C_SR1_BTF); /* bajt n-2 w DR, bajt n-1 w rejestrze przesuwnym */
            I2C1->CR1 |= I2C_CR1_STOP;
            odb[i++] = (uint8_t)I2C1->DR;
            odb[i] = (uint8_t)I2C1->DR;
        }
        if (n_odb > 0 && wynik == I2C_OK) {
            I2C1->CR1 &= ~I2C_CR1_POS;
        } else {
            I2C1->CR1 |= I2C_CR1_STOP;
        }
    } else {
        I2C1->CR1 |= I2C_CR1_STOP;      /* sam zapis albo błąd: zwolnij magistralę */
    }
    I2C_CZEKAJ_DOPOKI(I2C1->CR1 & I2C_CR1_STOP);        /* sprzęt zeruje bit po wysłaniu STOP */
    I2C1->CR1 &= ~I2C_CR1_POS;
    if (i2c_blad_czasu) {
        wynik = I2C_CZAS;
    }
    return wynik;
}

#endif

#include "i2c_wymiana.h"
#endif
