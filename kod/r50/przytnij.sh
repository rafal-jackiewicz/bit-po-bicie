#!/bin/sh
# Rozdział 50.5: nagłówki bibliotek dla SDCC. SDCC 4.0 dołącza do programu każdą funkcję
# static i static inline z nagłówka, także nieużywaną, a funkcje inline powiela w miejscach
# wywołań (-> 48.1). Termostat korzysta z kilkunastu funkcji sześciu bibliotek z wcześniejszych
# rozdziałów; z pełnymi nagłówkami zajmuje 59 KB i ledwie mieści się w pamięci 8051.
# Ten skrypt tworzy w podanym katalogu kopie nagłówków, w których zostały tylko funkcje
# potrzebne termostatowi i w których zniknęło słowo inline. Katalog trafia na początek
# ścieżki -I kompilatora SDCC; pozostałe kompilatory dostają pliki oryginalne.
# Wyjątek: w filtry.h słowo inline zostaje, bo bez niego SDCC 4.0.0 źle kompiluje
# wykl_krok() (najmniejszy przykład: sdcc_stos.c).
#   Użycie:  ./przytnij.sh build/stc8h/h
W=../wspolne
K=${1:?podaj katalog wynikowy}
mkdir -p "$K"
tnij() {        # $1 = nagłówek, reszta = nazwy funkcji i tablic, które zostają
    plik=$1; shift
    python3 $W/wytnij_funkcje.py "$plik" "$@" | sed 's/^static inline /static /' \
        > "$K/$(basename "$plik")"
}
tnij ../r48/tekst.h   u16_na_tekst i16_na_tekst hex_cyfra na_hex hex_wartosc
tnij ../r42/crc.h     crc16_krok
python3 $W/wytnij_funkcje.py ../r44/filtry.h wykl_init wykl_krok > "$K/filtry.h"
tnij ../r46/pid.h     pid_ogranicz pid_init pid_krok pid_nastawy
tnij ../r43/skala.h   dziel_zaokr skaluj
tnij ../r43/tablica.h interp_rowno interp_punkty
