#!/usr/bin/env python3
"""Rozdział 50: tablice termistora NTC dla termostatu (plik ntc_q15.h).

Termistor Vishay NTCLE100E3103 (10 kOhm) do masy, rezystor 10 kOhm do napięcia odniesienia.
Kod wejściowy jest ułamkiem napięcia odniesienia w formacie Q15: kod = 32768 * R / (R + 10k).
Charakterystyka: wzór czterowspółczynnikowy z noty katalogowej (-> 43.6).

Użycie:  python3 ntc_q15.py > ../ntc_q15.h
         python3 ntc_q15.py --blad      (błąd interpolacji dla różnych rozmiarów tablicy)
"""
import math
import sys

R25 = 10000.0
R_GORNY = 10000.0
SKALA = 32768
A1, B1, C1, D1 = 3.354016e-03, 2.569850e-04, 2.620131e-06, 6.383091e-08
A, B, C, D = -14.6337, 4791.842, -115334.0, -3.730535e06
PRZES = 8                       # odstęp punktów tablicy: 2^8 = 256 kodów
T_MIN, T_MAX, T_KROK = -40, 125, 5


def temp_z_r(r):
    x = math.log(r / R25)
    return 1.0 / (A1 + B1 * x + C1 * x * x + D1 * x ** 3) - 273.15


def r_z_temp(t):
    k = t + 273.15
    return R25 * math.exp(A + B / k + C / k ** 2 + D / k ** 3)


def kod_z_temp(t):
    r = r_z_temp(t)
    return SKALA * r / (R_GORNY + r)


def temp_z_kodu(kod):
    return temp_z_r(R_GORNY * kod / (SKALA - kod))


def tablica(przes):
    krok = 1 << przes
    return [round(100 * temp_z_kodu(k)) for k in range(krok, SKALA, krok)]


def interp(tab, przes, kod):
    """To samo, co liczy interp_rowno() w C (zaokrąglenie do najbliższej)."""
    krok = 1 << przes
    if kod <= krok:
        return tab[0]
    i = (kod - krok) >> przes
    if i >= len(tab) - 1:
        return tab[-1]
    reszta = (kod - krok) & (krok - 1)
    licznik = (tab[i + 1] - tab[i]) * reszta
    znak = 1 if licznik >= 0 else -1
    return tab[i] + znak * ((abs(licznik) + krok // 2) // krok)


def najwiekszy_blad(przes, t_od, t_do):
    tab = tablica(przes)
    k_od, k_do = int(kod_z_temp(t_do)), int(kod_z_temp(t_od)) + 1
    return max(abs(interp(tab, przes, k) / 100.0 - temp_z_kodu(k)) for k in range(k_od, k_do))


def wypisz(nazwa, liczby, na_wiersz=8):
    print("static const W_FLASH int16_t %s[%d] = {" % (nazwa, len(liczby)))
    for i in range(0, len(liczby), na_wiersz):
        print("    " + ", ".join("%6d" % x for x in liczby[i:i + na_wiersz]) + ",")
    print("};")


if "--blad" in sys.argv:
    print("najwiekszy blad interpolacji [st. C]")
    print("odstep  punktow  bajtow   20..90 st.   0..100 st.  -20..120 st.")
    for p in (11, 10, 9, 8):
        print("%6d  %7d  %6d  %11.3f  %11.3f  %12.3f" % (
            1 << p, len(tablica(p)), 2 * len(tablica(p)),
            najwiekszy_blad(p, 20, 90), najwiekszy_blad(p, 0, 100), najwiekszy_blad(p, -20, 120)))
    print("stopni na jeden kod przetwornika (10 i 12 bitow):")
    for t in (25, 30, 40, 50, 60, 70, 80, 90):
        n = kod_z_temp(t + 0.5) - kod_z_temp(t - 0.5)       # kody Q15 na stopień
        print("  %3d st.: kod Q15 %6.0f, %6.1f kodow Q15 na stopien, "
              "10 bitow: %.3f st./kod, 12 bitow: %.3f st./kod"
              % (t, kod_z_temp(t), -n, -32.0 / n, -8.0 / n))
    sys.exit(0)

tab = tablica(PRZES)
wezly_t = list(range(T_MIN, T_MAX + 1, T_KROK))
print("/* Rozdział 50: tablice termistora NTC 10 kOhm (Vishay NTCLE100E3103) w dzielniku z 10 kOhm.")
print("   Kod jest ułamkiem napięcia odniesienia w formacie Q15 (0...32767).")
print("   Plik wytworzony programem pc/ntc_q15.py - nie poprawiać ręcznie. */")
print("#ifndef NTC_Q15_H")
print("#define NTC_Q15_H")
print("#include <stdint.h>")
print('#include "pamiec.h"')
print()
print("/* Temperatura w setnych częściach stopnia dla kodów %d, %d, ..., %d */"
      % (1 << PRZES, 2 << PRZES, len(tab) << PRZES))
print("#define NTC_Q15_KOD0    %d" % (1 << PRZES))
print("#define NTC_Q15_PRZES   %d       /* odstęp punktów: 2^%d = %d kodów */"
      % (PRZES, PRZES, 1 << PRZES))
print("#define NTC_Q15_PUNKTOW %d" % len(tab))
wypisz("ntc_q15_temp", tab)
print()
print("/* Tablica odwrotna, dla modelu czujnika: kody dla %d, %d, ..., %d st. C */"
      % (T_MIN, T_MIN + T_KROK, T_MAX))
print("#define NTC_Q15_WEZLOW  %d" % len(wezly_t))
wypisz("ntc_q15_wezel_temp", [100 * t for t in wezly_t])
wypisz("ntc_q15_wezel_kod", [round(kod_z_temp(t)) for t in wezly_t])
print()
print("#endif")
