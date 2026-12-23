#!/bin/bash
# Rozdział 50.8: zajętość pamięci programu termostat (z prawdziwą warstwą sprzętową)
# na czterech układach. Czyta wyniki polecenia make, więc najpierw:  make
# Użycie:  ./rozmiary.sh        (z katalogu kod/r50)
B=build
DFP=${DFP:-$HOME/opt/dfp/PIC18F-K_DFP/xc8}
mem=$B/stc8h/termostat.mem
s_flash=$(awk '/ROM\/EPROM\/FLASH/ { print $4; exit }' $mem)
s_xram=$(awk '/EXTERNAL RAM/ { print $5; exit }' $mem)
# pamięć wewnętrzna 8051: wszystko poniżej początku stosu, bez 8 rejestrów banku 0
s_iram=$(( $(sed -n 's/^Stack starts at: 0x\([0-9a-f]*\).*/0x\1/p' $mem) - 8 ))
read a_text a_data a_bss _ <<< "$(avr-size $B/atmega328p/termostat.elf | sed -n 2p)"
read r_text r_data r_bss _ <<< "$(arm-none-eabi-size $B/bluepill/termostat.elf | sed -n 2p)"
# XC8 wypisuje zajętość tylko podczas budowania: budujemy jeszcze raz do katalogu pomocniczego
mkdir -p $B/rozmiary
xc8-cc -mcpu=18F45K22 -mdfp=$DFP -O1 -I. -I../wspolne -I../r36 -I../r42 -I../r43 -I../r44 \
    -I../r46 -I../r48 -o $B/rozmiary/t.hex termostat.c sprzet/pic18f45k22.c \
    ../wspolne/pic18f45k22/start.c ../wspolne/pic18f45k22/tyk.c > $B/rozmiary/log.txt 2>&1
p_flash=$((16#$(sed -n 's/.*Program space *used *\([0-9A-F]*\)h.*/\1/p' $B/rozmiary/log.txt)))
p_ram=$((16#$(sed -n 's/.*Data space *used *\([0-9A-F]*\)h.*/\1/p' $B/rozmiary/log.txt)))
printf '%-14s %8s %8s\n' uklad "Flash [B]" "RAM [B]"
printf '%-14s %8d %8d\n' STC8H8K64U  $s_flash $((s_xram + s_iram))
printf '%-14s %8d %8d\n' ATmega328P  $((a_text + a_data)) $((a_data + a_bss))
printf '%-14s %8d %8d\n' PIC18F45K22 $p_flash $p_ram
printf '%-14s %8d %8d\n' "Blue Pill" $((r_text + r_data)) $((r_data + r_bss))
echo "RAM bez stosu. STC8H: $s_xram B w pamieci xdata i $s_iram B w pamieci wewnetrznej."
