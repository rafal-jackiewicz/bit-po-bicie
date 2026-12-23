#!/usr/bin/env python3
"""Rozdział 53.2: czy dwa zapisy w C dały ten sam kod maszynowy?

Program czyta deasemblację pliku ELF (objdump -d) i dla każdej pary funkcji nazwa_a, nazwa_b
porównuje bajty kodu. Adresy funkcji są różne, więc porównujemy same kody instrukcji;
w naszych funkcjach nie ma skoków bezwzględnych, które by od adresu zależały.

    porownaj.py avr-objdump build/atmega328p/recznie.elf
    porownaj.py arm-none-eabi-objdump build/bluepill/recznie.elf
"""
import re
import subprocess
import sys


def funkcje(objdump, plik):
    """Słownik: nazwa funkcji -> lista ciągów bajtów kolejnych instrukcji."""
    tekst = subprocess.run([objdump, '-d', plik], capture_output=True, text=True,
                           check=True).stdout
    wynik, biezaca = {}, None
    for wiersz in tekst.split('\n'):
        m = re.match(r'^[0-9a-f]+ <(\w+)>:', wiersz)
        if m:
            biezaca = wynik.setdefault(m.group(1), [])
            continue
        m = re.match(r'^\s*[0-9a-f]+:\s+((?:[0-9a-f]{2,8} )+)', wiersz)
        if m and biezaca is not None:
            biezaca.append(m.group(1).replace(' ', ''))
    return wynik


def main():
    objdump, plik = sys.argv[1], sys.argv[2]
    f = funkcje(objdump, plik)
    pary = sorted(n[:-2] for n in f if n.endswith('_a') and n[:-2] + '_b' in f)
    print(f'{"dzialanie":<14}{"a [B]":>6}{"b [B]":>6}')
    for p in pary:
        a, b = f[p + '_a'], f[p + '_b']
        bajtow = [sum(len(x) // 2 for x in kod) for kod in (a, b)]
        print(f'{p:<14}{bajtow[0]:>6}{bajtow[1]:>6}  {"ten sam kod" if a == b else ""}')


if __name__ == '__main__':
    main()
