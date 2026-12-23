/* Rozdział 28.8 i 28.9: konfiguracja pinu STM32 jako zapis pola bitowego (-> 13.4).
   F103: pole 4-bitowe w CRL albo CRH.  F411 i nowsze serie: pola w MODER, OTYPER, PUPDR, AFR. */
#ifndef GPIO_STM32_H
#define GPIO_STM32_H
#include <stdint.h>

/* --- STM32F103: wartości pola CNF[1:0] MODE[1:0] ------------------------------------------ */
#define F1_WEJSCIE_ANALOGOWE    0x0     /* 00 00 */
#define F1_WEJSCIE_PLYWAJACE    0x4     /* 01 00: stan po resecie */
#define F1_WEJSCIE_REZYSTOR     0x8     /* 10 00: podciąganie albo ściąganie, wybiera bit ODR */
#define F1_WYJSCIE_PP           0x2     /* 00 10: wyjście przeciwsobne, 2 MHz */
#define F1_WYJSCIE_OD           0x6     /* 01 10: otwarty dren, 2 MHz */
#define F1_FUNKCJA_PP           0xA     /* 10 10: wyjście peryferium, przeciwsobne, 2 MHz */
#define F1_FUNKCJA_OD           0xE     /* 11 10: wyjście peryferium, otwarty dren, 2 MHz */

/* Pole pinu n leży w CRL (n = 0–7) albo w CRH (n = 8–15), na pozycji 4 * (n mod 8). */
static void f1_pin_tryb(GPIO_TypeDef *port, uint8_t n, uint8_t pole)
{
    volatile uint32_t *rejestr = (n < 8) ? &port->CRL : &port->CRH;
    uint8_t pozycja = (uint8_t)(4 * (n & 7));

    *rejestr = (*rejestr & ~(0xFUL << pozycja)) | ((uint32_t)pole << pozycja);
}

/* --- STM32F411 i nowsze serie: rejestry portu w kolejności z dokumentacji ------------------ */
typedef struct {
    volatile uint32_t MODER;        /* 2 bity na pin: wejście, wyjście, funkcja, analog */
    volatile uint32_t OTYPER;       /* 1 bit na pin: 0 przeciwsobne, 1 otwarty dren */
    volatile uint32_t OSPEEDR;      /* 2 bity na pin: szybkość zboczy */
    volatile uint32_t PUPDR;        /* 2 bity na pin: 00 nic, 01 podciąganie, 10 ściąganie */
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t LCKR;
    volatile uint32_t AFR[2];       /* 4 bity na pin: numer funkcji; AFR[0] piny 0–7, AFR[1] 8–15 */
} gpio_f4_t;

#define F4_WEJSCIE      0
#define F4_WYJSCIE      1
#define F4_FUNKCJA      2
#define F4_ANALOG       3
#define F4_BEZ_REZYSTORA    0
#define F4_PODCIAGANIE      1
#define F4_SCIAGANIE        2

static void f4_pin_tryb(gpio_f4_t *port, uint8_t n, uint8_t tryb, uint8_t otwarty_dren,
                        uint8_t rezystor)
{
    uint8_t pozycja = (uint8_t)(2 * n);

    port->OTYPER = (port->OTYPER & ~(1UL << n)) | ((uint32_t)otwarty_dren << n);
    port->PUPDR = (port->PUPDR & ~(3UL << pozycja)) | ((uint32_t)rezystor << pozycja);
    port->MODER = (port->MODER & ~(3UL << pozycja)) | ((uint32_t)tryb << pozycja);
}

static void f4_pin_funkcja(gpio_f4_t *port, uint8_t n, uint8_t numer)
{
    uint8_t pozycja = (uint8_t)(4 * (n & 7));

    port->AFR[n >> 3] = (port->AFR[n >> 3] & ~(0xFUL << pozycja)) | ((uint32_t)numer << pozycja);
}

#endif
