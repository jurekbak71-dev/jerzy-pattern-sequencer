# Jerzy FLstoodio v0.13.0 — MPC ONE G2 / OS 3.11

Instrument VST2 ARM64 (UID JrPD). Sekwencer wyłącznie MIDI, bez generatora dźwięku, sampli i audio. Nie uruchamiaj go razem ze starszymi FLstoodio, używają tych samych nazw portów MIDI. Zachowaj starsze wersje dla starszych presetów. Nowy UID nie migruje automatycznie wcześniejszych projektów.

## Instalacja i routing
1. Rozpakuj ZIP na kartę SD/nośnik USB, zachowując folder VST2 Plugins, lub użyj Jerzy MPC Installer. Włącz External Plugin Support w Preferences i zrestartuj MPC.
2. Utwórz ścieżkę Plugin, wybierz Jerzy FLstoodio v0.13.0 (External Plugins). Utwórz osobną ścieżkę Drum lub Plugin z instrumentem docelowym.
3. W Preferences > MIDI włącz Track przy Jerzy A/B. W ścieżce docelowej ustaw port wejściowy Jerzy A lub B, kanał zgodny z patternem i Monitor In. Nie kieruj portów w pętlę.
4. W Settings sprawdź MIDI Service, A/B Receivers i TEST MIDI. Wtyczka sama nie generuje dźwięku; odbiornik MIDI musi go wytworzyć. Przy liczbie odbiorników zero sprawdź wejście i monitor ścieżki.

## Channel Rack (Step Seq)
- Jedna linia = jedna nuta MIDI (np. pad Drum). Cztery widoczne linie. ROWS -/+ przewija nuty o cztery. First row note ustawia początek, wszystkie 128 nut dostępne. PADS SELECT pozwala przejść do nuty odebranej z fizycznego padu, kiedy MPC przekazuje wtyczce MIDI. Domyślna nuta 36 jest zmienna; nie zakładaj, że odpowiada A01 każdego programu Drum.
- Dotknij komórki, aby dodać/usunąć nutę. SELECT NOTE pozwala wskazać istniejącą nutę bez usunięcia. Note velocity dotyczy wskazanej nuty. Zielony = nuta, niebieski = pozycja odtwarzania, żółty = nuta w aktualnym kroku. 16 STEPS powiększa widok do 16 kroków; normalnie 32. TIME -/+ przełącza strony.
- Pattern, + PATTERN, MIDI port, Channel, Grid, Length / grid steps, Pattern swing %. Pattern ma dokładną długość w krokach własnej siatki, nie musi mieścić się w pełnych taktach. +128 STEPS rozszerza zakres długości. Step i Piano edytują ten sam obiekt nut.
- ENABLE oraz PATTERN uruchamiają odtwarzanie z transportem MPC. Q-Link w trybie Screen, B1K1 = bank 1, pokrętło 1 (od góry). Fizyczne mapowanie i odświeżanie GUI wymagają odbioru na urządzeniu.

## Song / Piano / Settings
- SONG: 32 stałe ścieżki MIDI w bankach po 4. Dotknij nagłówka wiersza, ustaw Selected track MIDI i nazwę. Wybierz pattern, dotknij wolnego miejsca, aby wstawić; APPEND dodaje dokładnie za ostatnim klipem wiersza. Dotknięcie klipu wybiera go. DELETE, COPY, MOVE, TRIM, EXTEND. Przybliżony widok granic klipów do 1/4 segmentu ekranu; silnik używa 960 ticków na ćwierćnutę. MUTE wycisza wiersz. LOOP oraz MANUAL END w Settings. Koniec Song zatrzymuje MIDI FLstoodio; transport MPC nadal biegnie.
- Piano Roll: czas poziomo, osiem nut pionowo; Lowest note przewija zakres, New note / grid cells ustawia długość nowych nut, SELECT NOTE i Selected note velocity indywidualnie edytują nuty. Grid i długość są wspólne z Rack.
- Settings: alias trasy obecnego patternu, LIVE THRU do obecnego portu/kanału, test i diagnostyka MIDI, długość/loop Song. Własne nazwy tras i tytuł przez plik Jerzy Names.txt w katalogu głównym nośnika, np. Song=Nowy utwor, A1=Drums, T1=Drums; LOAD NAMES. Nazwy instrumentów nie są automatycznie pobierane z MPC.

## Eksport i ograniczenia
Zatrzymaj MPC. EXPORT WHOLE SONG .MID zapisuje wielościeżkowy SMF typu 1 w folderze Jerzy Exports obok VST2 Plugins. Zawiera rozwinięte nuty wszystkich słyszalnych klipów, kanały i porty, swing, velocity, tempo i dokładny koniec. To plik wymiany MIDI. Nie jest projektem XPJ i nie przypisuje automatycznie instrumentów ani nie wstawia klipów bezpośrednio do aktualnego aranżera MPC. Spróbuj zaimportować MIDI na MPC i przypisać instrumenty. Sposób importu wielościeżkowego na 3.11 wymaga sprawdzenia na urządzeniu. EXPORT PATTERN zapisuje pojedynczy pattern MPC. Brak udokumentowanego swobodnego drag-drop i automatycznego wykrycia instrumentów z SDK. Test sprzętowy instalacji, padów, routingu, Q-Linków, dotyku i importu MIDI pozostaje wymagany.
