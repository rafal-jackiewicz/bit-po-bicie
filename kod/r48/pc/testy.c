/* Rozdział 48: pełne przeglądy na PC. Wzorcem są sprintf() i strtol() z biblioteki PC. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "../tekst.h"

static int bledy;

static void sprawdz(int warunek, const char *co)
{
    if (!warunek) {
        bledy++;
        if (bledy < 20) {
            printf("  BLAD: %s\n", co);
        }
    }
}

int main(void)
{
    char t[48], w[48];
    uint32_t x, los = 12345;
    long i;
    uint16_t u;
    int16_t s;
    uint32_t u32;
    int32_t s32;

    /* 48.2 i 48.3: wszystkie liczby 16-bitowe, pięć funkcji */
    for (x = 0; x <= 65535UL; x++) {
        sprintf(w, "%u", (unsigned)x);
        sprawdz(u16_na_tekst((uint16_t)x, t) == strlen(w) && !strcmp(t, w), "u16_na_tekst");
        sprawdz(u16_na_tekst_mnoz((uint16_t)x, t) == strlen(w) && !strcmp(t, w), "mnoz");
        sprawdz(u16_na_tekst_odejm((uint16_t)x, t) == strlen(w) && !strcmp(t, w), "odejm");
        sprawdz(u16_na_tekst_bcd((uint16_t)x, t) == strlen(w) && !strcmp(t, w), "bcd");
        sprintf(w, "%d", (int)(int16_t)x);
        sprawdz(i16_na_tekst((int16_t)x, t) == strlen(w) && !strcmp(t, w), "i16_na_tekst");
        sprintf(w, "%04X", (unsigned)x);
        na_hex(x, 4, t);
        sprawdz(!strcmp(t, w), "na_hex");
        /* tam i z powrotem */
        sprintf(w, "%u", (unsigned)x);
        sprawdz(tekst_na_u16(w, &u) == TN_DOBRY && u == x, "tekst_na_u16");
        sprintf(w, "%d", (int)(int16_t)x);
        sprawdz(tekst_na_i16(w, &s) == TN_DOBRY && s == (int16_t)x, "tekst_na_i16");
        sprintf(w, "%x", (unsigned)x);
        sprawdz(hex_na_u16(w, &u) == TN_DOBRY && u == x, "hex_na_u16 male");
        sprintf(w, "%X", (unsigned)x);
        sprawdz(hex_na_u16(w, &u) == TN_DOBRY && u == x, "hex_na_u16 wielkie");
    }
    printf("16 bitow: 65536 liczb, 5 funkcji na tekst, 3 funkcje z tekstu\n");

    /* przepełnienie: wszystkie liczby 65536...1000000 i -40000...40000 */
    for (i = 65536; i <= 1000000; i++) {
        sprintf(w, "%ld", i);
        u = 7;
        sprawdz(tekst_na_u16(w, &u) == TN_ZAKRES && u == 7, "zakres u16");
    }
    for (i = -40000; i <= 40000; i++) {
        sprintf(w, "%ld", i);
        s = 7;
        if (i < -32768 || i > 32767) {
            sprawdz(tekst_na_i16(w, &s) == TN_ZAKRES && s == 7, "zakres i16");
        } else {
            sprawdz(tekst_na_i16(w, &s) == TN_DOBRY && s == i, "i16 w zakresie");
        }
    }
    for (i = 0x10000; i <= 0x200000; i++) {
        sprintf(w, "%lX", i);
        sprawdz(hex_na_u16(w, &u) == TN_ZAKRES, "zakres hex");
    }
    printf("przepelnienie wykryte: u16 do 1000000, i16 -40000...40000, hex do 200000h\n");

    /* 32 bity: brzegi i 20 milionów liczb losowych */
    for (i = 0; i < 20000000; i++) {
        los = los * 1664525UL + 1013904223UL;
        x = los >> (los >> 27);                     /* liczby różnej długości */
        if (i < 70000) x = (uint32_t)i;
        if (i >= 70000 && i < 140000) x = 0xFFFFFFFFUL - (uint32_t)(i - 70000);
        sprintf(w, "%lu", (unsigned long)x);
        sprawdz(u32_na_tekst(x, t) == strlen(w) && !strcmp(t, w), "u32_na_tekst");
        sprawdz(u32_na_tekst_czesci(x, t) == strlen(w) && !strcmp(t, w), "u32 czesci");
        sprawdz(tekst_na_u32(w, &u32) == TN_DOBRY && u32 == x, "tekst_na_u32");
        sprintf(w, "%ld", (long)(int32_t)x);
        sprawdz(i32_na_tekst((int32_t)x, t) == strlen(w) && !strcmp(t, w), "i32_na_tekst");
        sprawdz(tekst_na_dziesietne(w, 0, &s32) == TN_DOBRY && s32 == (int32_t)x, "dz 0");
    }
    {
        const char *za[] = { "4294967296", "4294967300", "9999999999", "42949672950", NULL };
        const char **p;
        for (p = za; *p; p++) {
            sprawdz(tekst_na_u32(*p, &u32) == TN_ZAKRES, "zakres u32");
        }
        sprawdz(tekst_na_u32("4294967295", &u32) == TN_DOBRY && u32 == 0xFFFFFFFFUL, "max u32");
        sprawdz(tekst_na_dziesietne("2147483648", 0, &s32) == TN_ZAKRES, "dz +max+1");
        sprawdz(tekst_na_dziesietne("-2147483649", 0, &s32) == TN_ZAKRES, "dz -min-1");
        sprawdz(tekst_na_dziesietne("21474836,48", 2, &s32) == TN_ZAKRES, "dz ulamek zakres");
        sprawdz(tekst_na_dziesietne("-21474836,48", 2, &s32) == TN_DOBRY
                && s32 == (-2147483647L - 1), "dz min");
    }
    printf("32 bity: 20000000 liczb\n");

    /* 48.5: liczby dziesiętne ze skalą, tam i z powrotem */
    for (i = -250000; i <= 250000; i++) {
        int m;
        for (m = 0; m <= 4; m++) {
            long p = 1, k;
            for (k = 0; k < m; k++) p *= 10;
            if (m == 0) sprintf(w, "%ld", i);
            else sprintf(w, "%s%ld,%0*ld", i < 0 ? "-" : "", labs(i) / p, m, labs(i) % p);
            sprawdz(dziesietne_na_tekst((int32_t)i, (uint8_t)m, t) == strlen(w) && !strcmp(t, w),
                    "dziesietne_na_tekst");
            sprawdz(tekst_na_dziesietne(w, (uint8_t)m, &s32) == TN_DOBRY && s32 == i,
                    "tekst_na_dziesietne");
        }
    }
    printf("skala dziesietna: 501001 liczb, 0-4 miejsc\n");

    /* format Q: wszystkie Q8.8 i Q12.4 ze znakiem, losowe Q16.16; wzorzec liczony w long long */
    {
        int q, m;
        long n = 0;
        for (q = 1; q <= 16; q++) {
            for (m = 0; m <= 4; m++) {
                long long p = 1;
                int k;
                for (k = 0; k < m; k++) p *= 10;
                for (i = -70000; i <= 70000; i++) {
                    long long v = i, a, sc;
                    if (q == 16 && (i & 1)) {
                        los = los * 1664525UL + 1013904223UL;
                        v = (int32_t)los;
                    }
                    a = v < 0 ? -v : v;
                    sc = (a * p + (1LL << (q - 1))) >> q;       /* |x| * 10^m / 2^q zaokrąglone */
                    if (m == 0) sprintf(w, "%s%lld", (v < 0 && sc) ? "-" : "", sc);
                    else sprintf(w, "%s%lld,%0*lld", (v < 0 && sc) ? "-" : "", sc / p, m, sc % p);
                    sprawdz(q_na_tekst((int32_t)v, (uint8_t)q, (uint8_t)m, t) == strlen(w)
                            && !strcmp(t, w), "q_na_tekst");
                    n++;
                }
            }
        }
        printf("format Q: %ld przypadkow (q = 1...16, 0-4 miejsc)\n", n);
    }
    /* ułamek cyfra po cyfrze: 16 cyfr daje dokładne rozwinięcie u / 65536 */
    for (x = 0; x <= 65535UL; x++) {
        unsigned long long d = (unsigned long long)x * 152587890625ULL;   /* 10^16 / 65536 */
        sprintf(w, "%016llu", d);
        ulamek_na_cyfry((uint16_t)x, 16, t);
        sprawdz(!strcmp(t, w), "ulamek_na_cyfry");
    }
    printf("ulamek 16-bitowy: 65536 rozwiniec po 16 cyfr\n");

    /* dwójkowo */
    for (x = 0; x < 65536UL; x++) {
        int k;
        na_dwojkowy(x, 16, 0, t);
        for (k = 0; k < 16; k++) {
            sprawdz(t[k] == (char)('0' + ((x >> (15 - k)) & 1)), "na_dwojkowy");
        }
        sprawdz(t[16] == 0, "na_dwojkowy koniec");
    }
    na_dwojkowy(0xA5C3UL, 16, 1, t);
    sprawdz(!strcmp(t, "1010 0101 1100 0011"), "grupy");

    /* napisy błędne */
    sprawdz(tekst_na_u16("", &u) == TN_PUSTY, "pusty");
    sprawdz(tekst_na_u16("12a", &u) == TN_ZNAK, "znak");
    sprawdz(tekst_na_u16(" 12", &u) == TN_ZNAK, "spacja");
    sprawdz(tekst_na_u16("-1", &u) == TN_ZNAK, "minus w u16");
    sprawdz(tekst_na_i16("-", &s) == TN_PUSTY, "sam minus");
    sprawdz(tekst_na_i16("--1", &s) == TN_ZNAK, "dwa minusy");
    sprawdz(tekst_na_i16("+17", &s) == TN_DOBRY && s == 17, "plus");
    sprawdz(hex_na_u16("12G", &u) == TN_ZNAK, "hex znak");
    sprawdz(hex_na_u16("00001234", &u) == TN_DOBRY && u == 0x1234, "hex zera wiodace");
    sprawdz(tekst_na_u16("0000065535", &u) == TN_DOBRY && u == 65535U, "zera wiodace");
    sprawdz(tekst_na_dziesietne(",", 2, &s32) == TN_PUSTY, "sam przecinek");
    sprawdz(tekst_na_dziesietne("1,234", 2, &s32) == TN_ZNAK, "za duzo miejsc");
    sprawdz(tekst_na_dziesietne("1,2,3", 2, &s32) == TN_ZNAK, "dwa przecinki");
    sprawdz(tekst_na_dziesietne("12.5", 2, &s32) == TN_DOBRY && s32 == 1250, "kropka");
    sprawdz(tekst_na_dziesietne("-,5", 1, &s32) == TN_DOBRY && s32 == -5, "bez zera");
    sprawdz(tekst_na_dziesietne("7", 3, &s32) == TN_DOBRY && s32 == 7000, "bez ulamka");
    do_prawej("42", 2, t, 5, ' ');
    sprawdz(!strcmp(t, "   42"), "do_prawej");
    do_prawej("123456", 6, t, 5, ' ');
    sprawdz(!strcmp(t, "#####"), "do_prawej za dlugi");

    printf(bledy ? "BLEDOW: %d\n" : "wszystkie testy zaliczone\n", bledy);
    return bledy != 0;
}
