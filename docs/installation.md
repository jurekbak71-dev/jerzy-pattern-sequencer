# Jerzy FLstoodio v0.11.0 — MPC One G2 / OS 3.11

Wersja odrębna (UID JrPB); nie uruchamiaj jednocześnie starszych FLstoodio, bo używają tych samych portów Jerzy A/B. Zachowaj starsze wersje dla wcześniejszych presetów.

## Instalacja
Rozpakuj ZIP na nośnik, zachowując folder VST2 Plugins. Możesz użyć Jerzy MPC Installer. Uruchom MPC ponownie i wybierz External Plugins > Jerzy FLstoodio v0.11.0.

## 0.11.0 — nowy aranżer
- Song to jedna oś czasu, 40 ścieżek (8 na ekran), 16 widocznych odcinków. Niebieskie pasy MIDI i turkusowe klipy WAV; długość jest proporcjonalna do czasu. Wybierz zoom i Snap oddzielnie. Pasy mają kształt i przybliżony przebieg rzeczywistej amplitudy w 4 stopniach; dokładność silnika wynosi 1 tick (960 na ćwierćnutę).
- Dotknij nagłówka ścieżki, wybierz AUDIO lub MIDI, przypisz port/kanał oraz opcjonalny alias. Wybierz INSERT, pattern i dotknij pustego miejsca. Na ścieżce audio wybierz plik w AUDIO > USE IN SONG; nie tworzy patternu.
- SELECT pozwala wybrać klip; dotknięcie istniejącego klipu nigdy go nie usuwa. DEL usuwa zaznaczony klip, COPY duplikuje za nim, strzałki przesuwają o Snap. TRIM L / R skracają, LOOP + rozszerza o Snap i powtarza źródło, SPLIT dzieli we wskazanym miejscu (dotknij istniejącego klipu na pozycji cięcia). APPEND wstawia dokładnie za ostatnim klipem wybranej ścieżki. Zmiany clipów nie modyfikują źródłowych patternów.
- Song Setup ma AUTO/MANUAL LENGTH i LOOP SONG. Koniec zatrzymuje MIDI/audio wtyczki, nie transport MPC; zegar aranżera nie zawija przy pętli sekwencji MPC. 
- Note vel dotyczy jednej wybranej nuty, New vel nowych nut. Step/Piano edytują wspólny pattern. Q-Link w trybie Screen, B1K1 = bank 1, pokrętło 1 (od góry), etykiety zgodne z mapą logiczną SDK; fizyczna weryfikacja nadal potrzebna.
- Ograniczenia SDK: ekran jest natywną siatką dotykową, nie ma przeciągania dowolnym gestem ani dowolnego rysowania; wybieraj pozycję dotykiem, dokładniej za pomocą zoomu i Snap. Przy bardzo małych klipach zwiększ zoom. Nie nakładaj klipów na tym samym wierszu. Nagranie z wejścia i time-stretch nie są dostępne. 
- Zmiana BPM po imporcie WAV nie wykonuje warpowania pliku; rozmiar klipu pozostaje w tickach, dźwięk jest odtwarzany z naturalną szybkością. Ustaw BPM przed importem. Preset zapisuje ścieżki do WAV, nie dane plików. Limit 32 WAV / 64 MiB.
- Własne nazwy: Jerzy Names.txt i wpisy T1=Gitara, T2=Wokal (do T40). SDK nie udostępnia automatycznego odczytu nazw instrumentów MPC.
 
## Pierwszy test MIDI
1. Preferences > MIDI: włącz Track dla Jerzy A/B. W ścieżce instrumentu wybierz MIDI Input Jerzy A/B, właściwy kanał i Monitor In.
2. Na ścieżce FLstoodio nie przyjmuj własnych portów (pętla MIDI).
3. Na Audio wybierz Source = MIDI dla patternu. Step Seq: port/kanał; Settings: TEST MIDI NOTE (C4 bez transportu).
4. Włącz ENABLE, PATTERN i PLAY. Zielone = zapisane kroki, niebieskie LED = pozycja. W Song wybierz SONG zamiast PATTERN.
5. Settings pokazuje stan ALSA, Host clock, odbiorców A/B i błędy wysyłki. Notes sent oznacza przyjęcie przez ALSA, nie potwierdzenie dźwięku.

## Pierwszy test WAV
Audio: wybierz DRIVE, katalog OPEN DIR, pozycję WAV przyciskami +/-.
PREVIEW WAV działa bez PLAY. TO SAMPLER przypisuje próbkę do wybranego patternu. USE IN SONG wybiera osobne źródło liniowe.
Source = Sampler: nuty Step/Piano wyzwalają próbkę (C4 = oryginalna wysokość).
Song: USE IN SONG, wybierz wiersz, włącz AUDIO, INSERT i dotknij pustego miejsca. Klip liniowy ma długość z pliku przy bieżącym BPM, bez udziału patternu.
Źródła audio miksowane są do stereo wtyczki. Brak time stretch.
Możesz nadal kopiować WAV do Jerzy Samples obok VST2 Plugins i używać RELOAD WAV.
Format WAV PCM 16/24/32 lub float32, mono/stereo, 8–192 kHz; limit banku 32 pliki / 64 MiB zdekodowanych próbek. Nazwy i ścieżki zapisują się w presecie, pliki pozostają na nośniku.

## Pozostałe granice
128 patternów, 4096 taktów, 4096 klipów, 16384 nut na pattern i 40 trwałych wierszy Song.
PAD EDIT przyjmuje nuty MIDI od Pad base note do +15; PADS 17–32 przełącza bank. Wyłącz Live Thru.
SDK nie udostępnia publicznego API do automatycznego wykrycia instrumentów, fizycznych LED padów ani natywnych ścieżek audio MPC. Nagrywanie z wejścia nie zostało dodane.
Preset MPC przechowuje stan songu. Nowy UID nie gwarantuje automatycznej migracji presetów; parser odczytuje JFS8/JFS9/JFSA/JFSB.
Export pattern: STOP MPC, wybierz pattern MIDI, SAVE PATTERN, następnie wczytaj .mpcpattern z Jerzy Exports przez Browser.
Fizyczne działanie MPC wymaga testu.
