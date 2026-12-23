#!/bin/bash
# Rozdział 48.1: ile pamięci programu kosztuje wypisanie liczby na czterech układach.
# Buduje rozmiar.c siedem razy (WARIANT=0...6) każdym kompilatorem i wypisuje, o ile bajtów
# wariant jest większy od szkieletu (WARIANT=0). Na końcu warianty biblioteki dla AVR i ARM.
# Użycie:  ./rozmiary.sh        (z katalogu kod/r48; wyniki pośrednie w build/rozmiary)
W=../wspolne; B=build/rozmiary
CMSIS=${CMSIS:-$HOME/opt/cmsis}; DFP=${DFP:-$HOME/opt/dfp/PIC18F-K_DFP/xc8}
NAZWY=(szkielet u16_na_tekst u32_na_tekst_czesci q_na_tekst "sprintf %u" "sprintf %lu"
       "sprintf %.2f")
POTRZEBNE=("" "u16_na_tekst" "u32_na_tekst_czesci u16_na_tekst cztery_cyfry"
           "q_na_tekst zloz_z_przecinkiem u32_na_tekst_czesci u16_na_tekst cztery_cyfry potega10"
           "" "" "")
AVR="avr-gcc -mmcu=atmega328p -Os -I$W"
AVRPLIKI="rozmiar.c $W/atmega328p/start.c"
# sprintf() z biblioteki newlib prosi o pamięć funkcję _sbrk(); symbol end to początek sterty
ARM="arm-none-eabi-gcc -mcpu=cortex-m3 -mthumb -Os -ffreestanding -nostartfiles -DSTM32F103xB
     -I$CMSIS/cmsis_core/CMSIS/Core/Include -I$CMSIS/cmsis_device_f1/Include
     -T $W/bluepill/bluepill.ld -I$W -Wl,--defsym=end=_ebss --specs=nosys.specs"
ARMPLIKI="rozmiar.c $W/bluepill/start.c $W/bluepill/start_rdzenia.c $W/bluepill/wektory_irq.c"
mkdir -p $B/stc $B/pic
sdcc -mmcs51 --model-large --stack-auto -I$W -I$W/stc8h -c -o $B/stc/start.rel $W/stc8h/start.c

# SDCC 4.0 wstawia do programu wszystkie funkcje z nagłówka, także nieużywane, a funkcję
# inline dodatkowo kopiuje w każde miejsce wywołania. Dlatego dostaje kopię programu
# z nagłówkiem, w którym są tylko funkcje potrzebne wariantowi ($1), po przeróbce sed-em ($2):
# w pomiarze głównym bez słowa inline, w dodatkowym bez zmian.
stc() {
    local k=$B/stc/$1-$(echo "$2" | cksum | cut -c1-4)
    mkdir -p $k
    cp rozmiar.c $k/
    python3 $W/wytnij_funkcje.py tekst.h ${POTRZEBNE[$1]} | sed "$2" > $k/tekst.h
    sdcc -mmcs51 --model-large --stack-auto -DWARIANT=$1 -I$W -I$W/stc8h -o $k/r.ihx \
        $k/rozmiar.c $B/stc/start.rel > /dev/null 2>&1
    awk '/ROM\/EPROM\/FLASH/ { print $4 }' $k/r.mem
}
avr()  { avr-size $1 | awk 'NR == 2 { print $1 + $2 }'; }      # Flash = text + data
arm()  { arm-none-eabi-size $1 | awk 'NR == 2 { print $1 + $2 }'; }
ram()  { arm-none-eabi-size $1 | awk 'NR == 2 { print $2 + $3 }'; }    # RAM = data + bss

rozmiar() {             # $1 = numer wariantu; wypisuje cztery liczby: 8051, AVR, PIC, ARM
    local n=$1
    local s51=$(stc $n "s/^static inline /static /")
    $AVR -DWARIANT=$n -o $B/a$n.elf $AVRPLIKI
    mkdir -p $B/pic/$n
    xc8-cc -mcpu=18F45K22 -mdfp=$DFP -O1 -DWARIANT=$n -I$W -o $B/pic/$n/r.hex rozmiar.c \
        $W/pic18f45k22/start.c > $B/pic/$n/log.txt 2>&1
    local hex=$(sed -n 's/.*Program space *used *\([0-9A-F]*\)h.*/\1/p' $B/pic/$n/log.txt | head -1)
    local pic=$((16#$hex))
    $ARM --specs=nano.specs -DWARIANT=$n -o $B/b$n.elf $ARMPLIKI
    echo "$s51 $(avr $B/a$n.elf) $pic $(arm $B/b$n.elf)"
}

read S0 A0 P0 R0 <<< "$(rozmiar 0)"
printf '%-20s %8s %8s %8s %10s\n' wariant STC8H ATmega PIC18 "Blue Pill"
printf '%-20s %8d %8d %8d %10d\n' "szkielet" $S0 $A0 $P0 $R0
for n in 1 2 3 4 5 6; do
    read S A P R <<< "$(rozmiar $n)"
    printf '%-20s %8d %8d %8d %10d\n' "${NAZWY[$n]}" $((S - S0)) $((A - A0)) $((P - P0)) $((R - R0))
done

echo "STC8H, te same funkcje ze slowem inline (jak w pliku tekst.h):"
for n in 1 2 3; do
    printf '  %-20s %8d\n' "${NAZWY[$n]}" $(($(stc $n "s/^x//") - S0))
done
cp rozmiar.c $B/stc/caly.c
sdcc -mmcs51 --model-large --stack-auto -DWARIANT=1 -I. -I$W -I$W/stc8h -o $B/stc/caly.ihx \
    $B/stc/caly.c $B/stc/start.rel > /dev/null 2>&1
printf '  %-20s %8d\n' "caly plik tekst.h" \
    $(($(awk '/ROM\/EPROM\/FLASH/ { print $4 }' $B/stc/caly.mem) - S0))
echo "warianty biblioteki (przyrost pamieci programu ponad szkielet):"
$AVR -DWARIANT=4 -Wl,-u,vfprintf -lprintf_min -o $B/a4min.elf $AVRPLIKI
printf '  %-52s %6d\n' "ATmega, sprintf %u, -lprintf_min" $(($(avr $B/a4min.elf) - A0))
$AVR -DWARIANT=6 -Wl,-u,vfprintf -lprintf_flt -lm -o $B/a6flt.elf $AVRPLIKI
printf '  %-52s %6d\n' "ATmega, sprintf %.2f, -lprintf_flt -lm" $(($(avr $B/a6flt.elf) - A0))
$ARM --specs=nano.specs -u _printf_float -DWARIANT=6 -o $B/b6flt.elf $ARMPLIKI
printf '  %-52s %6d\n' "Blue Pill, sprintf %.2f, nano, -u _printf_float" \
    $(($(arm $B/b6flt.elf) - R0))
$ARM -DWARIANT=4 -o $B/b4pelna.elf $ARMPLIKI
printf '  %-52s %6d\n' "Blue Pill, sprintf %u, pelna newlib" $(($(arm $B/b4pelna.elf) - R0))
echo "Blue Pill, pamiec RAM zajeta na stale (data + bss):"
printf '  %-52s %6d\n' "szkielet" $(ram $B/b0.elf)
printf '  %-52s %6d\n' "sprintf %u, newlib-nano" $(ram $B/b4.elf)
printf '  %-52s %6d\n' "sprintf %u, pelna newlib" $(ram $B/b4pelna.elf)
