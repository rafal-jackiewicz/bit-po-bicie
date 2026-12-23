#!/usr/bin/env python3
"""Rozdział 50.7: strona odbiorcza raportu termostatu, napisana niezależnie od ramka.h.

Czyta wiersze ze standardowego wejścia (albo z pliku podanego jako argument), sprawdza
CRC-16 (wielomian 0x1021, wartość początkowa 0xFFFF) znaków między '$' a '*' i wypisuje
pola w ludzkich jednostkach. Na końcu podaje, ile ramek było dobrych, a ile złych.

Użycie:   python3 odbior.py wydruk.txt
          cat /dev/ttyUSB0 | python3 odbior.py        (port ustawiony na 9600 8N1)
"""
import sys

STANY = {0: "praca", 1: "awaria czujnika", 2: "przegrzanie"}


def crc16(dane, crc=0xFFFF):
    for bajt in dane:
        crc ^= bajt << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021 if crc & 0x8000 else crc << 1) & 0xFFFF
    return crc


def rozbierz(wiersz):
    """Zwraca (czas, zadana, temperatura, moc, stan) albo None, gdy ramka jest zła."""
    wiersz = wiersz.strip("\r\n")
    if not wiersz.startswith("$") or len(wiersz) < 6 or wiersz[-5] != "*":
        return None
    tresc, suma = wiersz[1:-5], wiersz[-4:]
    try:
        if int(suma, 16) != crc16(tresc.encode("ascii")):
            return None
        pola = tresc.split(",")
        if pola[0] != "T" or len(pola) != 6:
            return None
        return tuple(int(p) for p in pola[1:])
    except (ValueError, UnicodeError):
        return None


def main():
    zrodlo = open(sys.argv[1], encoding="ascii", errors="replace") if len(sys.argv) > 1 \
        else sys.stdin
    dobre = zle = 0
    for wiersz in zrodlo:
        if not wiersz.startswith("$"):
            continue                    # inne wiersze wydruku pomijamy
        pola = rozbierz(wiersz)
        if pola is None:
            zle += 1
            print("ZLA RAMKA: %r" % wiersz.strip())
            continue
        dobre += 1
        czas, zadana, temp, moc, stan = pola
        print("%5d s  zadana %6.2f  temperatura %6.2f  moc %5.1f%%  %s"
              % (czas, zadana / 100, temp / 100, moc / 10, STANY.get(stan, "?")))
    print("ramek dobrych: %d, zlych: %d" % (dobre, zle))
    return 0 if zle == 0 and dobre > 0 else 1


if __name__ == "__main__":
    sys.exit(main())
