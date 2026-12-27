# Jerzy FLstoodio v0.14.0 — MPC ONE G2 / OS 3.11
Instrument VST2 ARM64 (UID JrPE). MIDI, bez sampli i audio. Nie uruchamiaj go razem ze starszymi FLstoodio (te same nazwy portów). Starsze projekty nie migrują automatycznie po zmianie UID.

## Instalacja i instrumenty
1. Rozpakuj ZIP na nośnik, zachowując VST2 Plugins, lub użyj Jerzy MPC Installer. Włącz External Plugin Support i zrestartuj MPC.
2. Utwórz ścieżkę Plugin z Jerzy FLstoodio oraz osobne ścieżki Drum/Plugin z brzmieniami.
3. W Preferences > MIDI aktywuj Track dla portów Jerzy A–H, w ścieżce instrumentu ustaw wejście na odpowiedni port i kanał 1–16 oraz Monitor In. Nie twórz pętli MIDI. Dostępnych jest 128 kombinacji; Settings pokazuje faktyczną liczbę utworzonych portów.
4. Rack i Piano mają dotykowy Port MIDI, Kanał MIDI i Nazwa instrumentu. Nazwa to etykieta, nie lista wtyczek czytana automatycznie z MPC; instrument wybiera się w MPC przez wejście MIDI. Nazwy własne: Jerzy Names.txt w katalogu głównym nośnika, np. Song=Nowy utwor, H16=Hype Lead, T1=Drums. WCZYTAJ NAZWY w Settings. TEST MIDI wysyła testową nutę na port/kanał patternu.

## Rack i Piano
Dotknij komórki aby dodać/usunąć nutę. WYBIERZ NUTĘ wskazuje bez kasowania; Velocity nuty działa na wskazaną nutę. Kolor szary = pusta, zielony = zaprogramowana, jasnoniebieski = bieżąca pozycja, żółty = nuta w bieżącym kroku, pomarańczowa ramka = wybrana. Oddzielny pasek pozycji nad siatką. LED wskazuje krok transportu, nie potwierdzenie dźwięku odbiornika.
Rack ma 32 kroki lub powiększenie 16. Wybór pada przechodzi do nuty odebranej przez wtyczkę. Piano ma poziomy czas, osiem wierszy nut, nową długość, własną nazwę i trasę patternu. Patterny są wspólne w obu edytorach. + PATTERN dziedziczy dotychczasową trasę, można ją zmienić. Długość i podział w krokach własnej siatki, polimetria. Transport MPC wyznacza tempo. Bank / liczba na polach wskazuje bank Q-Link i pokrętło; tryb Screen. Dotykowe +/− działają niezależnie od Q-Link.

## Song
32 ścieżki w bankach po 4, każda dowolna z 128 tras. Wybierz nagłówek ścieżki, ustaw Wyjście ścieżki. MIDI Z PATTERNU przypisuje trasę wybranego patternu do tej ścieżki (zmienia routing całego wiersza). W Song wyjście ścieżki ma pierwszeństwo, w Pattern routing zapisany w patternie.
- WYBIERZ: wskazuje klip; DODAJ: dotknij wolnego miejsca. PRZENIEŚ/KOPIUJ: najpierw wybierz klip, potem tryb i dotknij miejsca docelowego; po sukcesie wraca do WYBIERZ. Dotyk ma dwa obszary na segment; docelowa pozycja przyciągana do wybranego podziału, nie do pełnego taktu.
- NA KONIEC: wybrany pattern za ostatnim klipem ścieżki; ZA WYBRANYM: dokładnie za końcem wskazanego klipu, także gdy jest poza siatką, o ile miejsce wolne. KOPIA ZA: kopia wskazanego klipu dokładnie za nim. Kolizje są blokowane, pozostałe klipy nie są automatycznie przesuwane.
- USUŃ, PRZESUŃ < / >, UTNIJ POCZ. / KON., WYDŁUŻ (zapętla materiał), PODZIEL (w pozycji kursora, wybranej dotykiem). Edycja zgodnie z podziałem Song. < KLIP / KLIP > pozwala wskazać kolejny/poprzedni klip w wierszu również przy bardzo gęstych patternach. Zoom i stronicowanie. Żółty = wybrany klip; turkusowy = pozostałe. Pętla, wyciszanie ścieżek, własny koniec w Settings.
- Nie jest to dowolny gest drag-drop: obecne native TUI SDK obsługuje dotknięcia parametrów; przenoszenie/kopiowanie jest dwuetapowe.

## Eksport i ograniczenia
Zatrzymaj MPC. EKSPORT UTWORU MIDI zapisuje SMF typu 1 (port 0–7, kanały, nuty, tempo, dokładny koniec); EKSPORT PATTERNU pojedynczy .mpcpattern. Folder Jerzy Exports obok VST2 Plugins. MIDI nie jest natywnym XPJ ani bezpośrednim wstawieniem klipów do aranżera MPC. Nie wiadomo, czy MPC 3.11 podczas importu zachowa wszystkie porty z pliku MIDI; ponowne przypisanie instrumentów może być wymagane.
Testy programu i symulowanej ALSA nie zastępują prób na fizycznym MPC: w szczególności dostępność wszystkich 8 portów w menu MPC, odświeżanie filmstripów, touch i Q-Link.
