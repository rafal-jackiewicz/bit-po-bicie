# Bit po bicie – kod źródłowy

Kod źródłowy przykładów z książki **„Bit po bicie. Matematyka i programowanie mikrokontrolerów
8051, ATmega, PIC, STM32”** (trzy tomy). Autor: Rafał Jackiewicz.

Każdy przykład jest napisany w języku C, bez bibliotek producenta, bezpośrednio na rejestrach.
Ten sam program budujemy dla czterech układów:

| Rodzina | Układ | Kompilator |
|---------|-------|------------|
| 8051 | STC8H8K64U (uzupełniająco CH552) | SDCC |
| AVR | ATmega328P | avr-gcc |
| PIC | PIC18F45K22 | XC8 |
| STM32 | STM32F103C8T6 (Blue Pill) | arm-none-eabi-gcc |

## Układ katalogów

```
kod/
  wspolne/     biblioteka wspólna: makra bitowe, opis rejestrów, pliki startowe czterech układów
  rNN/         programy rozdziału NN (r02 … r53); podkatalog pc/ zawiera testy uruchamiane na komputerze
  dB/          przykłady do dodatku B (czytanie asemblera)
  narzedzia/   skrypt sprawdzający instalację kompilatorów
               przewodnik/  program prowadzący przez podłączenie programatora do płytki
  INSTALACJA.md
  Makefile
```

Układ repozytorium i bibliotekę wspólną opisuje dodatek D książki, a instalację narzędzi dodatek I.

## Przewodnik po połączeniach

W katalogu `kod/narzedzia/przewodnik` jest program, który prowadzi pin po pinie przy łączeniu
programatora z płytką. Rysuje złącze w tym widoku, w jakim je trzymasz (kołki czy otwory wtyczki,
klucz u góry czy na dole, strona czerwonej żyły taśmy), wskazuje kolejny pin i co sekundę sprawdza
połączenie tym, co potrafi zmierzyć programator: napięciem układu i jego identyfikatorem.

```
cd kod/narzedzia/przewodnik
python3 przewodnik.py            # otwiera przeglądarkę na http://127.0.0.1:8737
python3 przewodnik.py --pokaz    # bez sprzętu: stan połączenia ustawiasz przyciskami
```

Wystarczy Python 3 i przeglądarka; sprawdzanie połączenia z ST-LINK wymaga programu `openocd`.
Program działa wyłącznie lokalnie, a pomoc jest w nim samym. Pierwszy zestaw: ST-LINK/V2 → Blue Pill.
Szczegóły: [kod/narzedzia/przewodnik/README.md](kod/narzedzia/przewodnik/README.md).

## Budowanie

Potrzebne są: SDCC, avr-gcc z avr-libc, XC8, arm-none-eabi-gcc oraz `make`. Przykłady powstały
z wersjami SDCC 4.0.0, avr-gcc 5.4.0, XC8 4.00 i arm-none-eabi-gcc 8.3.1.

```
cd kod
narzedzia/sprawdz.sh     # sprawdza, czy kompilatory są zainstalowane
python3 narzedzia/przewodnik/przewodnik.py   # przewodnik po połączeniach (Dodatek K)
make                     # biblioteka wspólna i wszystkie rozdziały
make r13                 # jeden rozdział
make czysto              # usuwa wyniki budowania
```

W katalogu rozdziału:

```
make                # wszystko, co jest w katalogu, oraz testy na PC
make atmega328p     # jedna rodzina: stc8h, atmega328p, pic18f45k22, bluepill
make pc             # tylko testy na komputerze
```

Wyniki trafiają do katalogu `build`, w podkatalogach o nazwach układów.

## Licencja

Kod jest udostępniony na licencji Apache License 2.0 – pełny tekst w pliku [LICENSE](LICENSE).

Copyright 2026 Rafał Jackiewicz
