/* Rozdział 5: prawa algebry Boole'a sprawdzone przez przeliczenie wszystkich przypadków.
   Program dla komputera PC:  gcc -Wall -o prawa prawa.c && ./prawa
   Operatory bitowe działają na ośmiu zmiennych logicznych naraz, więc pętla
   po wszystkich bajtach sprawdza każde prawo dla wszystkich kombinacji. */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>

/* --- 5.6: ten sam warunek przed uproszczeniem i po nim ----------------------- */

int alarm_przed(int temperatura, int cisnienie)
{
    return !(temperatura <= 80 && cisnienie <= 5);
}

int alarm_po(int temperatura, int cisnienie)
{
    return temperatura > 80 || cisnienie > 5;       /* prawo De Morgana */
}

/* --- 5.8: zbiór jako maska ----------------------------------------------------- */

#define PON 0x01
#define WTO 0x02
#define SRO 0x04
#define CZW 0x08
#define PIA 0x10
#define SOB 0x20
#define NIE 0x40

#define DNI_ROBOCZE (PON | WTO | SRO | CZW | PIA)
#define WEEKEND     (SOB | NIE)
#define CALY_TYDZIEN 0x7F

int nalezy(uint8_t zbior, uint8_t element)      { return (zbior & element) != 0; }
int zawiera(uint8_t zbior, uint8_t podzbior)    { return (zbior & podzbior) == podzbior; }

/* --- 5.10: funkcje przed minimalizacją i po niej ------------------------------- */

/* Głosowanie trzech czujników: wynik 1, gdy co najmniej dwa dają 1. */
int wiekszosc_tablica(int a, int b, int c)      { return (a + b + c) >= 2; }
int wiekszosc(int a, int b, int c)              { return (a & b) | (b & c) | (a & c); }

/* Cyfra dziesiętna (0-9) zapisana na czterech bitach: czy jest nie mniejsza od 5? */
int co_najmniej_5(int d3, int d2, int d1, int d0)
{
    return d3 | (d2 & d0) | (d2 & d1);
}

int main(void)
{
    unsigned a, b, c;

    for (a = 0; a < 256; a++) {
        uint8_t na = (uint8_t)~a;

        assert((uint8_t)~na == a);                              /* podwójna negacja    */
        assert((a | na) == 0xFF && (a & na) == 0x00);           /* dopełnienie         */
        assert((a | a) == a && (a & a) == a);                   /* idempotentność      */
        assert((a | 0x00) == a && (a & 0xFF) == a);             /* elementy neutralne  */
        assert((a | 0xFF) == 0xFF && (a & 0x00) == 0x00);       /* elementy pochłaniające */
        assert((a ^ 0x00) == a && (a ^ 0xFF) == na && (a ^ a) == 0);    /* XOR         */

        for (b = 0; b < 256; b++) {
            uint8_t nb = (uint8_t)~b;

            assert((a & b) == (b & a) && (a | b) == (b | a) && (a ^ b) == (b ^ a));    /* przemienność */
            assert((a | (a & b)) == a && (a & (a | b)) == a);                           /* pochłanianie */
            assert((uint8_t)~(a & b) == (na | nb));                                     /* De Morgan 1  */
            assert((uint8_t)~(a | b) == (na & nb));                                     /* De Morgan 2  */
            assert((a ^ b) == ((a & nb) | (na & b)));                                   /* XOR z AND, OR, NOT */
            assert((a ^ b) == ((a | b) & (uint8_t)~(a & b)));                           /* XOR: jedno, ale nie oba */
            assert(((a ^ b) ^ b) == a);                                                 /* odwracalność XOR */
            assert((a | b) == (uint8_t)~(na & nb));                                     /* OR z samych NAND i NOT */
            assert(a + b == (a ^ b) + 2 * (a & b));                                     /* suma = XOR + przeniesienia */

            for (c = 0; c < 256; c++) {
                assert(((a & b) & c) == (a & (b & c)));                                 /* łączność      */
                assert(((a | b) | c) == (a | (b | c)));
                assert(((a ^ b) ^ c) == (a ^ (b ^ c)));
                assert((a & (b | c)) == ((a & b) | (a & c)));                           /* rozdzielność 1 */
                assert((a | (b & c)) == ((a | b) & (a | c)));                           /* rozdzielność 2 */
            }
        }
    }
    printf("Prawa sprawdzone dla wszystkich kombinacji bajtow.\n");

    {   /* 5.6: warunek przed uproszczeniem i po nim */
        int t, p;
        for (t = 0; t <= 200; t++) {
            for (p = 0; p <= 20; p++) {
                assert(alarm_przed(t, p) == alarm_po(t, p));
            }
        }
    }

    /* 5.8: działania na zbiorach */
    assert((DNI_ROBOCZE | WEEKEND) == CALY_TYDZIEN);                /* suma       */
    assert((DNI_ROBOCZE & WEEKEND) == 0);                           /* iloczyn: zbiory rozłączne */
    assert((uint8_t)(~DNI_ROBOCZE & CALY_TYDZIEN) == WEEKEND);      /* dopełnienie */
    assert((CALY_TYDZIEN & ~WEEKEND) == DNI_ROBOCZE);               /* różnica    */
    assert(nalezy(DNI_ROBOCZE, SRO) && !nalezy(DNI_ROBOCZE, SOB));
    assert(zawiera(DNI_ROBOCZE, PON | PIA) && !zawiera(DNI_ROBOCZE, PIA | SOB));
    printf("DNI_ROBOCZE = 0x%02X, WEEKEND = 0x%02X\n", DNI_ROBOCZE, WEEKEND);

    /* 5.10: funkcje po minimalizacji zgadzają się z definicją */
    for (a = 0; a < 8; a++) {
        int x = (a >> 2) & 1, y = (a >> 1) & 1, z = a & 1;
        assert(wiekszosc(x, y, z) == wiekszosc_tablica(x, y, z));
    }
    for (a = 0; a <= 9; a++) {
        assert(co_najmniej_5((a >> 3) & 1, (a >> 2) & 1, (a >> 1) & 1, a & 1) == (a >= 5));
    }
    printf("Funkcje po minimalizacji zgodne z tablicami prawdy.\n");
    return 0;
}
