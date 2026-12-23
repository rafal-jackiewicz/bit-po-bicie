#!/bin/bash
# Rozdział 45.1: rozmiar kodu każdej funkcji na czterech układach.
# Buduje rozmiar.c czternaście razy (FUNKCJA=0...13) każdym kompilatorem i wypisuje,
# o ile bajtów pamięci programu wariant jest większy od szkieletu (FUNKCJA=0).
# Użycie:  ./rozmiary.sh        (z katalogu kod/r45; wyniki pośrednie w build/rozmiary)
W=../wspolne; B=build/rozmiary
CMSIS=${CMSIS:-$HOME/opt/cmsis}; DFP=${DFP:-$HOME/opt/dfp/PIC18F-K_DFP/xc8}
NAZWY=(szkielet sin_tab sin_interp sin_wiel cordic_sincos pierwiastek32 cordic_biegunowe
       log2_q11 exp2_q11 sinf sqrtf atan2f logf expf)
POTRZEBNE=("" sin_tab sin_interp sin_wiel cordic_sincos pierwiastek32 cordic_biegunowe
           log2_q11 exp2_q11 "" "" "" "" "")
TABLICE=("" SIN_CW SIN_CW "" CORDIC_KAT "" CORDIC_KAT "" EXP2_TAB "" "" "" "" "")
mkdir -p $B/stc $B/pic
sdcc -mmcs51 --model-large --stack-auto -I$W -I$W/stc8h -c -o $B/stc/start.rel $W/stc8h/start.c

rozmiar() {             # $1 = numer funkcji; wypisuje cztery liczby: 8051, AVR, PIC, ARM
    local n=$1
    # SDCC 4.0 wstawia do programu każdą funkcję i tablicę z nagłówka, także nieużywaną,
    # a funkcję inline kopiuje w miejsce wywołania i zostawia jej osobny egzemplarz (-> 48.1).
    # Dostaje więc kopię programu z nagłówkami, w których jest tylko to, czego wariant używa,
    # bez słowa inline.
    local k=$B/stc/$n
    mkdir -p $k
    cp rozmiar.c liczby.h $k/
    python3 $W/wytnij_funkcje.py funkcje.h ${POTRZEBNE[$n]} | sed 's/^static inline /static /' \
        > $k/funkcje.h
    python3 $W/wytnij_funkcje.py tablice.h ${TABLICE[$n]} > $k/tablice.h
    sdcc -mmcs51 --model-large --stack-auto -DFUNKCJA=$n -I$W -I$W/stc8h -o $k/r.ihx \
        $k/rozmiar.c $B/stc/start.rel > /dev/null 2>&1
    local s51=$(awk '/ROM\/EPROM\/FLASH/ { print $4 }' $k/r.mem)
    avr-gcc -mmcu=atmega328p -Os -DFUNKCJA=$n -I$W -o $B/a$n.elf rozmiar.c $W/atmega328p/start.c -lm
    local avr=$(avr-size $B/a$n.elf | awk 'NR == 2 { print $1 + $2 }')
    mkdir -p $B/pic/$n
    xc8-cc -mcpu=18F45K22 -mdfp=$DFP -O1 -DFUNKCJA=$n -I$W -o $B/pic/$n/r.hex rozmiar.c \
        $W/pic18f45k22/start.c > $B/pic/$n/log.txt 2>&1
    local pic=$((16#$(sed -n 's/.*Program space *used *\([0-9A-F]*\)h.*/\1/p' $B/pic/$n/log.txt | head -1)))
    arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -ffreestanding -nostdlib -DSTM32F103xB \
        -DFUNKCJA=$n -I$CMSIS/cmsis_core/CMSIS/Core/Include -I$CMSIS/cmsis_device_f1/Include \
        -T $W/bluepill/bluepill.ld -I$W -o $B/b$n.elf rozmiar.c $W/bluepill/start.c \
        $W/bluepill/start_rdzenia.c $W/bluepill/wektory_irq.c -lm -lc -lgcc
    local arm=$(arm-none-eabi-size $B/b$n.elf | awk 'NR == 2 { print $1 + $2 }')
    echo "$s51 $avr $pic $arm"
}

read S0 A0 P0 R0 <<< "$(rozmiar 0)"
printf '%-18s %8s %8s %8s %8s\n' funkcja STC8H ATmega PIC18 "Blue Pill"
printf '%-18s %8d %8d %8d %8d\n' "szkielet" $S0 $A0 $P0 $R0
for n in 1 2 3 4 5 6 7 8 9 10 11 12 13; do
    read S A P R <<< "$(rozmiar $n)"
    printf '%-18s %8d %8d %8d %8d\n' "${NAZWY[$n]}" $((S - S0)) $((A - A0)) $((P - P0)) $((R - R0))
done
