#!/usr/bin/env python3
"""Rozdział 44.10: charakterystyki trzech filtrów dolnoprzepustowych policzone na PC.
Wzmocnienie dla wybranych częstotliwości, częstotliwość graniczna (-3 dB),
tłumienie szumu i opóźnienie.   Użycie:  python3 pc/analiza.py"""
import cmath
import math
import sys
import os

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from fir_wsp import wspolczynniki

N = 8                   # średnia krocząca
K = 3                   # filtr wykładniczy: alfa = 2^-K
ALFA = 2.0 ** -K
_, Q = wspolczynniki()
FIR = [q / 32768 for q in Q]


def wzm_fir(h, f):
    """Moduł odpowiedzi filtru o współczynnikach h dla częstotliwości f (ułamek f_p)."""
    return abs(sum(c * cmath.exp(-2j * math.pi * f * n) for n, c in enumerate(h)))


def wzm_wykl(f):
    z = cmath.exp(-2j * math.pi * f)
    return abs(ALFA / (1 - (1 - ALFA) * z))


FILTRY = (("krocząca 8", lambda f: wzm_fir([1 / N] * N, f)),
          ("wykładniczy k=3", wzm_wykl),
          ("FIR 7", lambda f: wzm_fir(FIR, f)))


def graniczna(g):
    """Najmniejsza częstotliwość, przy której wzmocnienie spada do 1/sqrt(2)."""
    f = 0.0
    while g(f) > math.sqrt(0.5):
        f += 0.00001
    return f


if __name__ == "__main__":
    print("wzmocnienie; f w ulamku czestotliwosci probkowania")
    print("     f   kroczaca 8  wykladniczy k=3  FIR 7")
    for f in (0, 0.01, 0.02, 0.05, 0.1, 0.125, 0.1875, 0.25, 0.3125, 0.5):
        print("%6.4f" % f + "".join("     %6.3f" % g(f) for _, g in FILTRY))
    print("czestotliwosc graniczna (-3 dB):"
          + "".join("  %.3f" % graniczna(g) for _, g in FILTRY))
    szum = (1 / N, ALFA / (2 - ALFA), sum(c * c for c in FIR))
    print("moc szumu bialego po filtrze:   " + "".join("  %.3f" % s for s in szum))
    print("opoznienie sygnalu wolnego [probki]:  %.1f  %.1f  %.1f"
          % ((N - 1) / 2, (1 - ALFA) / ALFA, (len(FIR) - 1) / 2))
    print("stala czasowa -1/ln(1 - 2^-k) [probki], k = 1...6:"
          + "".join("  %.2f" % (-1 / math.log(1 - 2.0 ** -k)) for k in range(1, 7)))
