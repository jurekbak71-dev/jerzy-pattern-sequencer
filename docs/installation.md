# Jerzy FLstoodio v0.9.0 — wersja testowa MPC One G2 / OS 3.11

Wersja odrębna (UID JrP9); nie uruchamiaj równolegle 0.7.0 / 0.6.0 (wspólne porty).
Rozpakuj ZIP na nośnik, zachowując VST2 Plugins w katalogu głównym. Możesz użyć Jerzy MPC Installer.
Uruchom MPC ponownie, wybierz External Plugins > Jerzy FLstoodio v0.9.0.

## Pierwszy test MIDI (bez uruchamiania transportu)
1. W Preferences > MIDI włącz Track dla Jerzy A/B. Na ścieżce instrumentu wybierz MIDI Input Jerzy A lub B, właściwy kanał oraz Monitor In.
2. Na ścieżce FLstoodio wyłącz przyjmowanie własnych portów (pętla MIDI).
3. Na Step Seq ustaw port i kanał patternu, a na Settings dotknij TEST MIDI NOTE.
   Wysyła C4 na 220 ms, niezależnie od PLAY i Enable, gdy Panic jest wyłączony.
4. Settings pokazuje stan ALSA, Host clock, liczby subskrybentów A/B, wysłanych note-on i błędów wysyłki.
   Unknown oznacza brak obsługi zapytania. Zero oznacza brak subskrybenta (sprawdź Preferences MIDI).
   Notes sent oznacza przyjęcie przez ALSA, nie potwierdzenie dźwięku.
5. Włącz Enable, Pattern i PLAY na MPC. Zielone kroki są zapisane, niebieski LED wskazuje bieżącą pozycję.
   Host clock Playing jest konieczny; Clock invalid oznacza brak wymaganych danych transportu.

## Wspólne patterny
Step i Piano edytują tę samą listę P1...P128. STEP tworzy nowy dwutaktowy pattern,
PIANO nowy jednotaktowy. Przejście między zakładkami nie zmienia patternu.
Step 32 pokazuje okno kolejnych szesnastek. Tap górna część = włącz/wyłącz onset.
Wyłączenie kroku usuwa wszystkie onsets w tym kroku; nie usuwa długich nut
zaczynających się wcześniej. Edit step / Step note zmienia wysokość pierwszego
onsetu w kroku (pozostałe nuty akordu pozostają). Steps zmienia długość patternu
do końca wybranego okna, usuwając nuty poza końcem, więc stosuj ostrożnie.
Piano poziome: chromatyczne nuty w pionie, czas w poziomie, długość w komórkach.
Pattern Play jest wspólny dla obu widoków. Song Play odtwarza wszystkie klipy.
W Song wybierz Place pattern, dotknij dowolnego wiersza. Wiersz wyznacza trasę
klipu (inny instrument niż domyślny instrument odsłuchu patternu jest dozwolony).
Klipy w tym samym rzędzie nie nakładają się przy tworzeniu. Zmiana nut patternu
aktualizuje wszystkie klipy. Wybierz na MPC sekwencję dostatecznie długą do songu.
Piano i song mają przewijane okna. Kolor niebieski to pozycja lub klip.
Długość: do 4096 taktów, 128 patternów, 4096 klipów, 16384 nut na pattern.
Preset MPC przechowuje stan całego utworu. Nazwij preset w MPC nazwą utworu.

## Q-Link / dotyk / pady
Pola mają oznaczenia fizycznych Q-Linków (banki SDK numerowane 13/9/5/1 itd.).
Wybierz Screen Mode Q-Links. Dwuklik pola lub Enter otwiera dużą listę (MenuOverlay);
wartości są dyskretne przez replacementStrings. Strony mają osobne +/-.
PAD EDIT akceptuje nuty MIDI od Pad base note (domyślnie 36) do +15 na ścieżce
FLstoodio. Przełącz PADS 17-32. Wyłącz Live Thru. Pady obsługiwane jako wejściowe
nuty VST; mapowanie fizycznych padów zależy od konfiguracji kontrolera/hosta.
SDK nie dokumentuje publicznego API sterowania kolorami fizycznych padów.

## Nazewnictwo
Settings: Name route pozwala wybrać trasę i typ instrumentu z listy.
Własne nazwy i tytuł: na nośniku obok VST2 Plugins utwórz plik tekstowy
`Jerzy Names.txt`, np. Song=Nowy utwor, A1=Hype, A2=DrumSynth, B16=Moog
(każdy wpis w osobnym wierszu). Kliknij LOAD NAMES. Stan z nazwami zapisuje się
w presecie. SDK nie udostępnia nazw innych programów i tekstowej klawiatury
dla zwykłych parametrów VST. Nazwa pliku presetu nadawana jest przez MPC.

## Granice
Nie ma migracji automatycznej 0.7.0, automatycznego wykrycia instrumentów,
podświetlenia fizycznych padów, przeciągania klipów, próbek audio i ścieżek
audio. W tej wersji chodzi o stabilny MIDI oraz ergonomię. Fizyczne urządzenie
wymaga testu. Export pattern: STOP MPC, wybierz pattern, SAVE PATTERN, następnie
wczytaj .mpcpattern z Jerzy Exports przez Browser.

## 0.9.0 — WAV audio and polymeter
- Copy user WAV files (PCM 16/24/32-bit or IEEE float32, mono/stereo, 8–192 kHz) into a folder named `Jerzy Samples` next to `VST2 Plugins` on the same drive. Reload WAV on the Audio tab. The cache accepts up to 32 files / 64 MiB decoded audio; names up to 64 bytes.
- Select a pattern and change Source to Sampler or Linear WAV. Pick a file. Sampler uses Step/Piano notes as one-shot triggers; C4 is original pitch. Linear WAV plays at the original rate, and FIT LENGTH rounds playback duration up to the selected grid. Trim percentages, gain, pan affect both modes. Audio is summed to the plugin's stereo output, not routed to native MPC audio tracks. No recording or time stretch.
- Place MIDI patterns on A/B rows, and audio patterns on Audio rows in Song. Grid selects the arrangement placement interval. Repeats gives the total number of pattern cycles. Pattern steps are expressed in its own grid units, including triplets. Song follows the MPC host clock, unrolling normal host cycle wraps.
- Instrument aliases are manual: Settings > Name route > Instrument, or Jerzy Names.txt + Load Names. SDK does not expose host instrument enumeration. Use the minus/plus controls for exact increments.
- New plugin UID/version; keep the previous version installed for existing projects. The state reader accepts JFS8 as well as JFS9; host migration is not guaranteed.
