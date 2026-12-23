#!/usr/bin/env python3
"""Dodatek B: wycina z plików czterech kompilatorów kod wskazanych funkcji.
Użycie:  listingi.py UKLAD PLIK FUNKCJA [FUNKCJA...]
  UKLAD = stc8h (PLIK: .rst z SDCC), atmega328p albo bluepill (PLIK: .elf), pic18f45k22 (PLIK: .lst z XC8)
Wynik to te same wiersze, które zapisał kompilator albo objdump, bez wierszy pustych i komentarzy."""
import re
import subprocess
import sys


def stc8h(plik, nazwa):
    w, w_srodku = [], False
    for l in open(plik, encoding="latin-1"):
        m = re.match(r"^\s+([0-9A-F]{6})((?: [0-9A-F]{2})*)\s+(?:\[\s*\d+\])?\s*\d+ (.*)$", l.rstrip())
        if not m:
            continue
        adres, bajty, tresc = m.group(1), m.group(2).strip(), m.group(3).strip()
        if re.match(r"^_\w+:$", tresc):
            w_srodku = tresc == f"_{nazwa}:"
        if not w_srodku or tresc.startswith(";") or re.match(r"^ar\d = ", tresc) or not tresc:
            continue
        if tresc.endswith(":"):
            w.append(f"{adres[2:]}              {tresc}")
        else:
            mnem, _, arg = tresc.partition("\t")
            w.append(f"{adres[2:]}  {bajty:<9}     {mnem:<6}{arg}".rstrip())
    return w


def objdump(narzedzie, plik, nazwa):
    tekst = subprocess.run([narzedzie, "-d", plik], capture_output=True, text=True, check=True).stdout
    w, w_srodku = [], False
    for l in tekst.split("\n"):
        if re.match(r"^[0-9a-f]+ <\w+>:$", l):
            w_srodku = l.endswith(f"<{nazwa}>:")
        if not (w_srodku and l.strip()):
            continue
        pola = [x.strip() for x in l.split("\t")]
        if len(pola) < 3:                       # nagłówek funkcji
            w.append(l.strip())
            continue
        kom = ""
        if len(pola) > 3 and ";" in pola[-1]:   # komentarz objdump: adres docelowy, wartość stałej
            kom = "  " + pola[-1][pola[-1].index(";"):]
            pola[-1] = pola[-1][:pola[-1].index(";")].strip()
        arg = " ".join(x for x in pola[3:] if x)
        w.append(f"{pola[0]:>9}  {pola[1]:<12} {pola[2]:<7}{arg}{kom}".rstrip())
    return w


def pic(plik, nazwa):
    w, w_srodku = [], False
    for l in open(plik, encoding="latin-1"):
        l = l.rstrip()
        m = re.match(r"^\s*\d+\s+([0-9A-F]{6})\s+(\S.*)$", l)
        if not m:
            continue
        adres, reszta = m.groups()
        if reszta == f"_{nazwa}:":
            w_srodku = True
        elif reszta == f"__end_of_{nazwa}:":
            w_srodku = False
        if not w_srodku:
            continue
        k = re.match(r"^((?:[0-9A-F]{4}\s+)+)(\S.*)$", reszta)
        if k:
            kod = " ".join(k.group(1).split())
            mnem, _, arg = k.group(2).partition("\t")
            arg = re.sub(r"\s*;(volatile|funcret|wreg free)", "", arg.strip()).replace("^0", "")
            w.append(f"{adres[2:]}  {kod:<9}     {mnem:<8}{arg}".rstrip())
        elif reszta.endswith(":"):
            w.append(f"{adres[2:]}              {reszta}")
    return w


def listing(uklad, plik, nazwa):
    if uklad == "stc8h":
        return stc8h(plik, nazwa)
    if uklad == "atmega328p":
        return objdump("avr-objdump", plik, nazwa)
    if uklad == "bluepill":
        return objdump("arm-none-eabi-objdump", plik, nazwa)
    if uklad == "pic18f45k22":
        return pic(plik, nazwa)
    raise SystemExit("nieznany układ: " + uklad)


if __name__ == "__main__":
    if len(sys.argv) < 4:
        raise SystemExit(__doc__)
    for n in sys.argv[3:]:
        wiersze = listing(sys.argv[1], sys.argv[2], n)
        if not wiersze:
            raise SystemExit(f"brak funkcji {n} w {sys.argv[2]}")
        print("\n".join(wiersze) + "\n")
