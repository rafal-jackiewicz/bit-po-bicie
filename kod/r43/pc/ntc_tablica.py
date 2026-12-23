#!/usr/bin/env python3
"""Rozdział 43: generator tablic termistora NTC dla pliku ntc_tablica.h.

Termistor Vishay NTCLE100E3103 (10 kOhm, B25/85 = 3977 K) w dzielniku z rezystorem 10 kOhm:
rezystor do napięcia odniesienia, termistor do masy, ADC 10-bitowy.
Charakterystyka według wzoru z noty katalogowej (rozszerzony wzór Steinharta-Harta, materiał A).

Użycie:  python3 ntc_tablica.py > ../ntc_tablica.h
         python3 ntc_tablica.py --kontrola      (porównanie wzoru z tabelą z noty)
"""
import math
import sys

R25 = 10000.0
R_GORNY = 10000.0
ZAKRES = 1024
# T(R) = 1 / (A1 + B1 ln(R/R25) + C1 ln^2 + D1 ln^3), nota Vishay, wiersz "Mat A, 3977 K"
A1, B1, C1, D1 = 3.354016e-03, 2.569850e-04, 2.620131e-06, 6.383091e-08
# R(T) = R25 exp(A + B/T + C/T^2 + D/T^3)
A, B, C, D = -14.6337, 4791.842, -115334.0, -3.730535e06
# Tabela z noty: temperatura [st. C] -> rezystancja [Ohm]
NOTA = {-40: 332094, -30: 175200, -20: 96358, -10: 55046, 0: 32554, 10: 19872, 20: 12488,
        25: 10000, 30: 8059, 40: 5330, 50: 3605, 60: 2490, 70: 1753, 80: 1256, 90: 915.4,
        100: 677.3, 110: 508.3, 120: 386.6, 125: 338.7}


def temp_z_r(r):
    x = math.log(r / R25)
    return 1.0 / (A1 + B1 * x + C1 * x * x + D1 * x ** 3) - 273.15


def r_z_temp(t):
    k = t + 273.15
    return R25 * math.exp(A + B / k + C / k ** 2 + D / k ** 3)


def temp_beta(r, beta=3977.0):
    return 1.0 / (1.0 / 298.15 + math.log(r / R25) / beta) - 273.15


def kod_z_r(r):
    return ZAKRES * r / (R_GORNY + r)


def temp_z_kodu(kod):
    return temp_z_r(R_GORNY * kod / (ZAKRES - kod))


def tablica(krok):
    return [round(10 * temp_z_kodu(k)) for k in range(krok, ZAKRES, krok)]


def wypisz(nazwa, liczby, na_wiersz=8):
    print("static const W_FLASH int16_t %s[%d] = {" % (nazwa, len(liczby)))
    for i in range(0, len(liczby), na_wiersz):
        print("    " + ", ".join("%5d" % x for x in liczby[i:i + na_wiersz]) + ",")
    print("};")


if "--kontrola" in sys.argv:
    print("temp  R z noty   R ze wzoru  roznica[%]  T ze wzoru  T z modelu beta")
    for t, r in sorted(NOTA.items()):
        print("%4d  %9.1f  %9.1f  %7.3f  %9.3f  %9.2f"
              % (t, r, r_z_temp(t), 100 * (r_z_temp(t) - r) / r, temp_z_r(r), temp_beta(r)))
    sys.exit(0)

print("/* Rozdział 43: tablice termistora NTC 10 kOhm (Vishay NTCLE100E3103) w dzielniku z 10 kOhm,")
print("   ADC 10-bitowy. Plik wytworzony programem pc/ntc_tablica.py - nie poprawiać ręcznie. */")
print("#ifndef NTC_TABLICA_H")
print("#define NTC_TABLICA_H")
print("#include <stdint.h>")
print('#include "pamiec.h"')
print()
print("/* Tablica równomierna: temperatura w dziesiątych częściach stopnia dla kodów 32, 64, ..., 992 */")
print("#define NTC_KOD0        32")
print("#define NTC_PRZES       5       /* odstęp punktów: 2^5 = 32 kody */")
t32 = tablica(32)
print("#define NTC_PUNKTOW     %d" % len(t32))
wypisz("ntc_temp", t32)
print()
print("/* Tablica według temperatury: kody ADC dla -40, -30, ..., 120 st. C (rezystancje z tabeli noty) */")
temps = list(range(-40, 121, 10))
print("#define NTC_WEZLOW      %d" % len(temps))
wypisz("ntc_wezel_kod", [round(kod_z_r(NOTA[t])) for t in reversed(temps)], 9)
wypisz("ntc_wezel_temp", [10 * t for t in reversed(temps)], 9)
print()
print("#endif")
