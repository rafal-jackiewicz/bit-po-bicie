#!/usr/bin/env python3
"""Rozdział 45: wytwarza plik tablice.h – wszystkie stałe, których potrzebują funkcje bez math.h.
Użycie:  python3 pc/tablice.py > tablice.h"""
import math

SIN_N = 64              # liczba odcinków w ćwiartce okresu
CORDIC_N = 14           # liczba kroków CORDIC
EXP_N = 16              # liczba odcinków tablicy 2^f


def sinus_cwiartka():
    return [round(32767 * math.sin(math.pi / 2 * i / SIN_N)) for i in range(SIN_N + 1)]


def cordic_katy():
    """arctg(2^-i) w jednostkach kąta: 65536 = pełny obrót."""
    return [round(math.atan(2.0 ** -i) / (2 * math.pi) * 65536) for i in range(CORDIC_N)]


def cordic_wzmocnienie(n=CORDIC_N):
    k = 1.0
    for i in range(n):
        k *= math.sqrt(1 + 4.0 ** -i)
    return k


def exp2_tablica():
    """2^(i/16) - 1 w Q15; ostatnia pozycja to 1,0 = 32768."""
    return [round((2.0 ** (i / EXP_N) - 1) * 32768) for i in range(EXP_N + 1)]


def wielomian():
    """Współczynniki a1, a3, a5 przybliżenia sin(pi/2 * t) = a1 t + a3 t^3 + a5 t^5 na [0, 1].
    Metoda najmniejszych kwadratów na gęstej siatce, z warunkiem: wartość w t = 1 równa 1."""
    # a5 = 1 - a1 - a3, więc dopasowujemy f(t) - t^5 = a1 (t - t^5) + a3 (t^3 - t^5)
    s11 = s13 = s33 = b1 = b3 = 0.0
    m = 2000
    for j in range(m + 1):
        t = j / m
        u, v = t - t ** 5, t ** 3 - t ** 5
        f = math.sin(math.pi / 2 * t) - t ** 5
        s11 += u * u
        s13 += u * v
        s33 += v * v
        b1 += u * f
        b3 += v * f
    det = s11 * s33 - s13 * s13
    a1 = (b1 * s33 - b3 * s13) / det
    a3 = (s11 * b3 - s13 * b1) / det
    return a1, a3, 1 - a1 - a3


def lista(nazwa, typ, wart, w_wierszu=8):
    print("static const W_FLASH %s %s[%d] = {" % (typ, nazwa, len(wart)))
    for i in range(0, len(wart), w_wierszu):
        print("    " + ", ".join("%5d" % v for v in wart[i:i + w_wierszu]) + ",")
    print("};")


if __name__ == "__main__":
    a1, a3, a5 = wielomian()
    k = cordic_wzmocnienie()
    print("/* Rozdział 45: stałe dla funkcji bez math.h. Plik wytworzony przez pc/tablice.py. */")
    print("#ifndef TABLICE_H\n#define TABLICE_H\n#include <stdint.h>\n#include \"pamiec.h\"\n")
    print("/* 45.2: sinus w pierwszej ćwiartce, 32767 * sin(90 st. * i / 64), i = 0...64 */")
    print("#define SIN_LOG2    6U")
    lista("SIN_CW", "int16_t", sinus_cwiartka())
    print("\n/* 45.5: kąty arctg(2^-i); 65536 jednostek to pełny obrót */")
    print("#define CORDIC_N    %dU" % CORDIC_N)
    lista("CORDIC_KAT", "uint16_t", cordic_katy())
    print("/* wzmocnienie CORDIC K = %.6f; 1/K w Q14 i w Q15 */" % k)
    print("#define CORDIC_1_K_Q14  %d" % round(16384 / k))
    print("#define CORDIC_1_K_Q15  %dL" % round(32768 / k))
    print("\n/* 45.7: 2^(i/16) - 1 w Q15, i = 0...16 */")
    lista("EXP2_TAB", "uint16_t", exp2_tablica())
    print("\n/* 45.8: sin(90 st. * t) = t * (A1 + t^2 * (A3 + t^2 * A5)), współczynniki w Q14:")
    print("   a1 = %.6f, a3 = %.6f, a5 = %.6f */" % (a1, a3, a5))
    print("#define WIEL_A1     %d" % round(a1 * 16384))
    print("#define WIEL_A3     (%d)" % round(a3 * 16384))
    print("#define WIEL_A5     %d" % round(a5 * 16384))
    print("\n#endif")
