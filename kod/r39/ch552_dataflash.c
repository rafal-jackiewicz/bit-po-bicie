/* Rozdział 39.7: pamięć DataFlash układu CH552 – 128 bajtów, zapis i odczyt po jednym bajcie.
   Tylko kompilacja. */
#include <stdint.h>
#include "ch552.h"

/* Komórki leżą pod parzystymi adresami 0xC000, 0xC002, ...: numer bajtu mnożymy przez 2 */
static uint8_t df_czytaj(uint8_t numer)
{
    ROM_ADDR_H = 0xC0;
    ROM_ADDR_L = (uint8_t)(numer << 1);
    ROM_CTRL = 0x8E;                    /* polecenie odczytu; program staje na czas operacji */
    return ROM_DATA_L;
}

static uint8_t df_pisz(uint8_t numer, uint8_t bajt)
{
    uint8_t stan;

    SAFE_MOD = 0x55;                    /* tryb bezpieczny */
    SAFE_MOD = 0xAA;
    GLOBAL_CFG |= bDATA_WE;             /* zezwól na zapis DataFlash */
    ROM_ADDR_H = 0xC0;
    ROM_ADDR_L = (uint8_t)(numer << 1);
    ROM_DATA_L = bajt;
    ROM_CTRL = 0x9A;                    /* polecenie zapisu */
    stan = ROM_STATUS;
    SAFE_MOD = 0x55;
    SAFE_MOD = 0xAA;
    GLOBAL_CFG &= ~bDATA_WE;            /* zablokuj z powrotem */
    SAFE_MOD = 0x00;
    return (stan & bROM_CMD_ERR) || !(stan & bROM_ADDR_OK);    /* 0: zapis przyjęty */
}

static volatile uint8_t wynik;

void main(void)
{
    uint8_t licznik = df_czytaj(0);

    wynik = df_pisz(0, (uint8_t)(licznik + 1U));
    while (1) {
    }
}
