/* Rozdział 4, podrozdział 4.9: flagi stanu po dodawaniu i odejmowaniu.
   Program wykonuje te same działania na każdym z czterech rdzeni
   i wysyła przez UART wynik oraz zawartość rejestru flag.
   To jedyny program w tej części książki, który zawiera wstawki w asemblerze:
   z języka C flag odczytać się nie da. */
#include "start.h"

/* Trzy zmienne globalne, przez które C wymienia dane ze wstawką asemblerową. */
#if defined(__XC8)
__near volatile uint8_t arg_a, arg_b, wynik, flagi;
#else
volatile uint8_t arg_a, arg_b, wynik, flagi;
#endif

#if defined(__SDCC)            /* ---------- 8051: flagi w rejestrze PSW ---------- */

static void dodaj(void)
{
    __asm
        mov  a, _arg_a
        add  a, _arg_b
        mov  _wynik, a
        mov  _flagi, psw
    __endasm;
}

static void odejmij(void)
{
    __asm
        mov  a, _arg_a
        clr  c                  ; SUBB odejmuje także flagę CY, więc najpierw ją zerujemy
        subb a, _arg_b
        mov  _wynik, a
        mov  _flagi, psw
    __endasm;
}

#elif defined(__AVR__)         /* ---------- AVR: flagi w rejestrze SREG ---------- */

static void dodaj(void)
{
    uint8_t a = arg_a, b = arg_b, f;
    __asm__ volatile ("add %[a], %[b]\n\t"
                      "in  %[f], __SREG__"
                      : [a] "+r" (a), [f] "=&r" (f) : [b] "r" (b));
    wynik = a;
    flagi = f;
}

static void odejmij(void)
{
    uint8_t a = arg_a, b = arg_b, f;
    __asm__ volatile ("sub %[a], %[b]\n\t"
                      "in  %[f], __SREG__"
                      : [a] "+r" (a), [f] "=&r" (f) : [b] "r" (b));
    wynik = a;
    flagi = f;
}

#elif defined(__XC8)           /* ---------- PIC18: flagi w rejestrze STATUS ---------- */

static void dodaj(void)
{
    asm("movf  _arg_a, w, c");
    asm("addwf _arg_b, w, c");
    asm("movff STATUS, _flagi");
    asm("movwf _wynik, c");
}

static void odejmij(void)
{
    asm("movf  _arg_b, w, c");
    asm("subwf _arg_a, w, c");      /* W = arg_a - W */
    asm("movff STATUS, _flagi");
    asm("movwf _wynik, c");
}

#elif defined(__arm__)         /* ---------- Cortex-M: flagi w rejestrze APSR ---------- */

/* Rdzeń liczy zawsze na 32 bitach i flagi dotyczą wyniku 32-bitowego.
   Żeby zobaczyć flagi działania 8-bitowego, przesuwamy oba bajty
   na najstarsze miejsce słowa (bity 31-24). */
static void dodaj(void)
{
    uint32_t a = (uint32_t)arg_a << 24, b = (uint32_t)arg_b << 24, f;
    __asm__ volatile ("adds %[a], %[a], %[b]\n\t"
                      "mrs  %[f], apsr"
                      : [a] "+l" (a), [f] "=&l" (f) : [b] "l" (b) : "cc");
    wynik = (uint8_t)(a >> 24);
    flagi = (uint8_t)(f >> 24);     /* N, Z, C, V to bity 31-28, czyli starszy półbajt */
}

static void odejmij(void)
{
    uint32_t a = (uint32_t)arg_a << 24, b = (uint32_t)arg_b << 24, f;
    __asm__ volatile ("subs %[a], %[a], %[b]\n\t"
                      "mrs  %[f], apsr"
                      : [a] "+l" (a), [f] "=&l" (f) : [b] "l" (b) : "cc");
    wynik = (uint8_t)(a >> 24);
    flagi = (uint8_t)(f >> 24);
}

#endif

static void wyslij_hex(uint8_t x)
{
    static const char cyfry[] = "0123456789ABCDEF";
    wyslij_znak(cyfry[x >> 4]);
    wyslij_znak(cyfry[x & 0x0F]);
}

static void pokaz(uint8_t a, char znak, uint8_t b)
{
    arg_a = a;
    arg_b = b;
    if (znak == '+') {
        dodaj();
    } else {
        odejmij();
    }
    wyslij_hex(a);
    wyslij_znak(znak);
    wyslij_hex(b);
    wyslij_znak('=');
    wyslij_hex(wynik);
    wyslij_tekst(" flagi=");
    wyslij_hex(flagi);
    wyslij_tekst("\r\n");

    pokaz_bajt(flagi);          /* rejestr flag także na linijce diod */
    czekaj_ms(2000);
}

int main(void)
{
    start_init();

    pokaz(0x30, '+', 0x40);     /*  48 +  64: nic szczególnego            */
    pokaz(0x70, '+', 0x70);     /* 112 + 112: przepełnienie               */
    pokaz(0xFF, '+', 0x01);     /* 255 +   1: przeniesienie i zero        */
    pokaz(0x80, '+', 0x80);     /* 128 + 128: przeniesienie i przepełnienie */
    pokaz(0x70, '-', 0x50);     /* 112 -  80: bez pożyczki                */
    pokaz(0x50, '-', 0x70);     /*  80 - 112: pożyczka                    */
    pokaz(0x50, '-', 0x50);     /*  80 -  80: zero                        */
    pokaz(0x80, '-', 0x01);     /* 128 -   1: przepełnienie               */

    while (1) {
    }
}
