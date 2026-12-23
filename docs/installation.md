# Jerzy FLstoodio v0.6.0 — ARM64 dla MPC One G2 / OS 3.11

Wersja eksperymentalna. Nowa nazwa oraz ID JrP5: nie zastępuje Jerzy MIDI Live.
Nie uruchamiaj dwóch instancji starych i nowych wtyczek jednocześnie podczas
testu MIDI (nazwy portów są zachowane).

1. Włącz External Plugin Support w Preferences > Enhancements (Beta).
2. Rozpakuj zawartość ZIP na kartę SD lub dysk USB. Katalog VST2 Plugins musi
   znajdować się w katalogu głównym nośnika.
3. Uruchom ponownie MPC i w pustym projekcie wybierz instrument
   **Jerzy FLstoodio v0.6.0** w External Plugins.
4. Pat A / Pat B: ustaw nuty (Rest to pauza), długość pętli, velocity, port i kanał.
5. Export: ustaw Export Pattern na A lub B, Export Bars na 1–16 (4/4).
   Zatrzymaj transport, przełącz Save Pattern OFF, następnie ON.
   Status Saved oznacza zapis pliku na nośniku, z którego załadowano bibliotekę.
   Przed kolejnym zapisem przełącz OFF. Empty = brak nut; No path = nierozpoznana
   ścieżka biblioteki/nośnika; IO error = błąd zapisu; STOP first = zatrzymaj transport.
6. W Browser wybierz ten sam nośnik, folder Jerzy Exports, najnowszy plik
   Jerzy-A-...mpcpattern albo Jerzy-B-...mpcpattern. Wczytaj do **pustej** ścieżki
   instrumentu w testowym projekcie, ustaw długość sekwencji zgodną z Export Bars.
   Sprawdź GRID. Import może zastąpić nuty — nie testuj na niezapisanym projekcie.

Eksport zapisuje szesnastki, gate 75%, globalny Transpose i velocity patternu.
Powtarza pętlę do wskazanej liczby taktów. Nie zapisuje routingu ani instrumentu.
Nie nadpisuje istniejących plików. Nie wymaga SSH, kontrolera ani zmiany systemu.
Pliki eksportowane są ręcznie wczytywane przez Browser, nie bezpośrednio przez plugin.
Jeżeli host kopiuje bibliotekę do innego katalogu, funkcja może zwrócić No path.

Odtwarzanie MIDI: MIDI > Enabled i Patterns, wyłącz Song / Live Thru.
W Preferences > MIDI włącz Track dla Jerzy A i Jerzy B, na ścieżkach odbiorczych
Monitor In. Unikaj pętli MIDI, wyłącz wejście własnych portów na ścieżce pluginu.
Song jest demonstracją Playlist, Live Thru przekazuje nuty z padów lub MIDI.
STOP i Panic pozostają dostępne. Edytor Playlist w przeglądarce jest osobnym modułem.

## 0.6.0 — Jerzy FLstoodio
Keep 0.5.0 installed as fallback; do not load both versions at once (identical MIDI port names).
In MIDI, enable Enabled. In Rack, enable Rack Mode, select Bank and Track (1–16).
Set port, channel (1–16), length (1–32), velocity, mute, solo, chance and bank swing.
All banks start empty. In Steps 1–16 and Steps 17–32 choose MIDI pitches (Rest is silent).
Rack Mode takes priority over Live Thru, Song and Patterns. Switch off to use legacy modes.
Copy To specifies destination bank; Copy Bank OFF then ON overwrites that destination.
For export, select a rack track and bank, stop transport, choose Export Bars and turn Save Pattern OFF then ON.
Export includes selected track even when muted, uses deterministic chance and swing, and writes a new .mpcpattern under Jerzy Exports. Load using MPC Browser into GRID.
Direct writing to GRID, multi-track export and full visual playlist are not included.
