/* Rozdział 42: sprzętowy moduł CRC w STM32F103 i to samo CRC policzone programowo. Blue Pill.
   Moduł liczy zawsze CRC-32 o wielomianie 0x04C11DB7, po 32 bity na jeden zapis do rejestru DR. */
#include <stdint.h>
#include "stm32f1xx.h"
#include "start.h"
#include "crc.h"

/* CRC bloku słów 32-bitowych. */
static uint32_t crc_sprzetowe(const uint32_t *slowa, uint16_t n)
{
    CRC->CR = CRC_CR_RESET;             /* rejestr wraca do wartości początkowej 0xFFFFFFFF */
    while (n--) {
        CRC->DR = *slowa++;             /* zapis: dołącz słowo; trwa 4 takty zegara AHB */
    }
    return CRC->DR;                     /* odczyt: dotychczasowa reszta */
}

/* Standardowe CRC-32 (Ethernet, ZIP) z tego samego modułu: odwróć bity każdego słowa,
   a na końcu odwróć bity wyniku i go zaneguj. Długość musi być wielokrotnością 4 bajtów. */
static uint32_t crc32_sprzetowe(const uint32_t *slowa, uint16_t n)
{
    CRC->CR = CRC_CR_RESET;
    while (n--) {
        CRC->DR = __RBIT(*slowa++);     /* instrukcja rbit rdzenia Cortex-M3 */
    }
    return ~__RBIT(CRC->DR);
}

static void hex8(uint32_t x)
{
    static const char znaki[] = "0123456789ABCDEF";
    uint8_t i;

    for (i = 8; i-- > 0; ) {
        wyslij_znak(znaki[(x >> (4U * i)) & 0x0FU]);
    }
}

int main(void)
{
    static const uint32_t slowa[2] = { 0x31323334UL, 0x35363738UL };
    static const uint8_t bajty[8] __attribute__((aligned(4))) = "12345678";
    uint32_t programowe;

    start_init();
    RCC->AHBENR |= RCC_AHBENR_CRCEN;    /* zegar modułu CRC */

    wyslij_tekst("sprzetowe:  0x");
    hex8(crc_sprzetowe(slowa, 2));
    programowe = crc32_stm32_krok(0xFFFFFFFFUL, slowa[0]);
    programowe = crc32_stm32_krok(programowe, slowa[1]);
    wyslij_tekst("\r\nprogramowe: 0x");
    hex8(programowe);

    wyslij_tekst("\r\nCRC-32 bajtow 12345678, sprzetowo:  0x");
    hex8(crc32_sprzetowe((const uint32_t *)(const void *)bajty, 2));
    wyslij_tekst("\r\nCRC-32 bajtow 12345678, programowo: 0x");
    hex8(crc32_bit(bajty, 8));
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
