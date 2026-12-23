#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""Rozdział 27: przeliczenie czasu funkcji 8051 na takty zegara STC8H.

Symulator s51 modeluje klasyczny rdzeń 8051 (cykl maszynowy = 12 taktów). STC8H wykonuje te same
instrukcje w innej liczbie taktów. Skrypt uruchamia program w s51, zatrzymuje go na wejściu
do wskazanych funkcji, wykonuje je krok po kroku i dla każdej wykonanej instrukcji dodaje:
  - liczbę cykli maszynowych klasycznego 8051,
  - liczbę taktów STC8H z tabeli instrukcji w podręczniku serii STC8H (rozdział 10).
Instrukcja RET kończąca funkcję nie jest liczona, tak jak w programie koszt.c.

Użycie:  stc8h_takty.py program.ihx program.rst funkcja [funkcja ...]
"""
import re
import subprocess
import sys


def takty_stc8h(kod, skok):
    """Takty zegara STC8H dla instrukcji o pierwszym bajcie `kod`; skok: czy skok warunkowy nastąpił."""
    if kod & 0x1F in (0x01, 0x11):                      # AJMP, ACALL
        return 3
    if kod in (0x02, 0x12, 0x22, 0x32, 0x80):           # LJMP, LCALL, RET, RETI, SJMP
        return 3
    if kod in (0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0xB4):    # JBC … JNZ, CJNE A,#dana
        return 3 if skok else 1
    if kod == 0xB5 or 0xB6 <= kod <= 0xBF or kod == 0xD5 or 0xD8 <= kod <= 0xDF:   # CJNE, DJNZ
        return 3 if skok else 2
    if kod == 0x73 or kod == 0x93:                      # JMP @A+DPTR, MOVC A,@A+DPTR
        return 4
    if kod == 0x83 or kod == 0xD4:                      # MOVC A,@A+PC, DA A
        return 3
    if kod == 0x84:                                     # DIV AB
        return 6
    if kod == 0xA4:                                     # MUL AB
        return 2
    if kod in (0xE0, 0xF0):                             # MOVX przez DPTR
        return 2
    if kod in (0xE2, 0xE3, 0xF2, 0xF3):                 # MOVX przez R0, R1
        return 3
    return 1


def cykle_klasyczne(kod):
    """Cykle maszynowe klasycznego 8051."""
    if kod in (0x84, 0xA4):                             # DIV, MUL
        return 4
    dwa = {0x02, 0x12, 0x22, 0x32, 0x80, 0x73, 0x83, 0x93, 0xA3, 0x90, 0xC0, 0xD0,
           0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x70, 0x43, 0x53, 0x63, 0x75, 0x85,
           0x72, 0x82, 0xA0, 0xB0, 0x92, 0xD5, 0xE0, 0xE2, 0xE3, 0xF0, 0xF2, 0xF3}
    if kod in dwa or kod & 0x1F in (0x01, 0x11):
        return 2
    if 0x86 <= kod <= 0x8F or 0xA6 <= kod <= 0xAF or 0xB4 <= kod <= 0xBF or 0xD8 <= kod <= 0xDF:
        return 2
    return 1


def adres_funkcji(rst, nazwa):
    wzor = re.compile(r'^\s+([0-9A-F]{6})\s+\d+\s+_' + re.escape(nazwa) + r':\s*$')
    with open(rst, encoding='latin-1') as plik:
        for linia in plik:
            m = wzor.match(linia)
            if m:
                return int(m.group(1), 16)
    raise SystemExit('nie ma funkcji ' + nazwa + ' w ' + rst)


def slad(ihx, adres, kroki=6000):
    """Zwraca listę (pc, bajty instrukcji, sp) od wejścia do funkcji."""
    polecenia = 'break 0x%04x\nrun\n' % adres
    proces = subprocess.Popen(['s51', '-t', '52', '-X', '24M', ihx], stdin=subprocess.PIPE,
                              stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
    proces.stdin.write(polecenia)
    proces.stdin.flush()
    poczatek = []
    while True:                                         # czekamy, aż program dojdzie do pułapki
        linia = proces.stdout.readline()
        if not linia:
            raise SystemExit('s51 zakończył pracę przed pułapką')
        poczatek.append(linia)
        if linia.startswith('F 0x'):
            break
    proces.stdin.write('step\n' * kroki + 'quit\n')
    proces.stdin.flush()
    wyjscie = ''.join(poczatek) + proces.communicate(timeout=120)[0]
    wynik, sp = [], None
    for linia in wyjscie.splitlines():
        m = re.match(r'^SP 0x([0-9a-f]{2})', linia)
        if m:
            sp = int(m.group(1), 16)
        m = re.match(r'^.[ ?] 0x([0-9a-f]{4}) ((?:[0-9a-f]{2} )+)', linia)
        if m:
            pc = int(m.group(1), 16)
            bajty = [int(b, 16) for b in m.group(2).split()]
            wynik.append((pc, bajty, sp))
    return wynik


def policz(ihx, adres):
    kroki = slad(ihx, adres)
    start = next(i for i, k in enumerate(kroki) if k[0] == adres)
    kroki = kroki[start:]
    # „info” po zatrzymaniu i pierwszy krok pokazują tę samą instrukcję dwa razy
    if len(kroki) > 1 and kroki[1][0] == adres:
        kroki = kroki[1:]
    sp0 = kroki[0][2]
    instrukcje = klasyczne = stc = 0
    for i, (pc, bajty, sp) in enumerate(kroki[:-1]):
        kod = bajty[0]
        if kod == 0x22 and sp == sp0:                   # RET z mierzonej funkcji: koniec
            return instrukcje, klasyczne, stc
        skok = kroki[i + 1][0] != pc + len(bajty)
        instrukcje += 1
        klasyczne += cykle_klasyczne(kod)
        stc += takty_stc8h(kod, skok)
    raise SystemExit('funkcja nie wróciła w zadanej liczbie kroków')


def main():
    ihx, rst = sys.argv[1], sys.argv[2]
    print('%-16s %10s %18s %14s' % ('funkcja', 'instrukcje', 'cykle klasycznego', 'takty STC8H'))
    for nazwa in sys.argv[3:]:
        n, k, s = policz(ihx, adres_funkcji(rst, nazwa))
        print('%-16s %10d %18d %14d' % (nazwa, n, k, s))


if __name__ == '__main__':
    main()
