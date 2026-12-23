#!/bin/sh
# Sprawdza, które narzędzia używane w książce są zainstalowane (Dodatek I).
# Użycie: kod/narzedzia/sprawdz.sh
CMSIS="${CMSIS:-$HOME/opt/cmsis}"
DFP="${DFP:-$HOME/opt/dfp/PIC18F-K_DFP/xc8}"
MDB="${MDB:-$(ls -d /opt/microchip/mplabx/v*/mplab_platform/bin/mdb.sh 2>/dev/null | tail -n 1)}"

brak=0
program() {   # program <rodzina> <polecenie> <do czego służy>
    if command -v "$2" >/dev/null 2>&1; then
        printf '  OK    %-9s %-20s %s\n' "$1" "$2" "$3"
    else
        printf '  BRAK  %-9s %-20s %s\n' "$1" "$2" "$3"; brak=$((brak + 1))
    fi
}
plik() {      # plik <rodzina> <ścieżka> <do czego służy>
    if [ -e "$2" ]; then
        printf '  OK    %-9s %-20s %s\n' "$1" "$(basename "$2")" "$3"
    else
        printf '  BRAK  %-9s %-20s %s (szukano: %s)\n' "$1" "$(basename "$2")" "$3" "$2"; brak=$((brak + 1))
    fi
}

echo "Wspólne"
program wszystkie make                "budowanie przykładów"
program wszystkie gcc                 "programy dla komputera PC"
echo "8051"
program 8051  sdcc                    "kompilator"
program 8051  s51                     "symulator"
program 8051  sdobjcopy               "zamiana formatu pliku (CH552)"
program 8051  stcgal                  "wgrywanie na STC8H"
program 8051  ch55xtool               "wgrywanie na CH552"
echo "AVR"
program AVR   avr-gcc                 "kompilator"
plik    AVR   /usr/lib/avr/include/avr/io.h "biblioteka avr-libc"
program AVR   avrdude                 "wgrywanie"
program AVR   simavr                  "symulator"
plik    AVR   /usr/include/simavr/sim_avr.h "biblioteka symulatora (narzędzie avr_slad)"
echo "PIC"
program PIC   xc8-cc                  "kompilator"
plik    PIC   "$DFP/pic/include/proc/pic18f45k22.h" "pakiet układów PIC18F-K"
plik    PIC   "${MDB:-/opt/microchip/mplabx/mdb.sh}" "symulator MPLAB X"
echo "STM32"
program STM32 arm-none-eabi-gcc       "kompilator"
plik    STM32 "$CMSIS/cmsis_core/CMSIS/Core/Include/core_cm3.h" "CMSIS: rdzeń"
plik    STM32 "$CMSIS/cmsis_device_f1/Include/stm32f103xb.h"    "CMSIS: rejestry STM32F1"
program STM32 st-flash                "wgrywanie"
program STM32 renode                  "symulator"

echo
if [ "$brak" -eq 0 ]; then
    echo "Wszystko jest na miejscu."
else
    echo "Brakujących elementów: $brak. Do pracy z jedną rodziną wystarczą wiersze tej rodziny."
fi
if ! id -nG | grep -qw dialout; then
    echo "Uwaga: konto nie należy do grupy dialout, porty szeregowe będą niedostępne (Dodatek I.6)."
fi
