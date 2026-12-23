#!/bin/bash
# Rozdział 49.3: ile pamięci programu zajmuje funkcja przejścia zapisana na cztery sposoby.
# Buduje rozmiar.c pięć razy (WARIANT=0...4) każdym kompilatorem i wypisuje, o ile bajtów
# wariant jest większy od szkieletu (WARIANT=0). Tablice są w tych liczbach zawarte.
# Użycie:  ./rozmiary.sh        (z katalogu kod/r49; wyniki pośrednie w build/rozmiary)
W=../wspolne; B=build/rozmiary
CMSIS=${CMSIS:-$HOME/opt/cmsis}; DFP=${DFP:-$HOME/opt/dfp/PIC18F-K_DFP/xc8}
NAZWY=(szkielet przejscie_switch przejscie_tablica przejscie_zlaczenie przejscie_wskazniki)
POTRZEBNE=("" "przejscie_switch" "przejscie_tablica SCHODY_TAB" "przejscie_zlaczenie SCHODY_ZLACZ"
           "przejscie_wskazniki w_wylaczone w_swieci w_ostrzega w_stale")
AVR="avr-gcc -mmcu=atmega328p -Os -I$W"
ARM="arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -ffreestanding -nostdlib -DSTM32F103xB
     -I$CMSIS/cmsis_core/CMSIS/Core/Include -I$CMSIS/cmsis_device_f1/Include
     -T $W/bluepill/bluepill.ld -I$W"
ARMPLIKI="rozmiar.c $W/bluepill/start.c $W/bluepill/start_rdzenia.c $W/bluepill/wektory_irq.c"
mkdir -p $B/stc $B/pic
sdcc -mmcs51 --model-large --stack-auto -I$W -I$W/stc8h -c -o $B/stc/start.rel $W/stc8h/start.c

# SDCC 4.0 wstawia do programu każdą funkcję z nagłówka, także nieużywaną (-> 48.1).
# Dostaje więc kopię programu z nagłówkiem, w którym jest tylko to, czego wariant używa,
# bez słowa inline.
stc() {
    local k=$B/stc/$1
    mkdir -p $k
    cp rozmiar.c $k/
    python3 $W/wytnij_funkcje.py schody.h ${POTRZEBNE[$1]} | sed 's/^static inline /static /' \
        > $k/schody.h
    sdcc -mmcs51 --model-large --stack-auto -DWARIANT=$1 -I$W -I$W/stc8h -o $k/r.ihx \
        $k/rozmiar.c $B/stc/start.rel > /dev/null 2>&1
    awk '/ROM\/EPROM\/FLASH/ { print $4 }' $k/r.mem
}
avr()  { avr-size $1 | awk 'NR == 2 { print $1 + $2 }'; }      # Flash = text + data
arm()  { arm-none-eabi-size $1 | awk 'NR == 2 { print $1 + $2 }'; }

rozmiar() {             # $1 = numer wariantu; wypisuje cztery liczby: 8051, AVR, PIC, ARM
    local n=$1
    local s51=$(stc $n)
    $AVR -DWARIANT=$n -o $B/a$n.elf rozmiar.c $W/atmega328p/start.c
    mkdir -p $B/pic/$n
    xc8-cc -mcpu=18F45K22 -mdfp=$DFP -O1 -DWARIANT=$n -I$W -o $B/pic/$n/r.hex rozmiar.c \
        $W/pic18f45k22/start.c > $B/pic/$n/log.txt 2>&1
    local hex=$(sed -n 's/.*Program space *used *\([0-9A-F]*\)h.*/\1/p' $B/pic/$n/log.txt | head -1)
    local pic=$((16#$hex))
    $ARM -DWARIANT=$n -o $B/b$n.elf $ARMPLIKI -lgcc
    echo "$s51 $(avr $B/a$n.elf) $pic $(arm $B/b$n.elf)"
}

read S0 A0 P0 R0 <<< "$(rozmiar 0)"
printf '%-20s %8s %8s %8s %10s\n' wariant STC8H ATmega PIC18 "Blue Pill"
printf '%-20s %8d %8d %8d %10d\n' "szkielet" $S0 $A0 $P0 $R0
for n in 1 2 3 4; do
    read S A P R <<< "$(rozmiar $n)"
    printf '%-20s %8d %8d %8d %10d\n' "${NAZWY[$n]}" $((S - S0)) $((A - A0)) $((P - P0)) $((R - R0))
done
