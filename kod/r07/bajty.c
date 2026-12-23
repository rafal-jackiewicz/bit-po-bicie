/* Rozdział 7: liczby wielobajtowe.
   1. W jakiej kolejności kompilator układa bajty liczby 32-bitowej.
   2. Dodawanie dwóch liczb 32-bitowych bajt po bajcie, z przeniesieniem.
   3. Mnożenie 16 x 16 złożone z czterech mnożeń 8 x 8. */
#include "start.h"

static void wyslij_hex(uint8_t b)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_znak(cyfry[b >> 4]);
    wyslij_znak(cyfry[b & 0x0F]);
}

static void wyslij_hex32(uint32_t x)
{
    wyslij_hex((uint8_t)(x >> 24));
    wyslij_hex((uint8_t)(x >> 16));
    wyslij_hex((uint8_t)(x >> 8));
    wyslij_hex((uint8_t)x);
}

/* Mnożenie 16 x 16 -> 32 z czterech iloczynów cząstkowych 8 x 8 -> 16. */
static uint32_t mnoz16(uint16_t a, uint16_t b)
{
    uint8_t a1 = (uint8_t)(a >> 8), a0 = (uint8_t)a;
    uint8_t b1 = (uint8_t)(b >> 8), b0 = (uint8_t)b;
    uint16_t p00 = (uint16_t)a0 * b0;               /* waga 1 */
    uint16_t p01 = (uint16_t)a0 * b1;               /* waga 256 */
    uint16_t p10 = (uint16_t)a1 * b0;               /* waga 256 */
    uint16_t p11 = (uint16_t)a1 * b1;               /* waga 65536 */

return (uint32_t)p00 + ((uint32_t)p01 << 8) + ((uint32_t)p10 << 8) + ((uint32_t)p11 << 16);
}

int main(void)
{
    static const uint8_t a[4] = { 0xFF, 0xA5, 0xF0, 0x12 };    /* 0x12F0A5FF, od najmłodszego */
    static const uint8_t b[4] = { 0x01, 0x5A, 0x0F, 0x01 };    /* 0x010F5A01 */
    uint32_t liczba = 0x12345678;
    const uint8_t *bajt = (const uint8_t *)&liczba;
    uint8_t i, c;
    uint16_t s;

    start_init();

    while (1) {
        wyslij_tekst("kolejnosc bajtow w pamieci:");
        for (i = 0; i < 4; i++) {
            wyslij_znak(' ');
            wyslij_hex(bajt[i]);
        }
        wyslij_tekst("\r\n");

        c = 0;                                      /* przeniesienie do najmłodszego bajtu */
        for (i = 0; i < 4; i++) {
            s = (uint16_t)a[i] + b[i] + c;          /* dwa bajty i przeniesienie: najwyżej 511 */
            wyslij_tekst("bajt ");
            wyslij_znak((char)('0' + i));
            wyslij_tekst(": ");
            wyslij_hex(a[i]);
            wyslij_tekst(" + ");
            wyslij_hex(b[i]);
            wyslij_tekst(" + ");
            wyslij_znak((char)('0' + c));
            wyslij_tekst(" = ");
            wyslij_hex((uint8_t)s);                 /* młodszy bajt sumy zostaje na tej pozycji */
            c = (uint8_t)(s >> 8);                  /* starszy bajt sumy to przeniesienie */
            wyslij_tekst(", C = ");
            wyslij_znak((char)('0' + c));
            wyslij_tekst("\r\n");
            pokaz_bajt((uint8_t)s);
            czekaj_ms(1500);
        }
        wyslij_tekst("kompilator:  ");
        wyslij_hex32(0x12F0A5FFUL + 0x010F5A01UL);
        wyslij_tekst("\r\n");

        wyslij_tekst("1234 * 5678: ");
        wyslij_hex32(mnoz16(1234, 5678));
        wyslij_tekst(" i ");
        wyslij_hex32((uint32_t)1234 * 5678);
        wyslij_tekst("\r\n\r\n");
        czekaj_ms(1500);
    }
}
