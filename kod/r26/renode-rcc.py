# -*- coding: utf-8 -*-
# Rozdział 26: uproszczony model bloku RCC układu STM32F103 dla symulatora Renode.
# Standardowy opis platformy nie zawiera RCC, więc przełączenie zegara nigdy się w nim nie udaje.
# Model robi trzy rzeczy: flagi gotowości w CR nadążają za bitami włączenia, pole SWS w CFGR
# powtarza pole SW, a bit RMVF kasuje flagi przyczyny resetu w CSR.
# Użycie w monitorze Renode, po wczytaniu platformy:
#   machine PyDevFromFile @kod/r26/renode-rcc.py 0x40021000 0x400 True "rcc"
if request.isInit:
    rej = {0x00: 0x00000083, 0x04: 0x00000000, 0x24: 0x0C000000}
elif request.isRead:
    request.value = rej.get(request.offset, 0)
elif request.isWrite:
    w = request.value
    if request.offset == 0x00:
        w &= ~0x02020002
        if w & 0x00000001:
            w |= 0x00000002         # HSION -> HSIRDY
        if w & 0x00010000:
            w |= 0x00020000         # HSEON -> HSERDY
        if w & 0x01000000:
            w |= 0x02000000         # PLLON -> PLLRDY
    elif request.offset == 0x04:
        w = (w & ~0x0000000C) | ((w & 0x00000003) << 2)
    elif request.offset == 0x24:
        if w & 0x01000000:
            w &= 0x00000001         # RMVF: zostaje tylko bit LSION
    rej[request.offset] = w
