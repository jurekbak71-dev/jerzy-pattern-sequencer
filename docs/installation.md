# Jerzy FLstoodio v0.7.0 — ARM64 dla MPC One G2 / OS 3.11

Wersja testowa. Oddzielny identyfikator JrP7; wcześniejsza 0.6.0 pozostaje bez zmian.
Nie uruchamiaj obu wersji naraz: mają te same porty Jerzy A/B.

1. Włącz External Plugin Support w Preferences > Enhancements.
2. Rozpakuj ZIP na nośnik, zachowując katalog VST2 Plugins w katalogu głównym.
3. Uruchom MPC ponownie, wybierz Jerzy FLstoodio v0.7.0 w External Plugins.
4. W Preferences > MIDI włącz Track dla Jerzy A/B. Na ścieżkach odbiorczych
   wybierz właściwy port i kanał oraz Monitor In. Wyłącz wejście własnych
   portów na ścieżce FLstoodio, żeby uniknąć pętli MIDI.

## Zakładki

- STEP SEQ: 32 kroki w 4 rzędach po 8. Górna część kwadratu włącza lub
  wyłącza nutę (zielona dioda = nuta, szara = pauza); dolna, niebieska,
  wybiera pitch (przeciągnij/dwuklik). Pattern wybiera pattern typu Step;
  + PATTERN dodaje pusty pattern i przydziela wspólny numer P.
  Port, Channel, Steps, Velocity, Swing, Chance, Mute są niezależne.
- SONG: 8 widocznych rzędów wyjściowych, 8 kolumn taktów. Port A/B
  i grupa 1–8 / 9–16 dają 32 trasy. Bar range przewija o 8 taktów.
  Place pattern wybiera numer P z obu edytorów. Dotknij pustej komórki
  w rzędzie odpowiadającym portowi/kanałowi patternu, aby umieścić jego
  pełną długość. Dotknięcie zajętej komórki usuwa cały klip.
  Nakładające się klipy na tej samej trasie są blokowane podczas dodawania.
  Późniejsza zmiana routingu/długości patternu wpływa na wszystkie jego klipy.
- PIANO: 12 chromatycznych kolumn, 8 rzędów czasu. Octave i Time page
  przewijają. Grid od 1/4 do 1/32, Length to liczba komórek długości nuty.
  Dotknij komórki, aby dodać nutę; ponowne dotknięcie (również jej podtrzymania)
  usuwa ją. Możesz wstawiać kilka nut w rzędzie. Bars ustala długość;
  skrócenie usuwa/przycina nuty poza końcem. + PATTERN dodaje pusty pattern.
- SETTINGS: Transpose, Live Thru, Live Port/Channel, wybór patternu do eksportu
  i kopiowania, Export Bars (Full lub 1–16), SAVE i COPY. Eksport .mpcpattern
  na ten sam nośnik w Jerzy Exports; najpierw zatrzymaj transport.
  Wczytaj plik ręcznie przez Browser do pustej ścieżki GRID.

Na każdej stronie edytora znajduje się Enable i przycisk trybu STEP PLAY /
SONG PLAY / PIANO PLAY. Wybierz tryb jawnie: samo przejście do zakładki nie
zmienia transportu. PLAY/STOP i tempo pochodzą z MPC; metryka aranżacji 4/4.
Panic zatrzymuje MIDI. Wyłącz Panic, aby kontynuować. Live Thru ma priorytet
nad odtwarzaniem sekwencera; wyłącz go, aby wrócić do aranżacji.
Wersja ma 128 patternów łącznie, do 4096 taktów, 16384 nut na pattern Piano,
4096 klipów. Bufory i zakres czasu ograniczono ze względów bezpieczeństwa.
Nie ma automatycznego wykrywania nazw instrumentów MPC: etykiety A:1...B:16.
Nie ma bezpośredniego WRITE TO GRID, drag & drop ani niezależnego BPM.
Patterny startują puste; poprzednie projekty 0.6.0 nie migrują automatycznie.
