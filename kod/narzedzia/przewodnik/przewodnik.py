#!/usr/bin/env python3
"""Przewodnik po połączeniach: prowadzi pin po pinie przy łączeniu programatora z płytką
i sprawdza na bieżąco to, co da się sprawdzić samym programatorem.

Uruchomienie:   python3 przewodnik.py            (otwiera przeglądarkę na http://127.0.0.1:8737)
                python3 przewodnik.py --pokaz    (bez sprzętu: stan połączenia ustawiasz przyciskami)

Program działa wyłącznie lokalnie i potrzebuje tylko Pythona 3. Do sprawdzania połączenia
z ST-LINK używa programu openocd (instalacja: Dodatek I książki). Pomoc jest w samym programie.

Dodatek do książki „Bit po bicie. Matematyka i programowanie mikrokontrolerów".
"""
import argparse, glob, json, os, re, shutil, subprocess, threading, time, webbrowser
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from urllib.parse import urlparse, parse_qs

TU = os.path.dirname(os.path.abspath(__file__))
UKLADY_STM32 = {0x410: "STM32F1, 64 lub 128 KB (medium-density)", 0x412: "STM32F1 low-density",
                0x414: "STM32F1 high-density", 0x411: "STM32F2", 0x413: "STM32F405/407",
                0x431: "STM32F411", 0x423: "STM32F401xB/C", 0x433: "STM32F401xD/E"}

def zestawy():
    w = []
    for p in sorted(glob.glob(os.path.join(TU, 'dane', '*.json'))):
        with open(p, encoding='utf-8') as f:
            w.append(json.load(f))
    return w

# ---------- sprawdzarki: co o połączeniu wie programator ------------------------------------------
# Każda zwraca słownik: sonda (bool), napiecie (V albo None), uklad (tekst albo None), uwaga (tekst).

def sprawdz_stlink(par):
    if not shutil.which('openocd'):
        return {'sonda': False, 'napiecie': None, 'uklad': None, 'brak_narzedzia': True,
                'uwaga': 'Brak programu openocd. Bez niego przewodnik pokazuje połączenia, ale ich nie sprawdza.'}
    try:
        o = subprocess.run(['openocd', '-f', 'interface/stlink.cfg', '-c', 'transport select hla_swd',
                            '-f', par.get('cel', 'target/stm32f1x.cfg'),
                            '-c', 'init', '-c', 'mdw 0xE0042000', '-c', 'shutdown'],
                           capture_output=True, text=True, timeout=8)
        s = o.stdout + o.stderr
    except subprocess.TimeoutExpired:
        return {'sonda': True, 'napiecie': None, 'uklad': None, 'uwaga': 'Programator nie odpowiedział w porę.'}
    m = re.search(r'Target voltage: ([0-9.]+)', s)
    if not m:
        zajety = 'LIBUSB_ERROR_BUSY' in s or 'already in use' in s
        return {'sonda': zajety, 'napiecie': None, 'uklad': None,
                'uwaga': 'Programator jest zajęty przez inny program.' if zajety else ''}
    u = float(m.group(1))
    w = {'sonda': True, 'napiecie': round(u, 2), 'uklad': None, 'uwaga': ''}
    m = re.search(r'0xe0042000: ([0-9a-f]{8})', s)
    if m and int(m.group(1), 16) not in (0, 0xFFFFFFFF):
        kod = int(m.group(1), 16) & 0xFFF
        w['uklad'] = '%s (identyfikator 0x%03X)' % (UKLADY_STM32.get(kod, 'układ STM32'), kod)
    elif 'hardware has' in s:
        w['uklad'] = 'rdzeń Cortex-M odpowiada'
    return w

SPRAWDZARKI = {'stlink': sprawdz_stlink}

