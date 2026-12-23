#!/usr/bin/env python3
"""Rozdział 50.2 i 50.8: budżet błędu pomiaru temperatury dla czterech płytek.

Składniki przeliczone na stopnie (-> 43.8). Dane z not katalogowych:
  termistor Vishay NTCLE100E3103: tolerancja R25 2 %, odchyłka od tolerancji B i współczynnik
      temperaturowy z tabeli noty, współczynnik rozpraszania 8,5 mW/K
  rezystor dzielnika: 1 %
  przetworniki: błąd całkowity z noty (wartość największa, a gdy nota jej nie podaje – typowa)
      ATmega328P   10 bitów, 2 LSB (dokładność bezwzględna przy zegarze ADC 200 kHz; typowa)
      PIC18F45K22  10 bitów, 3 LSB (parametr A08, błąd całkowity; największa)
      STC8H8K64U   12 bitów, 1 LSB (podręcznik, 17.4, błąd całkowity; największa)
      STM32F103C8  12 bitów, 5 LSB (błąd całkowity w pełnym zakresie warunków; największa)
Użycie:  python3 budzet.py
"""
import math

# te same wzory co w ntc_q15.py (bez uruchamiania generatora)
R25, RG = 10000.0, 10000.0
A, B, C, D = -14.6337, 4791.842, -115334.0, -3.730535e06


def r_z_temp(t):
    k = t + 273.15
    return R25 * math.exp(A + B / k + C / k ** 2 + D / k ** 3)


def ulamek(t):
    r = r_z_temp(t)
    return r / (RG + r)


# temperatura: (współczynnik temperaturowy [%/K], odchyłka od tolerancji B [%]) – tabela noty
NOTA = {30: (4.25, 0.17), 60: (3.60, 1.05), 80: (3.25, 1.56)}
TOL_R25 = 2.0
TOL_RG = 1.0
DELTA_MW_K = 8.5
BLAD_TABLICY = 0.04
PLYTKI = [("STC8H8K64U", 12, 1.0, 5.0), ("ATmega328P", 10, 2.0, 5.0),
          ("PIC18F45K22", 10, 3.0, 5.0), ("Blue Pill", 12, 5.0, 3.3)]

print("stopni na jeden kod przetwornika i moc wydzielana w termistorze")
print("temp   10 bitow  12 bitow   moc przy 5 V   przy 3,3 V   samonagrzewanie 5 V / 3,3 V")
for t in NOTA:
    na_stopien = ulamek(t - 0.5) - ulamek(t + 0.5)
    r = r_z_temp(t)
    p5 = (5.0 / (RG + r)) ** 2 * r * 1000
    p3 = (3.3 / (RG + r)) ** 2 * r * 1000
    print("%3d    %7.3f   %7.3f   %8.3f mW   %7.3f mW   %.2f / %.2f st."
          % (t, 1 / (1024 * na_stopien), 1 / (4096 * na_stopien), p5, p3,
             p5 / DELTA_MW_K, p3 / DELTA_MW_K))

print()
print("budzet bledu [st. C]: termistor R25, tolerancja B, rezystor, ADC, kwantyzacja, tablica,")
print("samonagrzewanie; potem suma (najgorszy przypadek) i pierwiastek z sumy kwadratow")
for nazwa, bity, lsb, u in PLYTKI:
    for t, (tcr, db) in NOTA.items():
        na_stopien = ulamek(t - 0.5) - ulamek(t + 0.5)
        st_na_kod = 1 / ((1 << bity) * na_stopien)
        r = r_z_temp(t)
        sklad = [TOL_R25 / tcr, db / tcr, TOL_RG / tcr, lsb * st_na_kod, 0.5 * st_na_kod,
                 BLAD_TABLICY, (u / (RG + r)) ** 2 * r * 1000 / DELTA_MW_K]
        suma = sum(sklad)
        rss = math.sqrt(sum(x * x for x in sklad))
        print("%-12s %2d st.: %s  suma %.2f  pierwiastek %.2f"
              % (nazwa, t, " ".join("%.2f" % x for x in sklad), suma, rss))
