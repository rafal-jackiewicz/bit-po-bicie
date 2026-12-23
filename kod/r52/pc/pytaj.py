#!/usr/bin/env python3
"""Rozdział 52: druga strona protokołu – komputer PC pyta węzeł pomiarowy.

    pytaj.py zloz POLECENIE [bajt_nastaw]     wypisz bajty pytania (szesnastkowo)
    pytaj.py czytaj A5 52 ...                  rozbierz ramkę podaną szesnastkowo
    pytaj.py port /dev/ttyUSB0 POLECENIE [bajt_nastaw]
                                               wyślij pytanie i wypisz odpowiedź
                                               (wymaga modułu pyserial)
POLECENIE: kto, pomiar, nastawy, liczniki. Opcje: --adres 0x52, --nr 1.
"""
import argparse
import sys

SOF = 0xA5
DANE_MAX = 24
POLECENIA = {'kto': 1, 'pomiar': 2, 'nastawy': 3, 'liczniki': 4}
ODMOWY = {1: 'nieznane polecenie', 2: 'zła długość danych', 3: 'zły argument'}
BLEDY_CZUJNIKA = ['brak', 'magistrala', 'obcy układ', 'przekroczony czas',
                  'pomiar pominięty', 'kalibracja']
STANY = ['wyłączony', 'reset', 'kopiowanie', 'spoczynek', 'pomiar', 'awaria']


def crc16(dane, crc=0xFFFF):
    """CRC-16, wielomian 0x1021, najstarszy bit pierwszy (rozdział 42)."""
    for bajt in dane:
        crc ^= bajt << 8
        for _ in range(8):
            crc = ((crc << 1) ^ 0x1021) & 0xFFFF if crc & 0x8000 else (crc << 1) & 0xFFFF
    return crc


def zloz(adres, nr, typ, dane=b''):
    if len(dane) > DANE_MAX:
        raise ValueError('za dużo danych')
    r = bytes([SOF, adres, nr, typ, len(dane)]) + bytes(dane)
    crc = crc16(r)
    return r + bytes([crc >> 8, crc & 0xFF])


def rozbierz(r):
    """Zwraca (adres, nr, typ, dane) albo zgłasza ValueError z opisem usterki."""
    if len(r) < 7:
        raise ValueError('ramka krótsza niż 7 bajtów')
    if r[0] != SOF:
        raise ValueError('brak znacznika początku')
    if r[4] > DANE_MAX or len(r) != 7 + r[4]:
        raise ValueError('długość ramki nie zgadza się z polem LEN')
    if crc16(r) != 0:
        raise ValueError('złe CRC')
    return r[1], r[2], r[3], bytes(r[5:5 + r[4]])


def opisz(adres, nr, typ, dane):
    polecenie = typ & 0x3F
    w = ['adres 0x%02X, numer %d, polecenie %d' % (adres, nr, polecenie)]
    if not typ & 0x80:
        w.append('pytanie, dane: ' + dane.hex(' '))
    elif typ & 0x40:
        w.append('odmowa: ' + ODMOWY.get(dane[0], 'kod %d' % dane[0]))
    elif polecenie == 1 and len(dane) == 4:
        w.append('urządzenie 0x%02X, wersja %d.%d, czujnik 0x%02X, nastawa %d, filtr %d'
                 % (dane[0], dane[1] >> 4, dane[1] & 15, dane[2], dane[3] & 7,
                    (dane[3] >> 3) & 7))
    elif polecenie == 2 and len(dane) == 8:
        temp = int.from_bytes(dane[2:4], 'little', signed=True)
        cisn = int.from_bytes(dane[4:7], 'little')
        stan = dane[7]
        w.append('pomiar nr %d: %.2f °C, %d Pa (%.2f hPa)'
                 % (int.from_bytes(dane[0:2], 'little'), temp / 100, cisn, cisn / 100))
        w.append('%s; sterownik: %s; błąd czujnika: %s'
                 % ('aktualny' if stan & 1 else 'NIEAKTUALNY', STANY[(stan >> 1) & 7],
                    BLEDY_CZUJNIKA[min(stan >> 4, 5)]))
    elif polecenie == 3 and len(dane) == 1:
        w.append('nastawa %d, filtr %d' % (dane[0] & 7, (dane[0] >> 3) & 7))
    elif polecenie == 4 and len(dane) == 8:
        w.append('ramki dobre %d, odrzucone %d, przerwane %d, bajty-śmieci %d'
                 % tuple(int.from_bytes(dane[i:i + 2], 'little') for i in (0, 2, 4, 6)))
    else:
        w.append('dane: ' + dane.hex(' '))
    return '\n'.join(w)


def pytanie(args):
    dane = bytes([int(args.arg[0], 0)]) if args.arg else b''
    return zloz(args.adres, args.nr, POLECENIA[args.polecenie], dane)


def main():
    p = argparse.ArgumentParser(description=__doc__,
                                formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument('--adres', type=lambda s: int(s, 0), default=0x52)
    p.add_argument('--nr', type=lambda s: int(s, 0), default=1)
    sub = p.add_subparsers(dest='co', required=True)
    z = sub.add_parser('zloz')
    z.add_argument('polecenie', choices=POLECENIA)
    z.add_argument('arg', nargs='*')
    c = sub.add_parser('czytaj')
    c.add_argument('bajty', nargs='+')
    s = sub.add_parser('port')
    s.add_argument('port')
    s.add_argument('polecenie', choices=POLECENIA)
    s.add_argument('arg', nargs='*')
    args = p.parse_args()

    if args.co == 'zloz':
        print(pytanie(args).hex(' ').upper())
    elif args.co == 'czytaj':
        try:
            print(opisz(*rozbierz(bytes(int(b, 16) for b in args.bajty))))
        except ValueError as e:
            sys.exit('ramka odrzucona: %s' % e)
    else:
        import serial                   # pyserial; potrzebny tylko tutaj
        with serial.Serial(args.port, 9600, timeout=0.2) as port:
            for proba in range(3):      # brak odpowiedzi: po przerwie pytamy jeszcze raz
                port.reset_input_buffer()
                port.write(pytanie(args))
                odp = port.read(5)
                if len(odp) == 5 and odp[4] <= DANE_MAX:
                    odp += port.read(odp[4] + 2)
                try:
                    adres, nr, typ, dane = rozbierz(odp)
                    if nr == args.nr and typ & 0x80:
                        print(opisz(adres, nr, typ, dane))
                        return
                except ValueError:
                    pass
            sys.exit('węzeł nie odpowiada')


if __name__ == '__main__':
    main()