class Stan:
    """Stan połączenia odświeżany w tle, żeby strona dostawała odpowiedź od razu."""
    def __init__(self, pokaz):
        self.pokaz = pokaz
        self.zamek = threading.Lock()
        self.zestaw = None
        self.wynik = {'sonda': False, 'napiecie': None, 'uklad': None, 'uwaga': '', 'czas': 0}
        self.udawany = {'sonda': False, 'napiecie': None, 'uklad': None, 'uwaga': 'tryb pokazowy'}
        if not pokaz:
            threading.Thread(target=self.petla, daemon=True).start()

    def petla(self):
        while True:
            z = self.zestaw
            if z and time.time() - self.ostatnie_pytanie < 10:      # nie zajmuj programatora, gdy nikt nie patrzy
                f = SPRAWDZARKI.get(z.get('sprawdzarka'))
                if f:
                    w = f(z.get('sprawdzarka_parametry', {}))
                    w['czas'] = time.time()
                    with self.zamek:
                        self.wynik = w
            time.sleep(1.0)

    ostatnie_pytanie = 0.0

    def podaj(self, zestaw):
        self.zestaw = zestaw
        self.ostatnie_pytanie = time.time()
        if self.pokaz:
            return dict(self.udawany, pokaz=True, czas=time.time())
        with self.zamek:
            return dict(self.wynik, wiek=round(time.time() - self.wynik['czas'], 1) if self.wynik['czas'] else None)

class Obsluga(BaseHTTPRequestHandler):
    stan = None
    def log_message(self, *a):
        pass
    def wyslij(self, kod, typ, tresc):
        self.send_response(kod)
        self.send_header('Content-Type', typ)
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Content-Length', str(len(tresc)))
        self.end_headers()
        self.wfile.write(tresc)
    def do_GET(self):
        u = urlparse(self.path); q = parse_qs(u.query)
        if u.path == '/api/zestawy':
            return self.wyslij(200, 'application/json; charset=utf-8',
                               json.dumps({'zestawy': zestawy(), 'pokaz': self.stan.pokaz}, ensure_ascii=False).encode())
        if u.path == '/api/stan':
            z = next((x for x in zestawy() if x['id'] == q.get('zestaw', [''])[0]), None)
            return self.wyslij(200, 'application/json; charset=utf-8', json.dumps(self.stan.podaj(z), ensure_ascii=False).encode())
        if u.path == '/api/udawaj' and self.stan.pokaz:
            p = q.get('poziom', ['0'])[0]
            self.stan.udawany = {'0': {'sonda': False, 'napiecie': None, 'uklad': None},
                                 '1': {'sonda': True, 'napiecie': 0.0, 'uklad': None},
                                 '2': {'sonda': True, 'napiecie': 3.27, 'uklad': None},
                                 '3': {'sonda': True, 'napiecie': 3.27, 'uklad': 'STM32F1, 64 lub 128 KB (identyfikator 0x410)'}}.get(p, self.stan.udawany)
            self.stan.udawany['uwaga'] = 'tryb pokazowy'
            return self.wyslij(200, 'application/json', b'{}')
        plik = {'/': 'index.html'}.get(u.path, u.path.lstrip('/'))
        sciezka = os.path.normpath(os.path.join(TU, 'www', plik))
        if not sciezka.startswith(os.path.join(TU, 'www')) or not os.path.isfile(sciezka):
            return self.wyslij(404, 'text/plain; charset=utf-8', 'Nie ma takiej strony.'.encode())
        typ = {'.html': 'text/html; charset=utf-8', '.js': 'text/javascript; charset=utf-8',
               '.css': 'text/css; charset=utf-8', '.svg': 'image/svg+xml'}.get(os.path.splitext(sciezka)[1], 'application/octet-stream')
        with open(sciezka, 'rb') as f:
            self.wyslij(200, typ, f.read())

def main():
    a = argparse.ArgumentParser(description='Przewodnik po połączeniach programatora z płytką.')
    a.add_argument('--port', type=int, default=8737)
    a.add_argument('--pokaz', action='store_true', help='tryb pokazowy: bez sprzętu, stan ustawiany przyciskami')
    a.add_argument('--bez-przegladarki', action='store_true', help='nie otwieraj przeglądarki')
    w = a.parse_args()
    Obsluga.stan = Stan(w.pokaz)
    serwer = ThreadingHTTPServer(('127.0.0.1', w.port), Obsluga)
    adres = 'http://127.0.0.1:%d/' % w.port
    print('Przewodnik po połączeniach działa pod adresem %s (Ctrl+C kończy).' % adres)
    if not w.bez_przegladarki:
        threading.Timer(0.5, lambda: webbrowser.open(adres)).start()
    try:
        serwer.serve_forever()
    except KeyboardInterrupt:
        print()

if __name__ == '__main__':
    main()
