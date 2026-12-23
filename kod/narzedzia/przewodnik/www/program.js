/* Przewodnik po połączeniach – część działająca w przeglądarce.
   Dane zestawów przychodzą z serwera (/api/zestawy), stan połączenia co sekundę z /api/stan. */
'use strict';

const $ = id => document.getElementById(id);
const S = {                     // cały stan programu
  zestawy: [], zestaw: null, pokaz: false,
  sposob: null, zyla: null, obrot: false, kolejnosc: null,
  ustawione: false, krok: 0, wpiete: new Set(),
  stan: { sonda: false, napiecie: null, uklad: null, uwaga: '' }, bylo_napiecie: false,
};

/* ---------- pomocnicze ---------------------------------------------------------------------- */
const esc = t => String(t).replace(/[&<>"]/g, c => ({ '&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;' }[c]));
const przewod = id => S.zestaw.przewody.find(p => p.id === id);
const krok = () => S.zestaw.kroki[S.krok];
const par = () => S.zestaw.sprawdzarka_parametry || {};
const napiecieDobre = () => S.stan.napiecie !== null && S.stan.napiecie >= (par().napiecie_min ?? 1.6) && S.stan.napiecie <= (par().napiecie_max ?? 5.5);
const warunki = { sonda: () => S.stan.sonda, napiecie: napiecieDobre, uklad: () => napiecieDobre() && !!S.stan.uklad };

/* Stan przewodu: 'ok' (potwierdzony pomiarem), 'zle', 'wpiety' (zgłoszony, niesprawdzalny osobno), 'brak'. */
function stanPrzewodu(p) {
  if (!S.wpiete.has(p.id)) return 'brak';
  const zasilanie = p.id === 'gnd' || p.id === 'vapp';
  const oba = S.wpiete.has('gnd') && S.wpiete.has('vapp');
  if (zasilanie) {
    if (oba && napiecieDobre()) return 'ok';
    if (oba && S.bylo_napiecie && S.stan.sonda) return 'zle';
    return 'wpiety';
  }
  const wszystkie = S.zestaw.przewody.every(x => S.wpiete.has(x.id));
  return wszystkie && warunki.uklad() ? 'ok' : 'wpiety';
}

/* ---------- rysunek złącza dwurzędowego ------------------------------------------------------- */
/* Położenie pinu w widoku. Kołki, klucz u góry: rząd górny nieparzysty, pin 1 z PRAWEJ.
   Otwory wtyczki na taśmie, klucz u góry: lustro, pin 1 z LEWEJ. Obrót o 180° odwraca oba kierunki. */
function miejscePinu(nr, pary, sposob, obrot) {
  const para = Math.floor((nr - 1) / 2), nieparzysty = nr % 2 === 1;
  let kol = sposob === 'tasma' ? para : pary - 1 - para;
  let rzad = nieparzysty ? 0 : 1;
  if (obrot) { kol = pary - 1 - kol; rzad = 1 - rzad; }
  return { kol, rzad };
}

function rysujNarzedzie() {
  const z = S.zestaw.narzedzie.zlacze, pary = z.pary, R = 38, X0 = 120, Y0 = 104;
  const tasma = S.sposob === 'tasma', szer = pary * R + 2 * X0, wys = tasma ? (S.obrot ? 300 : 262) : 222;
  const teraz = krok() && krok().przewod ? przewod(krok().przewod) : null;
  const uwagi = S.zestaw.narzedzie.uwagi_do_pinow || {};
  let s = `<svg viewBox="0 0 ${szer} ${wys}" role="img" aria-label="Złącze programatora w widoku, w jakim je trzymasz">`;
  const bx = X0 - 22, bw = pary * R + 44 - R + R, by = Y0 - 30, bh = R + 60;
  const kluczU = S.obrot ? by + bh : by, kx = szer / 2 - 32;
  // obudowa
  s += `<rect x="${bx}" y="${by}" width="${bw}" height="${bh}" rx="7" fill="var(--obudowa)"/>`;
  s += `<rect x="${bx + 9}" y="${by + 9}" width="${bw - 18}" height="${bh - 18}" rx="4" fill="var(--obudowa2)"/>`;
  if (tasma) {        // garb: wystaje poza obudowę
    s += `<rect x="${kx}" y="${S.obrot ? kluczU : kluczU - 14}" width="64" height="14" rx="3" fill="var(--obudowa)"/>`;
    s += `<text x="${szer / 2}" y="${S.obrot ? kluczU + 11 : kluczU - 3}" text-anchor="middle" style="fill:#fff;font-size:10px">garb</text>`;
  } else {            // wycięcie: przerwa w ściance kołnierza
    s += `<rect x="${kx}" y="${S.obrot ? kluczU - 10 : kluczU - 1}" width="64" height="11" fill="var(--karta)"/>`;
    s += `<text x="${szer / 2}" y="${S.obrot ? kluczU - 1 : kluczU + 8}" text-anchor="middle" style="font-size:10px">wycięcie</text>`;
  }
  // piny
  let wsk = '';
  for (let nr = 1; nr <= 2 * pary; nr++) {
    const m = miejscePinu(nr, pary, S.sposob, S.obrot), cx = X0 + m.kol * R + R / 2 - R / 2 + 8, cy = Y0 + m.rzad * R;
    const p = S.zestaw.przewody.find(x => x.pin === nr), st = p ? stanPrzewodu(p) : null;
    const gora = m.rzad === 0;
    s += tasma ? `<rect x="${cx - 9}" y="${cy - 9}" width="18" height="18" rx="2" fill="var(--otwor)"/>`
               : `<rect x="${cx - 6}" y="${cy - 6}" width="12" height="12" rx="1.5" fill="var(--kolek)"/>`;
    if (!(teraz && teraz.pin === nr)) s += `<text x="${cx}" y="${gora ? by - 20 : by + bh + (S.obrot ? 28 : 15)}" text-anchor="middle" class="nrpinu"${nr === 1 ? ' style="font-weight:700;fill:var(--tekst)"' : ''}>${nr}</text>`;
    if (p && st !== 'brak') {
      s += `<circle cx="${cx}" cy="${cy}" r="12" fill="${p.kolor}" stroke="var(--karta)" stroke-width="2"/>`;
      if (st === 'ok') s += `<text x="${cx}" y="${cy + 4.5}" text-anchor="middle" style="fill:#fff;font-size:13px;font-weight:700">✓</text>`;
      if (st === 'zle') s += `<text x="${cx}" y="${cy + 4.5}" text-anchor="middle" style="fill:#fff;font-size:13px;font-weight:700">!</text>`;
    }
    if (uwagi[nr] && !p) s += `<line x1="${cx - 9}" y1="${cy - 9}" x2="${cx + 9}" y2="${cy + 9}" stroke="var(--zle)" stroke-width="2.5"/><line x1="${cx + 9}" y1="${cy - 9}" x2="${cx - 9}" y2="${cy + 9}" stroke="var(--zle)" stroke-width="2.5"/>`;
    if (teraz && teraz.pin === nr) {
      s += `<circle cx="${cx}" cy="${cy}" r="16" class="teraz-pierscien"/>`;
      const ly = gora ? by - 42 : by + bh + 52;
      wsk = `<line x1="${cx}" y1="${gora ? cy - 18 : cy + 18}" x2="${cx}" y2="${gora ? ly + 6 : ly - 16}" stroke="var(--akcent)" stroke-width="2"/>` +
            `<text x="${cx}" y="${ly}" text-anchor="${cx < 140 ? 'start' : cx > szer - 140 ? 'end' : 'middle'}" class="etykieta" style="fill:var(--akcent)">pin ${nr}: ${esc(teraz.sygnal)}</text>`;
    }
  }
  // trójkąt przy pinie 1 i czerwona żyła
  const m1 = miejscePinu(1, pary, S.sposob, S.obrot), x1 = X0 + m1.kol * R + 8, lewy = m1.kol === 0;
  const tx = lewy ? bx - 16 : bx + bw + 16, ty = Y0 + m1.rzad * R;
  s += `<path d="M ${tx + (lewy ? 9 : -9)} ${ty} l ${lewy ? -12 : 12} -7 v 14 z" fill="var(--tekst)"/>`;
  s += `<text x="${lewy ? bx - 26 : bx + bw + 26}" y="${ty + 4}" text-anchor="${lewy ? 'end' : 'start'}" class="nrpinu">pin 1</text>`;
  if (tasma) {
    const zx = lewy ? bx + 4 : bx + bw - 10, zy = by + bh + (S.obrot ? 62 : 26);
    s += `<rect x="${zx}" y="${zy}" width="6" height="34" fill="var(--zle)"/>`;
    s += `<text x="${lewy ? zx + 12 : zx - 6}" y="${zy + 30}" text-anchor="${lewy ? 'start' : 'end'}" class="nrpinu">czerwona żyła po tej stronie</text>`;
  }
  s += wsk + `</svg>`;
  $('rys-narzedzie').innerHTML = s;
  $('tytul-narzedzia').textContent = S.zestaw.narzedzie.nazwa + (tasma ? ': wtyczka na końcu taśmy' : ': złącze w obudowie');
  $('podpis-narzedzia').textContent = (tasma ? 'Widok w otwory wtyczki, garb ' : 'Widok na kołki, wycięcie ') + (S.obrot ? 'na dole' : 'u góry') +
    '. Przekreślone piny zostają wolne. Źródło rozkładu: ' + z.zrodlo + '.';
}

/* ---------- rysunek listwy jednorzędowej płytki ----------------------------------------------- */
function rysujCel() {
  const z = S.zestaw.cel.zlacze, n = S.kolejnosc.length, R = 74, X0 = 60, szer = n * R + 2 * X0, wys = 150;
  const teraz = krok() && krok().przewod ? przewod(krok().przewod) : null;
  let s = `<svg viewBox="0 0 ${szer} ${wys}" role="img" aria-label="Listwa pinów płytki">`;
  s += `<rect x="${X0 - 30}" y="26" width="${n * R + 60}" height="84" rx="6" fill="var(--laminat)"/>`;
  S.kolejnosc.forEach((et, i) => {
    const cx = X0 + i * R + R / 2, cy = 58, p = S.zestaw.przewody.find(x => x.etykieta === et), st = p ? stanPrzewodu(p) : 'brak';
    s += `<rect x="${cx - 9}" y="${cy - 9}" width="18" height="18" rx="2" fill="#11161d"/><rect x="${cx - 5}" y="${cy - 5}" width="10" height="10" fill="var(--kolek)"/>`;
    if (p && st !== 'brak') {
      s += `<circle cx="${cx}" cy="${cy}" r="12" fill="${p.kolor}" stroke="#fff" stroke-width="2"/>`;
      if (st === 'ok') s += `<text x="${cx}" y="${cy + 4.5}" text-anchor="middle" style="fill:#fff;font-size:13px;font-weight:700">✓</text>`;
      if (st === 'zle') s += `<text x="${cx}" y="${cy + 4.5}" text-anchor="middle" style="fill:#fff;font-size:13px;font-weight:700">!</text>`;
    }
    s += `<text x="${cx}" y="98" text-anchor="middle" style="fill:#fff;font-size:13px;font-weight:600">${esc(et)}</text>`;
    if (teraz && teraz.etykieta === et) {
      s += `<circle cx="${cx}" cy="${cy}" r="16" class="teraz-pierscien"/>`;
      s += `<text x="${cx}" y="16" text-anchor="middle" class="etykieta" style="fill:var(--akcent)">tutaj</text>`;
    }
  });
  s += `</svg>`;
  $('rys-cel').innerHTML = s;
  $('tytul-celu').textContent = S.zestaw.cel.nazwa + ': listwa ' + n + ' pinów';
  $('podpis-celu').textContent = z.opis + ' Kolejność ustawiasz według nadruku na swojej płytce. Źródło: ' + z.zrodlo + '.';
}

/* ---------- ustawienie: co trzymasz w ręku ---------------------------------------------------- */
function rysujUstawienie() {
  const n = S.zestaw.narzedzie, c = S.zestaw.cel.zlacze, el = $('ustawienie');
  if (S.ustawione) {
    el.innerHTML = `<b>Ustawienie:</b> ${esc(n.sposoby.find(x => x.id === S.sposob).nazwa.toLowerCase())}, klucz ${S.obrot ? 'na dole' : 'u góry'}; ` +
      `płytka: ${S.kolejnosc.map(esc).join(' · ')}. <button class="drugi" id="zmien-ustawienie">Zmień</button>`;
    $('zmien-ustawienie').onclick = () => { S.ustawione = false; rysuj(); };
    return;
  }
  let h = `<h2>Najpierw: co trzymasz w ręku?</h2><p>Od tych odpowiedzi zależy, po której stronie rysunku jest pin 1. Pomyłka w tym miejscu daje połączenie w lustrze.</p>`;
  h += `<fieldset><legend>1. Jak wpinasz przewody po stronie programatora?</legend><div class="wybory">` +
    n.sposoby.map(x => `<label><input type="radio" name="sposob" value="${x.id}" ${S.sposob === x.id ? 'checked' : ''}>${esc(x.nazwa)}<small>${esc(x.opis)}</small></label>`).join('') + `</div></fieldset>`;
  if (S.sposob === 'tasma') {
    h += `<fieldset><legend>2. Trzymasz wtyczkę otworami do siebie, garbem do góry. Po której stronie jest czerwona (wyróżniona) żyła taśmy?</legend><div class="wybory">` +
      [['lewa', 'Z lewej'], ['prawa', 'Z prawej'], ['brak', 'Taśma nie ma wyróżnionej żyły']].map(([v, t]) =>
        `<label><input type="radio" name="zyla" value="${v}" ${S.zyla === v ? 'checked' : ''}>${t}</label>`).join('') + `</div>`;
    if (S.zyla === 'lewa') h += `<div class="dobrze">Zgadza się: przy garbie u góry pin 1 jest z lewej, po stronie czerwonej żyły.</div>`;
    if (S.zyla === 'prawa') h += `<div class="ostrzezenie"><b>To się nie zgadza z typową taśmą.</b> Przy garbie u góry i widoku w otwory czerwona żyła powinna być z lewej. ` +
      `Sprawdź, czy na pewno patrzysz w otwory (a nie od strony taśmy) i czy garb jest u góry. Poszukaj też małego trójkąta na wtyczce: wskazuje pin 1. ` +
      `Jeżeli trójkąt jest z prawej, taśma jest zaciśnięta nietypowo i rysunek poniżej jej nie dotyczy: wepnij przewody wprost w programator.</div>`;
    if (S.zyla === 'brak') h += `<div class="uwaga">Bez czerwonej żyły zostają dwa znaki: garb i trójkąt na wtyczce. Sprawdź oba z rysunkiem.</div>`;
    h += `</fieldset>`;
  }
  h += `<fieldset><legend>${S.sposob === 'tasma' ? '3' : '2'}. Jak leży złącze?</legend><div class="wybory">` +
    [[false, 'Klucz u góry', 'zalecane'], [true, 'Klucz na dole', 'rysunek obróci się o 180°']].map(([v, t, o]) =>
      `<label><input type="radio" name="obrot" value="${v}" ${S.obrot === v ? 'checked' : ''}>${t}<small>${o}</small></label>`).join('') + `</div></fieldset>`;
  h += `<fieldset><legend>${S.sposob === 'tasma' ? '4' : '3'}. Napisy przy listwie na płytce, od lewej do prawej</legend><div class="wybory">` +
    S.kolejnosc.map((et, i) => `<select data-poz="${i}" aria-label="Pin ${i + 1}">` +
      c.etykiety.map(e => `<option ${e === et ? 'selected' : ''}>${esc(e)}</option>`).join('') + `</select>`).join('') +
    `<button class="drugi" id="odwroc">Odwróć kolejność</button></div>` +
    `<p class="podpis">Na płytce napisy bywają skrócone: ${Object.entries(c.inne_napisy || {}).map(([k, v]) => `${esc(k)} = ${esc(v)}`).join('; ')}.</p></fieldset>`;
  const powt = new Set(S.kolejnosc).size !== S.kolejnosc.length;
  if (powt) h += `<div class="ostrzezenie">Ten sam napis jest wybrany dwa razy.</div>`;
  const gotowe = S.sposob && (S.sposob !== 'tasma' || (S.zyla && S.zyla !== 'prawa')) && !powt;
  h += `<p><b>Porównaj rysunek poniżej z tym, co trzymasz:</b> klucz, trójkąt${S.sposob === 'tasma' ? ', czerwona żyła' : ''}.</p>` +
    `<button id="zatwierdz" ${gotowe ? '' : 'disabled'}>Rysunek zgadza się, zaczynam</button>`;
  el.innerHTML = h;
  el.querySelectorAll('input[name=sposob]').forEach(i => i.onchange = () => { S.sposob = i.value; rysuj(); });
  el.querySelectorAll('input[name=zyla]').forEach(i => i.onchange = () => { S.zyla = i.value; rysuj(); });
  el.querySelectorAll('input[name=obrot]').forEach(i => i.onchange = () => { S.obrot = i.value === 'true'; rysuj(); });
  el.querySelectorAll('select[data-poz]').forEach(sl => sl.onchange = () => { S.kolejnosc[+sl.dataset.poz] = sl.value; rysuj(); });
  $('odwroc').onclick = () => { S.kolejnosc.reverse(); rysuj(); };
  $('zatwierdz').onclick = () => { S.ustawione = true; rysuj(); };
}

/* ---------- kroki, polecenie, stan ------------------------------------------------------------ */
function rysujKroki() {
  $('kroki').innerHTML = `<ol>` + [{ tytul: 'Ustawienie' }, ...S.zestaw.kroki].map((k, i) => {
    const kl = !S.ustawione ? (i === 0 ? 'teraz' : '') : (i - 1 < S.krok ? 'zrobione' : i - 1 === S.krok ? 'teraz' : '');
    return `<li class="${i === 0 && S.ustawione ? 'zrobione' : kl}"><span class="nr">${kl === 'zrobione' || (i === 0 && S.ustawione) ? '✓' : i + 1}</span>${esc(k.tytul)}</li>`;
  }).join('') + `</ol>`;
}

function rysujPolecenie() {
  const el = $('polecenie');
  if (!S.ustawione) { el.innerHTML = `<h3>Polecenie</h3><p class="podpis">Pojawi się po zatwierdzeniu ustawienia.</p>`; return; }
  const k = krok(), p = k.przewod ? przewod(k.przewod) : null, ostatni = S.krok === S.zestaw.kroki.length - 1;
  const spelniony = !k.warunek || warunki[k.warunek]();
  const bezSprawdzania = S.stan.brak_narzedzia;
  let h = `<h3>Krok ${S.krok + 2}: ${esc(k.tytul)}</h3>`;
  if (p) h += `<p class="pin"><span style="color:${p.kolor}">●</span> pin ${p.pin} → ${esc(p.etykieta)}</p><p class="podpis">${esc(p.sygnal)}: ${esc(p.nazwa)}</p>`;
  h += `<p>${esc(k.tresc)}</p>`;
  if (k.ostrzezenie) h += `<div class="ostrzezenie">${esc(k.ostrzezenie)}</div>`;
  if (k.pewnosc) h += `<div class="uwaga">${esc(k.pewnosc)}</div>`;
  if (k.warunek) {
    const wpiety = !p || S.wpiete.has(p.id);
    if (spelniony && wpiety) h += `<div class="dobrze"><b>Potwierdzone:</b> ${esc(k.warunek_opis)}.</div>`;
    else if (wpiety && !bezSprawdzania) h += `<div class="uwaga"><b>Czekam:</b> ${esc(k.warunek_opis)}.<br>${esc(k.gdy_nie)}</div>`;
  }
  h += `<div class="przyciski">`;
  if (p && !S.wpiete.has(p.id)) h += `<button id="wpiete">Wpięte</button>`;
  else if (!ostatni) h += `<button id="dalej" ${spelniony || bezSprawdzania ? '' : 'disabled'}>Dalej</button>` +
    (k.warunek && !spelniony && !bezSprawdzania ? `<button class="drugi" id="pomin">Pomiń sprawdzenie</button>` : '');
  h += `<button class="drugi" id="wstecz">Wstecz</button>`;
  if (ostatni) h += `<button class="drugi" id="odnowa">Od nowa</button>`;
  h += `</div>`;
  el.innerHTML = h;
  if ($('wpiete')) $('wpiete').onclick = () => { S.wpiete.add(p.id); if (!k.warunek) S.krok++; rysuj(); };
  if ($('dalej')) $('dalej').onclick = () => { S.krok++; rysuj(); };
  if ($('pomin')) $('pomin').onclick = () => { if (confirm('Pominąć sprawdzenie? Program nie będzie wiedział, czy ten przewód jest dobrze wpięty.')) { S.krok++; rysuj(); } };
  $('wstecz').onclick = () => {
    if (p && S.wpiete.has(p.id)) S.wpiete.delete(p.id);
    else if (S.krok > 0) { S.krok--; const pp = krok().przewod; if (pp) S.wpiete.delete(pp); }
    else S.ustawione = false;
    rysuj();
  };
  if ($('odnowa')) $('odnowa').onclick = () => { S.krok = 0; S.wpiete.clear(); S.bylo_napiecie = false; S.ustawione = false; rysuj(); };
}

function rysujStan() {
  const st = S.stan, u = st.napiecie;
  const zn = (ok, brak) => `<span class="znak ${brak ? 'brak' : ok ? 'ok' : 'czeka'}">${brak ? '–' : ok ? '✓' : '…'}</span>`;
  let h = `<h3>Stan połączenia <small class="podpis">(odświeżany co sekundę)</small></h3>`;
  if (st.brak_narzedzia) h += `<div class="uwaga">${esc(st.uwaga)}</div>`;
  h += `<div class="wiersz"><span>Programator</span><span>${zn(st.sonda)} ${st.sonda ? 'widoczny' : 'niewidoczny'}</span></div>`;
  h += `<div class="wiersz"><span>Napięcie płytki</span><span class="napiecie" style="color:${u === null ? 'var(--cichy)' : napiecieDobre() ? 'var(--ok)' : 'var(--zle)'}">${u === null ? '–' : u.toFixed(2).replace('.', ',') + ' V'}</span></div>`;
  h += `<div class="wiersz"><span>Układ</span><span>${zn(!!st.uklad, !st.sonda)} ${st.uklad ? esc(st.uklad) : 'brak odpowiedzi'}</span></div>`;
  if (st.uwaga && !st.brak_narzedzia) h += `<p class="podpis">${esc(st.uwaga)}</p>`;
  if (S.ustawione && S.bylo_napiecie && !napiecieDobre() && st.sonda) h += `<div class="ostrzezenie"><b>Napięcie zniknęło.</b> Sprawdź diodę zasilania płytki. Jeśli nie świeci, odłącz zasilanie płytki.</div>`;
  if (S.pokaz) h += `<div class="pokaz">Tryb pokazowy: ` + ['brak programatora', 'programator, 0 V', 'napięcie 3,27 V', 'układ odpowiada'].map((t, i) =>
    `<button class="drugi" data-poziom="${i}">${t}</button>`).join('') + `</div>`;
  $('stan').innerHTML = h;
  $('stan').querySelectorAll('button[data-poziom]').forEach(b => b.onclick = async () => { await fetch('/api/udawaj?poziom=' + b.dataset.poziom); odswiez(); });
}

function rysujPrzewody() {
  const opis = { ok: ['ok', '✓', 'potwierdzony'], zle: ['zle', '!', 'błąd'], wpiety: ['czeka', '●', 'wpięty, czeka na potwierdzenie'], brak: ['brak', '–', 'do wpięcia'] };
  $('przewody').innerHTML = `<h3>Przewody</h3><ul>` + S.zestaw.przewody.map(p => {
    const [kl, zn, t] = opis[stanPrzewodu(p)];
    return `<li><span class="kolor" style="background:${p.kolor}"></span><span class="kto">pin ${p.pin} → ${esc(p.etykieta)}<br><small>${t}</small></span><span class="znak ${kl}">${zn}</span></li>`;
  }).join('') + `</ul><p class="podpis">Kolory na rysunku oznaczają sygnały. Twoje przewody mogą mieć dowolne kolory.</p>`;
}

function rysuj() {
  rysujKroki(); rysujUstawienie(); rysujPolecenie(); rysujStan(); rysujPrzewody();
  $('rysunki').style.display = S.sposob ? '' : 'none';
  if (S.sposob) { rysujNarzedzie(); rysujCel(); }
}

/* ---------- odświeżanie stanu z serwera ------------------------------------------------------- */
let poprzedni = '';
async function odswiez() {
  try {
    const o = await fetch('/api/stan?zestaw=' + encodeURIComponent(S.zestaw.id));
    S.stan = await o.json();
  } catch (e) {
    S.stan = { sonda: false, napiecie: null, uklad: null, uwaga: 'Brak połączenia z programem przewodnik.py. Uruchom go ponownie.' };
  }
  if (napiecieDobre() && S.wpiete.has('vapp')) S.bylo_napiecie = true;
  const klucz = JSON.stringify([S.stan.sonda, S.stan.napiecie, S.stan.uklad, S.stan.uwaga, S.stan.brak_narzedzia]);
  if (klucz === poprzedni) return;           // nic się nie zmieniło: nie przerysowuj, żeby nie zrywać animacji i wyborów
  poprzedni = klucz;
  rysujStan(); rysujPrzewody(); rysujKroki();
  if (S.ustawione) { rysujPolecenie(); rysujNarzedzie(); rysujCel(); }
}

function wybierzZestaw(id) {
  S.zestaw = S.zestawy.find(z => z.id === id) || S.zestawy[0];
  Object.assign(S, { sposob: null, zyla: null, obrot: false, ustawione: false, krok: 0, wpiete: new Set(), bylo_napiecie: false });
  S.kolejnosc = [...S.zestaw.cel.zlacze.kolejnosci[0]];
  $('podtytul').textContent = S.zestaw.opis;
  $('zrodla').innerHTML = S.zestaw.zrodla.map(z => `<li>${esc(z)}</li>`).join('');
  poprzedni = '';
  rysuj(); odswiez();
}

(async function start() {
  const d = await (await fetch('/api/zestawy')).json();
  S.zestawy = d.zestawy; S.pokaz = d.pokaz;
  $('wybor-zestawu').innerHTML = S.zestawy.map(z => `<option value="${z.id}">${esc(z.tytul)}</option>`).join('');
  $('wybor-zestawu').onchange = e => wybierzZestaw(e.target.value);
  $('przycisk-pomoc').onclick = () => { $('pomoc').hidden = false; };
  $('zamknij-pomoc').onclick = () => { $('pomoc').hidden = true; };
  $('pomoc').onclick = e => { if (e.target.id === 'pomoc') $('pomoc').hidden = true; };
  document.addEventListener('keydown', e => { if (e.key === 'Escape') $('pomoc').hidden = true; });
  wybierzZestaw(S.zestawy[0].id);
  /* Adres może wskazać stan początkowy, np. #sposob=tasma&zyla=lewa&krok=2 (do zakładek i do testów). */
  const h = new URLSearchParams(location.hash.slice(1));
  if (h.get('sposob')) {
    S.sposob = h.get('sposob'); S.zyla = h.get('zyla') || 'lewa'; S.obrot = h.get('obrot') === '1';
    if (h.get('krok') !== null) {
      S.ustawione = true; S.krok = Math.min(+h.get('krok'), S.zestaw.kroki.length - 1);
      S.zestaw.kroki.slice(0, S.krok + (h.get('wpiete') === '1' ? 1 : 0)).forEach(k => k.przewod && S.wpiete.add(k.przewod));
    }
    rysuj();
  }
  setInterval(odswiez, 1000);
})();
