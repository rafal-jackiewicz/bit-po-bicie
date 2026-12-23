/* Rozdział 22: rdzeń 8051 od środka. Program tylko dla 8051 (SDCC), układ STC8H8K64U.
   Pokazuje flagi rejestru PSW po dodawaniu, banki rejestrów, obszar adresowany bitowo,
   sprzętowe mnożenie i dzielenie, czas wykonania mierzony Timerem 0 oraz rejestr rozszerzony. */
#include "stc8h.h"
#include "start.h"

/* --- 22.1: flagi po dodawaniu -------------------------------------------------------------------
   W C nie ma dostępu do flag, więc dodajemy w asemblerze i zwracamy rejestr PSW.
   SDCC w modelu małym przekazuje pierwszy parametr w DPL, drugi w zmiennej o nazwie z _PARM_2. */
static uint8_t psw_po_dodaniu(uint8_t a, uint8_t b) __naked
{
    a; b;
    __asm
        mov     a, dpl
        add     a, _psw_po_dodaniu_PARM_2
        mov     dpl, psw
        ret
    __endasm;
}

/* --- 22.1: banki rejestrów ----------------------------------------------------------------------
   Rejestr R0 to komórka pamięci: 0x00 w banku 0, 0x08 w banku 1. Funkcja wybiera bank 1,
   wpisuje wartość do R0 i odczytuje ją zwykłym adresem. Starą zawartość komórki zachowuje,
   bo SDCC trzyma w nieużywanych bankach zmienne programu.
   Bank wybieramy zapisem całego PSW: symulator ucsim 0.6 nie zauważa zmiany banku instrukcją
   setb rs0, choć prawdziwy układ przyjmuje obie formy. */
static uint8_t r0_jako_komorka(uint8_t x) __naked
{
    x;
    __asm
        mov     psw, #0x08      ; RS1:RS0 = 01, bank 1
        mov     a, r0           ; zachowaj starą zawartość
        mov     r0, dpl         ; R0 := x
        mov     dpl, 0x08       ; odczyt komórki 0x08 adresem bezpośrednim
        mov     r0, a           ; przywróć
        mov     psw, #0x00      ; bank 0
        ret
    __endasm;
}

/* --- 22.3: zmienne jednobitowe ------------------------------------------------------------------ */
__bit gotowe;
__bit blad;
__bit tryb;

/* --- 22.5: pusta pętla o znanej liczbie obiegów ------------------------------------------------- */
static void petla_250(void) __naked
{
    __asm
        mov     r7, #250
    00001$:
        djnz    r7, 00001$
        ret
    __endasm;
}

/* --- pomiar czasu Timerem 0: tryb 1 (16 bitów), zegar podzielony przez 12 ---------------------- */
#define START()     do { TR0 = 0; TH0 = 0; TL0 = 0; TR0 = 1; } while (0)
#define STOP()      (TR0 = 0, ((uint16_t)TH0 << 8) | TL0)

volatile uint8_t  a8 = 200, b8 = 7;
volatile uint16_t a16 = 20000, b16 = 7;
volatile uint32_t a32 = 2000000000UL, b32 = 7;
volatile uint8_t  w8;
volatile uint16_t w16;
volatile uint32_t w32;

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

static void flagi(uint8_t a, uint8_t b)
{
    uint8_t psw = psw_po_dodaniu(a, b);
    hex8("0x", a);
    hex8(" + 0x", b);
    hex8(" = 0x", (uint8_t)(a + b));
    liczba(":  CY=", (psw >> 7) & 1);
    liczba(" AC=", (psw >> 6) & 1);
    liczba(" OV=", (psw >> 2) & 1);
    liczba(" P=", psw & 1);
    wyslij_tekst("\r\n");
}

void main(void)
{
    uint16_t puste, t;

    start_init();

    wyslij_tekst("flagi PSW po dodawaniu\r\n");
    flagi(0x12, 0x34);
    flagi(0x7F, 0x01);
    flagi(0xFF, 0x01);
    flagi(0x80, 0x80);

    wyslij_tekst("banki rejestrow\r\n");
    hex8("R0 w banku 1 := 0xAB, komorka 0x08 = 0x", r0_jako_komorka(0xAB));
    wyslij_tekst("\r\n");

    wyslij_tekst("obszar bitowy\r\n");
    gotowe = 1;
    blad = 0;
    tryb = 1;
    hex8("komorka 0x20 po ustawieniu bitow 0 i 2: 0x", *(__data uint8_t *)0x20);
    wyslij_tekst("\r\n");

    wyslij_tekst("mnozenie i dzielenie\r\n");
    w16 = a8 * 100;
    liczba("200 * 100 = ", w16);
    liczba(",  200 / 7 = ", a8 / b8);
    liczba(",  200 % 7 = ", a8 % b8);
    wyslij_tekst("\r\n");

    wyslij_tekst("czas w zliczeniach Timera 0\r\n");
    TMOD = (TMOD & 0xF0) | 0x01;                /* Timer 0: tryb 1, 16 bitów bez przeładowania */
    START(); puste = STOP();
    START(); petla_250();                   t = STOP(); liczba("petla 250 obiegow: ", t - puste);
    START(); w16 = a8 * b8;                 t = STOP(); liczba("\r\n8 x 8 bitow: ", t - puste);
    START(); w8 = a8 / b8;                  t = STOP(); liczba("\r\n8 / 8 bitow: ", t - puste);
    START(); w16 = a16 * b16;               t = STOP(); liczba("\r\n16 x 16 bitow: ", t - puste);
    START(); w16 = a16 / b16;               t = STOP(); liczba("\r\n16 / 16 bitow: ", t - puste);
    START(); w32 = a32 * b32;               t = STOP(); liczba("\r\n32 x 32 bity: ", t - puste);
    START(); w32 = a32 / b32;               t = STOP(); liczba("\r\n32 / 32 bity: ", t - puste);
    wyslij_tekst("\r\n");
    TMOD &= 0xF0;                               /* Timer 0 z powrotem w trybie zestawu startowego */

    wyslij_tekst("rejestr rozszerzony\r\n");
    P_SW2 |= EAXFR;                             /* zezwolenie na dostęp do rejestrów rozszerzonych */
    P1PU = 0x01;                                /* rezystor podciągający na pinie P1.0 */
    hex8("P1PU = 0x", P1PU);
    wyslij_tekst("\r\n");

    for (;;) {
        pokaz_bajt(gotowe ? 0x0F : 0xF0);
        czekaj_ms(500);
        pokaz_bajt(0x00);
        czekaj_ms(500);
    }
}
