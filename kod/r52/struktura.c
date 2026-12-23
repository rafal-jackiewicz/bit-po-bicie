/* Rozdział 52.2: dlaczego ramki nie wysyła się, kopiując strukturę. Program wypisuje rozmiar
   struktury, położenie jej pól i jej bajty, a obok te same dane spakowane funkcjami z pola.h.
   Wynik zależy od procesora i kompilatora – i o to tu chodzi. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "start.h"
#include "liczby.h"
#include "pola.h"

typedef struct {
    uint8_t stan;
    uint32_t cisnienie;
    int16_t temperatura;
} rekord_t;

int main(void)
{
    static rekord_t r;
    uint8_t b[sizeof(rekord_t)];

    start_init();
    memset(&r, 0xEE, sizeof r);         /* widać, których bajtów nie zapisują pola */
    r.stan = 0x07U;
    r.cisnienie = 100653UL;             /* 0x0001892D */
    r.temperatura = 2508;               /* 0x09CC */
    memcpy(b, &r, sizeof r);
    wyslij_tekst("rozmiar ");
    wyslij_liczbe(sizeof(rekord_t), 0);
    wyslij_tekst(", pola od bajtu ");
    wyslij_liczbe(offsetof(rekord_t, stan), 0);
    wyslij_tekst(", ");
    wyslij_liczbe(offsetof(rekord_t, cisnienie), 0);
    wyslij_tekst(", ");
    wyslij_liczbe(offsetof(rekord_t, temperatura), 0);
    wyslij_tekst("\r\nstruktura:");
    wyslij_bajty(b, (uint8_t)sizeof r);
    b[0] = r.stan;
    wstaw24_le(&b[1], r.cisnienie);
    wstaw16_le(&b[4], (uint16_t)r.temperatura);
    wyslij_tekst("\r\npola.h   :");
    wyslij_bajty(b, 6);
    wyslij_tekst("\r\nkoniec\r\n");
    while (1) {
    }
}
