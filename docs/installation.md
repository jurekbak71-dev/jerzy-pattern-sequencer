# Jerzy FLstoodio v0.10.0 — MPC One G2 / OS 3.11

Wersja odrębna (UID JrPA); nie uruchamiaj jednocześnie starszych FLstoodio, bo używają tych samych portów Jerzy A/B. Zachowaj starsze wersje dla wcześniejszych presetów.

## Instalacja
Rozpakuj ZIP na nośnik, zachowując folder VST2 Plugins. Możesz użyć Jerzy MPC Installer. Uruchom MPC ponownie i wybierz External Plugins > Jerzy FLstoodio v0.10.0.

## 0.10.0 — poprawki po odbiorze
- Song: 40 stałych wierszy w bankach po 8. Dotknij nagłówka wiersza, ustaw AUDIO (wyłączony = MIDI), MIDI route, Track name, Mute i Solo. Wiersz zachowuje ustawienia w presecie. Zmiana typu zajętego wiersza jest blokowana, jeżeli klipy są niezgodne.
- Song Grid domyślnie 1/16; Pn/liczba w komórce oznacza pattern i liczbę jego własnych kroków. APPEND wstawia wybrany pattern dokładnie za ostatnim klipem wybranego wiersza, również przy ułamkowym położeniu względem Song Grid. Repeats = liczba cykli. Song Setup: Auto/Manual Length, Loop Song, Start/End. Koniec zatrzymuje wyłącznie MIDI/audio wtyczki, nie transport MPC (SDK nie udostępnia publicznego polecenia STOP hosta). Song liczy czas w callbackach audio, niezależnie od zawinięć sekwencji MPC, przy bieżącym BPM.
- Step: Note vel zmienia tylko pierwszą nutę wybranego Edit step. New vel dotyczy tylko nowych nut. Każdy krok ma wartość velocity obok wysokości. Piano: SELECT NOTE włączony -> dotknij istniejącej nuty -> Note vel; normalny tryb dodaje/usuwa. Fine len to bank 128 kroków, Steps total to faktyczna długość; przyciski -128/+128 przesuwają długość o 128. +/- przy polu Fine len zmienia dokładnie jeden krok. Długość nie jest zaokrąglana do taktu.
- Q-Link: tryb Screen, podpis B1K1 = bank 1, fizyczne pokrętło 1 (od góry), analogicznie B2K4 itd. Mapy Row i wariant 1by4; weryfikacja na sprzęcie pozostaje wymagana.
- Audio: własna przeglądarka WAV. DRIVE przełącza dostępne katalogi nośników (w tym dysk instalacji), UP = rodzic, OPEN DIR = wybrany katalog, +/- wybiera pozycję; PREVIEW WAV odtwarza próbkę, LOAD WAV przypisuje ją do aktualnego patternu. Nie trzeba przenosić WAV do Jerzy Samples. Niektóre ścieżki montowania MPC mogą się różnić. Pliki nie są kopiowane do presetu; zachowaj nośnik i ścieżki. Limit banku 32 WAV/64 MiB. Nagrywanie z wejścia i import projektu MPC nadal niedostępne.
- Użyj Jerzy Names.txt i wpisów T1=Gitara, T2=Wokal (do T40) do własnych nazw ścieżek. Alias instrumentu można też wybrać na ekranie. MIDI route przypisuje rzeczywisty port i kanał, nie odczytuje automatycznie nazwy instrumentu hosta.


## Pierwszy test MIDI
1. Preferences > MIDI: włącz Track dla Jerzy A/B. W ścieżce instrumentu wybierz MIDI Input Jerzy A/B, właściwy kanał i Monitor In.
2. Na ścieżce FLstoodio nie przyjmuj własnych portów (pętla MIDI).
3. Na Audio wybierz Source = MIDI dla patternu. Step Seq: port/kanał; Settings: TEST MIDI NOTE (C4 bez transportu).
4. Włącz ENABLE, PATTERN i PLAY. Zielone = zapisane kroki, niebieskie LED = pozycja. W Song wybierz SONG zamiast PATTERN.
5. Settings pokazuje stan ALSA, Host clock, odbiorców A/B i błędy wysyłki. Notes sent oznacza przyjęcie przez ALSA, nie potwierdzenie dźwięku.

## Pierwszy test WAV
Audio: wybierz DRIVE, katalog OPEN DIR, pozycję WAV przyciskami +/-.
PREVIEW WAV działa bez PLAY. LOAD WAV przypisuje próbkę do wybranego patternu.
Source = Sampler: nuty Step/Piano wyzwalają próbkę (C4 = oryginalna wysokość).
Source = Linear WAV: FIT LENGTH dopasowuje długość patternu do przyciętego pliku przy aktualnym BPM. Song: wybierz wiersz, włącz AUDIO i umieść pattern.
Źródła audio miksowane są do stereo wtyczki. Brak time stretch.
Możesz nadal kopiować WAV do Jerzy Samples obok VST2 Plugins i używać RELOAD WAV.
Format WAV PCM 16/24/32 lub float32, mono/stereo, 8–192 kHz; limit banku 32 pliki / 64 MiB zdekodowanych próbek. Nazwy i ścieżki zapisują się w presecie, pliki pozostają na nośniku.

## Pozostałe granice
128 patternów, 4096 taktów, 4096 klipów, 16384 nut na pattern i 40 trwałych wierszy Song.
PAD EDIT przyjmuje nuty MIDI od Pad base note do +15; PADS 17–32 przełącza bank. Wyłącz Live Thru.
SDK nie udostępnia publicznego API do automatycznego wykrycia instrumentów, fizycznych LED padów ani natywnych ścieżek audio MPC. Nagrywanie z wejścia nie zostało dodane.
Preset MPC przechowuje stan songu. Nowy UID nie gwarantuje automatycznej migracji presetów; parser odczytuje JFS8/JFS9/JFSA.
Export pattern: STOP MPC, wybierz pattern MIDI, SAVE PATTERN, następnie wczytaj .mpcpattern z Jerzy Exports przez Browser.
Fizyczne działanie MPC wymaga testu.
