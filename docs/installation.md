# Jerzy FLstoodio v0.15.0 — MPC ONE G2 / OS 3.11
Instrument VST2 ARM64 (UID JrPF). MIDI, bez sampli i audio. Nie uruchamiaj go razem ze starszymi FLstoodio (te same nazwy portów). Starsze projekty nie migrują automatycznie po zmianie UID.

## Instalacja i instrumenty
1. Rozpakuj ZIP na nośnik, zachowując VST2 Plugins, lub użyj Jerzy MPC Installer. Włącz External Plugin Support i zrestartuj MPC.
2. Utwórz ścieżkę Plugin z Jerzy FLstoodio oraz osobne ścieżki Drum/Plugin z brzmieniami.
3. W Preferences > MIDI aktywuj Track dla portów Jerzy A–H, w ścieżce instrumentu ustaw wejście na odpowiedni port i kanał 1–16 oraz Monitor In. Nie twórz pętli MIDI. Dostępnych jest 128 kombinacji; Settings pokazuje faktyczną liczbę utworzonych portów.
4. Rack i Piano mają dotykowy Port MIDI, Kanał MIDI i Nazwa instrumentu. Nazwa to etykieta, nie lista wtyczek czytana automatycznie z MPC; instrument wybiera się w MPC przez wejście MIDI. Nazwy własne: Jerzy Names.txt w katalogu głównym nośnika, np. Song=Nowy utwor, H16=Hype Lead, T1=Drums. WCZYTAJ NAZWY w Settings. TEST MIDI wysyła testową nutę na port/kanał patternu.

## Rack i Piano
- Rack domyślnie pokazuje 16 dużych kroków; DUŻE 16 przełącza na opcjonalny widok 32. Dotknij nagłówka nuty, aby wybrać rząd, a komórki — aby włączyć/wyłączyć krok. EDYTUJ NUTĘ wskazuje krok bez kasowania. Patterny są wspólne w Rack i Piano.
- W Piano dotknij pustego miejsca, aby dodać nutę; dotknij belki, aby ją zaznaczyć. USUŃ NUTĘ usuwa zaznaczoną nutę. NOWA NUTA usuwa zaznaczenie bez kasowania. Zmiana długości/velocity dotyczy zaznaczonej nuty, a bez zaznaczenia ustawia wartość dla nowych nut. Długość: wartości muzyczne 1/64T ... 2/1, niezależne od siatki; kropka oznacza nutę z kropką, T triolę. REALNA DŁUGOŚĆ pokazuje faktyczną wartość po ograniczeniu do końca patternu lub następnej nuty o tej samej wysokości. Zmiana siatki nie zmienia czasu trwania już istniejących nut ani patternu.
- PADY ON: domyślnie MIDI Note On 36–51 przełącza odpowiednie kroki wybranego rzędu. Przy 32 krokach PADY 17–32 wybiera drugą połowę. W Ustawieniach można zmienić pierwszy numer MIDI lub wybrać tryb PADY: WYBÓR NUT (dotychczasowe wybieranie wysokości). Licznik ODEBRANE NUTY i OSTATNI PAD pozwalają sprawdzić, czy host przekazuje MIDI do wtyczki. MIDI NA ŻYWO jest osobnym trybem przekazywania nut na wyjście; w tym trybie pady nie edytują kroków. Wtyczka nie przejmuje bezpośrednio sprzętowych padów poza wejściem MIDI VST.
- Szary = pusta komórka, zielony = zaprogramowana, niebieski = pozycja, żółty = nuta w aktualnym kroku, pomarańczowa ramka = wybór. W Piano nuty mają ciągłe belki na komórkach, a ich rzeczywista długość jest niezależna od podziału. Pozycja transportu nie jest potwierdzeniem dźwięku odbiornika.
- + PATTERN dziedziczy trasę, KOPIA kopiuje bieżący pattern. Długości patternów są niezależne (polimetria), zaś swing, chance, mute i domyślne velocity dostępne w Ustawieniach. Tempo z MPC. Q-Link w trybie Screen, bank/pokrętło na polu, niezależne dotykowe +/−.

## Song
32 ścieżki w bankach po 4, każda dowolna z 128 tras. Wybierz nagłówek ścieżki, ustaw Wyjście ścieżki. MIDI Z PATTERNU przypisuje trasę wybranego patternu do tej ścieżki (zmienia routing całego wiersza). W Song wyjście ścieżki ma pierwszeństwo, w Pattern routing zapisany w patternie.
- DODAJ / WYBIERZ: dotknij wolnego miejsca, aby wstawić pattern, lub klipu, aby go wybrać. PRZENIEŚ/KOPIUJ: najpierw wybierz klip, potem tryb i dotknij miejsca docelowego; po sukcesie wraca do DODAJ / WYBIERZ. Dotyk ma dwa obszary na segment; docelowa pozycja przyciągana do wybranego podziału, nie do pełnego taktu.
- NA KONIEC: wybrany pattern za ostatnim klipem ścieżki; ZA WYBRANYM: dokładnie za końcem wskazanego klipu, także gdy jest poza siatką, o ile miejsce wolne. KOPIA ZA: kopia wskazanego klipu dokładnie za nim. Kolizje są blokowane, pozostałe klipy nie są automatycznie przesuwane.
- USUŃ, PRZESUŃ < / >, UTNIJ POCZ. / KON., WYDŁUŻ (zapętla materiał), PODZIEL (w pozycji kursora, wybranej dotykiem). Edycja zgodnie z podziałem Song. < KLIP / KLIP > pozwala wskazać kolejny/poprzedni klip w wierszu również przy bardzo gęstych patternach. Zoom i stronicowanie. Żółty = wybrany klip; turkusowy = pozostałe. Pętla, wyciszanie ścieżek, własny koniec w Settings.
- Nie jest to dowolny gest drag-drop: obecne native TUI SDK obsługuje dotknięcia parametrów; przenoszenie/kopiowanie jest dwuetapowe.

## Eksport i ograniczenia
Zatrzymaj MPC. EKSPORT UTWORU MIDI zapisuje SMF typu 1 (port 0–7, kanały, nuty, tempo, dokładny koniec); EKSPORT PATTERNU pojedynczy .mpcpattern. Folder Jerzy Exports obok VST2 Plugins. MIDI nie jest natywnym XPJ ani bezpośrednim wstawieniem klipów do aranżera MPC. Nie wiadomo, czy MPC 3.11 podczas importu zachowa wszystkie porty z pliku MIDI; ponowne przypisanie instrumentów może być wymagane.
Testy programu i symulowanej ALSA nie zastępują prób na fizycznym MPC: w szczególności dostępność wszystkich 8 portów w menu MPC, odświeżanie filmstripów, touch i Q-Link.
