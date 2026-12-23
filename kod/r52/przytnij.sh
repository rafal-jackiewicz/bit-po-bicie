#!/bin/sh
# Rozdział 52.6: źródła dla SDCC. SDCC 4.0 dołącza do programu każdą funkcję static
# i static inline z nagłówka, także nieużywaną, a funkcje inline powiela w miejscach wywołań
# (-> 48.1, 50.5); funkcja wywoływana z funkcji wywoływanej z funkcji trafia do programu
# w kilku kopiach. Ten skrypt tworzy w podanym katalogu kopię źródeł rozdziału, w której
# z nagłówków zniknęło słowo inline, oraz kopię crc.h z samą funkcją crc16_krok().
# SDCC kompiluje tę kopię; pozostałe kompilatory dostają pliki oryginalne.
#   Użycie:  ./przytnij.sh build/stc8h/h
W=../wspolne
K=${1:?podaj katalog wynikowy}
mkdir -p "$K/magistrala" "$K/sprzet"
python3 $W/wytnij_funkcje.py ../r42/crc.h crc16_krok | sed 's/^static inline /static /' \
    > "$K/crc.h"
for plik in *.h; do
    sed 's/^static inline /static /' "$plik" > "$K/$plik"
done
cp *.c "$K/"
cp magistrala/*.c "$K/magistrala/"
cp sprzet/trzy_rodziny.c "$K/sprzet/"
