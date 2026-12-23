#!/usr/bin/env python3
"""Rozdział 44.6: współczynniki filtru FIR w formacie Q15.
Filtr dolnoprzepustowy: funkcja sinc obcięta oknem Hamminga, 7 współczynników,
częstotliwość graniczna 1/8 częstotliwości próbkowania.
Użycie:  python3 pc/fir_wsp.py > fir_wsp.h"""
import math

N = 7           # liczba współczynników (nieparzysta: opóźnienie to całe 3 próbki)
FG = 0.125      # częstotliwość graniczna w ułamku częstotliwości próbkowania


def wspolczynniki():
    m = (N - 1) / 2
    h = []
    for i in range(N):
        x = i - m
        sinc = 2 * FG if x == 0 else math.sin(2 * math.pi * FG * x) / (math.pi * x)
        okno = 0.54 - 0.46 * math.cos(2 * math.pi * i / (N - 1))
        h.append(sinc * okno)
    s = sum(h)
    h = [v / s for v in h]                      # wzmocnienie 1 dla sygnału stałego
    q = [round(v * 32768) for v in h]
    q[N // 2] += 32768 - sum(q)                 # suma dokładnie 2^15: resztę bierze środek
    return h, q


if __name__ == "__main__":
    h, q = wspolczynniki()
    print("/* Wytworzone przez pc/fir_wsp.py – nie poprawiać ręcznie.")
    print("   Filtr dolnoprzepustowy FIR, %d współczynników Q15, okno Hamminga," % N)
    print("   częstotliwość graniczna %.3f częstotliwości próbkowania. Suma = 32768 (1,0). */" % FG)
    print("#ifndef FIR_WSP_H\n#define FIR_WSP_H\n#include <stdint.h>\n#include \"pamiec.h\"\n")
    print("#define FIR_N   %dU\n" % N)
    print("static const W_FLASH int16_t fir_wsp[FIR_N] = {")
    print("    " + ", ".join("%d" % v for v in q))
    print("};\n\n#endif")
