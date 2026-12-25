# Jerzy FLstoodio v0.9.0 — wersja testowa MPC One G2 / OS 3.11

Wersja odrębna (UID JrP9). Nie uruchamiaj równolegle starych i nowych wersji:
wszystkie korzystają z portów Jerzy A/B. Zachowaj stare wersje do odczytu starych projektów.

## Instalacja
1. Rozpakuj ZIP do katalogu głównego SD/USB (folder VST2 Plugins).
   Możesz również użyć Jerzy MPC Installer.
2. Uruchom MPC ponownie, wybierz External Plugins > Jerzy FLstoodio v0.9.0.
3. Na tym samym nośniku umieść własne próbki WAV w katalogu Jerzy Samples.

## Pierwszy test bez MIDI: sampler
1. Audio > RELOAD WAV. Licznik WAV bank pokaże liczbę rozpoznanych plików.
2. Source = Sampler. Wybierz WAV file przyciskami minus/plus.
3. Step Seq: zaznacz kroki (zielone), wysokość C4 daje oryginalną wysokość WAV.
4. Włącz ENABLE, PATTERN i PLAY w MPC. Dźwięk wychodzi ze ścieżki FLstoodio.
5. Audio: Gain, Pan, Start %, End %. FIT LENGTH dopasowuje długość patternu
   do przyciętego pliku przy aktualnym BPM (zaokrągla w górę do komórki siatki).
   Obsługa PCM 16/24/32 bitów lub IEEE float32, mono/stereo, 8–192 kHz.
   Maksymalnie 32 pliki / 64 MiB zdekodowanych danych; nazwa do 64 bajtów.
   WAV nie jest kopiowany do presetu – zachowaj plik na nośniku.
   Długie nazwy mogą być skracane w wyświetlaczu MPC.

## Liniowe audio w Song
1. W Audio wybierz lub utwórz pattern, Source = Linear WAV, wybierz plik.
2. FIT LENGTH. Song: Output = Audio, Grid = żądana jednostka miejsca wstawiania,
   Repeats = liczba powtórzeń całego patternu.
3. Dotknij wybranego rzędu Audio. Włącz SONG i ENABLE, uruchom transport MPC.
   Dźwięk jest odtwarzany z oryginalną prędkością pliku. Zmiana BPM nie rozciąga pliku.
   Wszystkie źródła audio miksują się do jednego wyjścia stereo wtyczki.

## Pierwszy test MIDI
1. Preferences > MIDI: włącz Track dla Jerzy A/B. Na ścieżce instrumentu wybierz
   MIDI Input Jerzy A albo B, właściwy kanał oraz Monitor In.
2. Na ścieżce FLstoodio wyłącz przyjmowanie własnych portów (pętla MIDI).
3. Na Audio ustaw Source = MIDI dla patternu. Na Step Seq ustaw port i kanał,
   a na Settings dotknij TEST MIDI NOTE (C4 przez 220 ms; nie wymaga PLAY).
4. Settings pokazuje stan ALSA, Host clock, odbiorców A/B i błędy wysyłki.
   Unknown = brak obsługi zapytania. Zero = brak subskrybenta.
   Notes sent oznacza przyjęcie przez ALSA, nie potwierdzenie dźwięku.
5. Włącz ENABLE, PATTERN i PLAY na MPC. Zielone = zapisany krok,
   niebieski LED = bieżąca pozycja.

## Patterny i polirytmia
Step i Piano edytują tę samą listę P1...P128. STEP tworzy 32 kroki w 1/16,
PIANO 16 kroków w 1/16. Wybierz niezależny Grid dla każdego patternu:
1/4, 1/8, 1/16, 1/32 lub odpowiednie triole (T).
Steps / Pattern steps to całkowita liczba jednostek wybranej siatki.
Zmiana długości w dół usuwa nuty poza końcem – stosuj ostrożnie.
Piano: Note len = długość nowej nuty w komórkach, nie długość patternu.
Velocity zmienia wszystkie istniejące nuty oraz domyślną velocity nowych.
Note vel = indywidualna velocity pierwszej nuty edytowanego kroku.
Swing jest jednym ustawieniem patternu; przesuwa nieparzyste jednostki siatki.
Step: 32 kroki z bieżącej strony. Wyłączenie kroku usuwa jego onsety.
Edit step / Step note zmienia wysokość pierwszego onsetu w kroku.
W Song wybierz Pattern, Output A/B lub Audio, kanał/wiersz, Grid, Repeats.
Dotknij pustej komórki, aby wstawić pattern; zajętej, aby usunąć klip.
Klipy w tym samym rzędzie nie nakładają się podczas wstawiania.
Wiersz MIDI wyznacza faktyczny port/kanał klipu, niezależnie od portu odsłuchu patternu.
Niebieski klip z P numerem = początek; --- = dalsza część klipu.
Song wykorzystuje taktowanie MPC i zlicza normalne zawinięcia cyklu hosta.
STOP, a następnie PLAY od początku MPC resetuje zegar utworu.
Długość: maks. 4096 taktów, 128 patternów, 4096 klipów, 16384 nut na pattern.
Preset MPC przechowuje stan utworu; nazwij preset w MPC nazwą utworu.

## Dotyk, Q-Link, pady
Wybierz Screen Mode Q-Links. Oznaczenia Q wskazują przypisanie parametru.
Przyciski minus/plus zmieniają wartość o dokładnie jeden krok.
PAD EDIT akceptuje nuty MIDI od Pad base note (domyślnie 36) do +15 na ścieżce
FLstoodio. Przełącz PADS 17-32. Wyłącz Live Thru.
Fizyczne mapowanie zależy od konfiguracji kontrolera/hosta.

## Nazewnictwo
Settings: Name route i Instrument wybierają ręczny alias portu/kanału.
Własne nazwy i tytuł: na nośniku obok VST2 Plugins utwórz plik tekstowy
Jerzy Names.txt, np. (po jednym wpisie w wierszu):
Song=Nowy utwor
A1=Hype
A2=DrumSynth
B16=Moog
Następnie LOAD NAMES. Stan z nazwami zapisuje się w presecie. SDK nie udostępnia
automatycznej enumeracji nazw innych programów i tekstowej klawiatury VST.

## Granice
Nie ma nagrywania audio, time stretch, osobnych natywnych ścieżek audio MPC,
automatycznej enumeracji instrumentów ani sterowania kolorami fizycznych padów.
Podgląd WAV pokazuje przybliżony poziom szczytowy z kolejnych fragmentów.
Ograniczenia zachowania zegara, dotyku i routingu na rzeczywistym MPC wymagają testu.
Export pattern: STOP MPC, wybierz pattern MIDI, SAVE PATTERN, następnie wczytaj
.mpcpattern z Jerzy Exports przez Browser.
Nowy UID nie gwarantuje automatycznego odczytu starych presetów, choć parser
stanu odczytuje JFS8 i JFS9.
