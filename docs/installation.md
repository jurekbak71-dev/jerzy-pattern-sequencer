# Jerzy FLstoodio v0.12.0 — MPC ONE G2 / OS 3.11

Wersja AUDIO IN jako efekt VST2 (UID JrPC, stereo IN/OUT), nie instrument. SDK opisuje wejścia instrumentu jako wyciszone przez hosta; efekt insertowy ma dostęp do audio ścieżki. Nie uruchamiaj jednocześnie starszego FLstoodio, porty ALSA Jerzy A/B mogą się konfliktować. Zachowaj starsze wersje dla starszych presetów. Test na fizycznym MPC pozostaje konieczny.

## Instalacja i nagrywanie
1. Rozpakuj ZIP na nośnik, zachowując folder VST2 Plugins, lub użyj Jerzy MPC Installer. Zrestartuj MPC. Włącz External Plugin Support w Preferences.
2. Utwórz zwykłą ścieżkę AUDIO w MPC. Ustaw wejście fizyczne (np. Input 1/2), Monitor IN, dodaj Jerzy FLstoodio v0.12.0 jako INSERT (External Plugins), a nie instrument.
3. W Song wybierz wiersz po lewej, włącz AUDIO dla tego wiersza. MONITOR w FLstoodio przepuszcza wejście na wyjście; miernik Input pokazuje poziom. Ustaw poziom wejściowy w MPC.
4. Naciśnij REC, zaczekaj na Armed / PLAY, uruchom PLAY MPC; można również uzbroić podczas odtwarzania Song. REC sam włącza ENABLE i tryb SONG, wyłącza Loop Song. Start nagrania odpowiada rzeczywistej pozycji zegara Song (nie pozycji dotkniętego kursora).
5. STOP w aranżerze lub zatrzymanie transportu MPC kończy nagranie. Zaczekaj na SAVED TO SONG. Nagranie stereo PCM16 jest zapisywane pod unikalną nazwą w Jerzy Recordings obok VST2 Plugins. Klip WAV jest dodawany na wybranym wierszu w pozycji rozpoczęcia. Nie trzeba określać taktów z góry.
6. Jeśli na tej samej ścieżce zajęty jest zakres nagrania, WAV pozostaje na dysku (WAV saved only). Możesz zaimportować plik później. Limitem jest łączny bank próbek 8 388 608 ramek stereo / 64 MiB (maks. około 190 s w 44,1 kHz dla pustego banku; mniej gdy inne pliki są załadowane), 32 pliki. To nie jest nagrywanie strumieniowe bez limitu RAM. Nie odłączaj nośnika przed zapisem. Nie zamykaj wtyczki podczas nagrywania.
7. Monitor OFF usuwa bezpośrednio słyszany sygnał wejściowy z wyjścia wtyczki, nie zatrzymuje nagrania. Po odtworzeniu klipu nie nagrywaj wyjścia z powrotem do wejścia.

## Sample Browser
Zakładka SAMPLE BROWSER: SYSTEM / otwiera katalog główny; DRIVE przełącza dostępne punkty startowe (nośnik instalacyjny, dostępne katalogi /media, /mnt, /run/media, /home, /data), UP przechodzi wyżej. Dotknij folderu i OPEN DIR; dotknij WAV i PREVIEW, LOAD TO STEP lub USE IN SONG. Lista 8 dużych pozycji, PAGE pozwala zobaczyć kolejne. Dostęp zależy od praw procesu MPC; katalogi specjalne /proc, /sys, /dev pomijane. Dostęp do biblioteki fabrycznej/expansions zależy od tego, czy pliki WAV są widoczne w systemie. Brak publicznego API do sampli załadowanych wyłącznie w RAM projektu MPC. Wyeksportuj je jako WAV do dostępnego katalogu.
LOAD TO STEP przypisuje WAV do obecnego patternu; wybierz SAMPLE w Step Seq. Nuty wyzwalają próbkę (C4 = oryginalna wysokość). USE IN SONG wybiera odrębne źródło liniowe; ustaw wiersz AUDIO i INSERT w Song. WAV PCM 16/24/32 lub float32, mono/stereo. Pliki nie są osadzane w presecie. Nie przenoś ich po zapisaniu projektu.

## MIDI i aranżer
Preferences > MIDI: włącz Track przy Jerzy A/B. W ścieżce instrumentu MIDI ustaw Input Jerzy A/B, kanał i Monitor In. Nie kieruj portów w pętlę. Użyj TEST MIDI NOTE w Settings. Wtyczka FX deklaruje wantsMidi, lecz przesyłanie zdarzeń padów do insertu nie jest potwierdzone na rzeczywistym MPC. 
Step Seq: 32 kroki, velocity konkretnej nuty, pitch, długość patternu w krokach, swing i kanał. Step i Piano edytują wspólny pattern. Song: 40 stałych wierszy w bankach po 8, 8 dużych odcinków osi czasu, niezależne zoom/Snap. SELECT wybiera, INSERT umieszcza; DEL, COPY, strzałki, TRIM, LOOP+, SPLIT zmieniają klip. APPEND dokładnie za ostatnim klipem. Song Setup reguluje długość, pętlę i repeats. Q-Link w trybie Screen, B1K1 = bank 1, pokrętło 1 (od góry); fizyczne bankowanie wymaga testu.
Własne nazwy: Jerzy Names.txt i wpisy T1=Gitara, T2=Wokal. Nie ma publicznego API do wykrywania nazw instrumentów MPC.
SDK nie udostępnia udokumentowanego swobodnego drag-drop, zatrzymania transportu hosta ani time-stretch. Klipy w jednym wierszu nie nakładają się. Wtyczka nie kontroluje bezpośrednio fizycznego portu audio: wybierasz go w ścieżce MPC. Nie jest pełną kopią FL Studio. Test sprzętowy wymagany.
