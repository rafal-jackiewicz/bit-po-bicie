/* Rozdział 23: rdzeń AVR od środka. Program tylko dla ATmega328P (avr-gcc).
   Pokazuje flagi rejestru SREG po dodawaniu, rejestry robocze jako komórki pamięci, trzy zakresy
   adresów rejestrów i koszt dostępu do nich, rejestr 16-bitowy, mnożenie sprzętowe i fuse bity.
   Czas mierzy Timer 1 taktowany zegarem procesora: jedno zliczenie to jeden takt. */
#include <avr/io.h>
#include <avr/boot.h>
#include "start.h"
#include "fuse.h"

/* --- 23.1: flagi po dodawaniu -------------------------------------------------------------------
   W C nie ma dostępu do flag, więc dodajemy w asemblerze i zwracamy rejestr SREG.
   avr-gcc przekazuje pierwszy parametr 8-bitowy w r24, drugi w r22, a wynik zwraca w r24. */
uint8_t sreg_po_dodaniu(uint8_t a, uint8_t b);
__asm__(".global sreg_po_dodaniu    \n"
        "sreg_po_dodaniu:           \n"
        "    add  r24, r22          \n"
        "    in   r24, 0x3F         \n"       /* SREG ma adres I/O 0x3F */
        "    ret                    \n");

/* --- 23.1: rejestr roboczy jako komórka pamięci -------------------------------------------------
   Rejestr r26 ma w przestrzeni danych adres 0x001A. Wpisujemy do niego wartość instrukcją mov,
   a odczytujemy instrukcją lds, czyli tak, jak czyta się zwykłą zmienną. */
uint8_t r26_jako_komorka(uint8_t x);
__asm__(".global r26_jako_komorka   \n"
        "r26_jako_komorka:          \n"
        "    mov  r26, r24          \n"
        "    lds  r24, 0x001A       \n"
        "    ret                    \n");

/* --- pomiar czasu: Timer 1 bez preskalera -------------------------------------------------------- */
#define START()     (TCNT1 = 0)
#define STOP()      (TCNT1)

volatile uint8_t  a8 = 200, b8 = 7;
volatile uint16_t a16 = 20000, b16 = 7;
volatile uint32_t a32 = 2000000000UL, b32 = 7;
volatile uint8_t  w8;
volatile uint16_t w16;
volatile uint32_t w32;
volatile uint8_t  fa = 0x40, fb = 0x40;       /* 0,5 i 0,5 w formacie Q0.7 bez znaku: 0x40 / 128 */
volatile uint8_t  zmienna;

static void liczba(const char *przed, uint16_t x)
{
    char cyfry[5];
    uint8_t n = 0;
    wyslij_tekst(przed);
    do {
        cyfry[n++] = (char)('0' + x % 10U);
        x /= 10U;
    } while (x != 0);
    while (n > 0) {
        wyslij_znak(cyfry[--n]);
    }
}

