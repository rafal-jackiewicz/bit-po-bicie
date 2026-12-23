# Przewodnik po połączeniach

Program prowadzi pin po pinie przy łączeniu programatora z płytką. Rysuje złącze tak, jak je trzymasz
(kołki czy otwory, klucz u góry czy na dole, strona czerwonej żyły taśmy), wskazuje kolejny pin
i co sekundę pyta programator, co widzi: czy jest napięcie układu i czy układ odpowiada.

Dodatek do książki „Bit po bicie. Matematyka i programowanie mikrokontrolerów" (Dodatek K).

## Uruchomienie

```sh
python3 przewodnik.py            # otwiera przeglądarkę na http://127.0.0.1:8737
python3 przewodnik.py --pokaz    # bez sprzętu: stan połączenia ustawiasz przyciskami
```

Wymagania: Python 3.8 lub nowszy, przeglądarka. Żadnych dodatkowych bibliotek.
Sprawdzanie połączenia z ST-LINK wymaga programu `openocd` (instalacja: Dodatek I książki).
Bez niego program pokazuje połączenia, ale ich nie sprawdza.

Program działa wyłącznie na Twoim komputerze: serwer słucha tylko pod adresem 127.0.0.1 i niczego nie wysyła do sieci.
Cała pomoc jest w programie, pod przyciskiem „Pomoc".

## Co jest sprawdzane

Sam programator nie widzi pojedynczych przewodów. Widzi dwa zdarzenia:

| Zdarzenie | Co potwierdza |
|---|---|
| napięcie układu w dopuszczalnym zakresie | masę i przewód pomiaru napięcia |
| odczytany identyfikator układu | dodatkowo zegar i dane |

Przewód jest oznaczany jako potwierdzony tylko po takim pomiarze. Pozostałe mają stan „wpięty, czeka na potwierdzenie".

## Zestawy

| Plik | Połączenie | Sprawdzone na sprzęcie |
|---|---|---|
| `dane/stlink-v2-bluepill.json` | ST-LINK/V2 (oryginalny, 20 pinów) → Blue Pill, SWD | tak |

Nowy zestaw to nowy plik JSON w katalogu `dane`: opis złącza narzędzia, listwy płytki, przewodów i kroków.
Rozkłady pinów pochodzą z dokumentacji producentów; źródło jest podane w każdym pliku i w programie.

## Pliki

- `przewodnik.py` – serwer lokalny i sprawdzanie połączenia (wywołuje `openocd`)
- `www/` – strona: rysunki złącz, kroki, pomoc
- `dane/` – zestawy połączeń
