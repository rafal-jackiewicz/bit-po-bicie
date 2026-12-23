#!/usr/bin/env python3
"""Wycina z nagłówka wybrane funkcje.

SDCC 4.0 wstawia do programu każdą funkcję `static` i `static inline` z dołączonego nagłówka,
także nieużywaną. Żeby zmierzyć, ile pamięci kosztuje jedna funkcja, trzeba więc dać mu
nagłówek, w którym są tylko funkcje potrzebne. Ten skrypt taki nagłówek tworzy:

    wytnij_funkcje.py naglowek.h funkcja1 funkcja2 ... > wynik.h

Zostają dyrektywy preprocesora, komentarze, typy i makra; z definicji funkcji oraz tablic
`static const` zostają tylko wymienione z nazwy. Funkcje pomocnicze, z których korzysta
wybrana funkcja, trzeba wymienić jawnie. Definicja musi zaczynać się w pierwszej kolumnie
słowem `static` i kończyć wierszem zaczynającym się od `}` (funkcja, tablica) albo `;`."""
import re
import sys


def main():
    plik, chciane = sys.argv[1], set(sys.argv[2:])
    wynik, blok, znalezione = [], None, set()
    for wiersz in open(plik, encoding='utf-8'):
        if blok is None:
            if wiersz.startswith('static '):
                blok = [wiersz]
            else:
                wynik.append(wiersz)
                continue
        else:
            blok.append(wiersz)
        tekst = ''.join(blok)
        # koniec definicji: '}' albo '};' w pierwszej kolumnie, albo jednowierszowa ze średnikiem
        skonczona = wiersz.startswith('}') or (len(blok) == 1 and wiersz.rstrip().endswith(';')
                                               and '{' not in wiersz) \
            or (len(blok) == 1 and wiersz.rstrip().endswith('};')) \
            or (len(blok) == 1 and wiersz.rstrip().endswith('}'))
        if not skonczona:
            continue
        naglowek = tekst.split('{')[0].split('=')[0]
        # nazwa stoi przed nawiasem listy parametrów albo przed wymiarem tablicy
        nazwy = re.findall(r'[A-Za-z_][A-Za-z_0-9]*', naglowek.split('(')[0].split('[')[0])
        nazwa = nazwy[-1] if nazwy else ''
        if nazwa in chciane:
            wynik.append(tekst)
            znalezione.add(nazwa)
        blok = None
    brak = chciane - znalezione
    if brak:
        sys.exit('wytnij_funkcje: nie ma w pliku: ' + ', '.join(sorted(brak)))
    sys.stdout.write(''.join(wynik))


if __name__ == '__main__':
    main()