static void hex8(const char *przed, uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_tekst(przed);
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

static void hex16(const char *przed, uint16_t x)
{
    hex8(przed, (uint8_t)(x >> 8));
    hex8("", (uint8_t)x);
}

static void flagi(uint8_t a, uint8_t b)
{
    uint8_t sreg = sreg_po_dodaniu(a, b);
    hex8("0x", a);
    hex8(" + 0x", b);
    hex8(" = 0x", (uint8_t)(a + b));
    liczba(":  H=", (sreg >> 5) & 1);
    liczba(" S=", (sreg >> 4) & 1);
    liczba(" V=", (sreg >> 3) & 1);
    liczba(" N=", (sreg >> 2) & 1);
    liczba(" Z=", (sreg >> 1) & 1);
    liczba(" C=", sreg & 1);
    wyslij_tekst("\r\n");
}

int main(void)
{
    uint16_t puste, t;

    start_init();

    wyslij_tekst("flagi SREG po dodawaniu\r\n");
    flagi(0x12, 0x34);
    flagi(0x7F, 0x01);
    flagi(0xFF, 0x01);
    flagi(0x80, 0x80);

    wyslij_tekst("rejestr roboczy jako komorka pamieci\r\n");
    hex8("r26 := 0xAB, komorka 0x001A = 0x", r26_jako_komorka(0xAB));
    wyslij_tekst("\r\n");

    wyslij_tekst("adresy w przestrzeni danych\r\n");
    hex16("GPIOR0 0x", (uint16_t)&GPIOR0);
    hex16(", PORTB 0x", (uint16_t)&PORTB);
    hex16(", GPIOR1 0x", (uint16_t)&GPIOR1);
    hex16(", TWAR 0x", (uint16_t)&TWAR);
    hex16("\r\nzmienna 0x", (uint16_t)&zmienna);
    hex16(", wskaznik stosu 0x", SP);
    hex16(", koniec RAM 0x", RAMEND);
    wyslij_tekst("\r\n");

    wyslij_tekst("czas w taktach zegara\r\n");
    TCCR1A = 0;
    TCCR1B = 1;                                 /* Timer 1: zegar procesora bez podziału */
    START(); puste = STOP();
    START(); GPIOR0 |= 0x02;        t = STOP(); liczba("GPIOR0 |= 0x02: ", t - puste);
    START(); GPIOR1 |= 0x02;        t = STOP(); liczba("\r\nGPIOR1 |= 0x02: ", t - puste);
    START(); TWAR |= 0x02;          t = STOP(); liczba("\r\nTWAR |= 0x02: ", t - puste);
    START(); w16 = a8 * b8;         t = STOP(); liczba("\r\n8 x 8 bitow: ", t - puste);
    START(); w8 = a8 / b8;          t = STOP(); liczba("\r\n8 / 8 bitow: ", t - puste);
    START(); w16 = a16 * b16;       t = STOP(); liczba("\r\n16 x 16 bitow: ", t - puste);
    START(); w16 = a16 / b16;       t = STOP(); liczba("\r\n16 / 16 bitow: ", t - puste);
    START(); w32 = a32 * b32;       t = STOP(); liczba("\r\n32 x 32 bity: ", t - puste);
    START(); w32 = a32 / b32;       t = STOP(); liczba("\r\n32 / 32 bity: ", t - puste);
    wyslij_tekst("\r\n");
    TCCR1B = 0;

    wyslij_tekst("rejestr 16-bitowy\r\n");
    OCR1A = 0x1234;
    hex16("OCR1A = 0x", OCR1A);
    hex8(", OCR1AH = 0x", OCR1AH);
    hex8(", OCR1AL = 0x", OCR1AL);
    wyslij_tekst("\r\n");

    wyslij_tekst("mnozenie sprzetowe\r\n");
    w16 = a8 * 100;
    liczba("200 * 100 = ", w16);
    hex16(",  fmul 0x40 * 0x40 = 0x", __builtin_avr_fmul(fa, fb));
    wyslij_tekst("\r\n");

    wyslij_tekst("fuse bity\r\n");
    {
        uint8_t lo = boot_lock_fuse_bits_get(GET_LOW_FUSE_BITS);
        uint8_t hi = boot_lock_fuse_bits_get(GET_HIGH_FUSE_BITS);
        uint8_t ex = boot_lock_fuse_bits_get(GET_EXTENDED_FUSE_BITS);
        hex8("low 0x", lo);
        hex8(", high 0x", hi);
        hex8(", extended 0x", ex);
        liczba("\r\npodzial zegara ", fuse_podzial_zegara(lo));
        liczba(", bootloader ", fuse_bootloader_B(hi));
        liczba(" B, start od bootloadera: ", fuse_start_od_bootloadera(hi));
        wyslij_tekst("\r\n");
    }

    for (;;) {
        pokaz_bajt(0x0F);
        czekaj_ms(500);
        pokaz_bajt(0x00);
        czekaj_ms(500);
    }
}
