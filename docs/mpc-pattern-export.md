# Eksport natywnych patternów MPC — próba 2026-12-22

Most między istniejącym edytorem Jerzy Pattern Sequencer a natywnym GRID MPC.
Nie zmienia pluginu VST2, routingu ALSA ani dotychczasowych plików projektów.

## Użycie

1. W edytorze wybierz pattern w Piano Roll i naciśnij **Eksport MPC**.
   W Playlist wybierz klip z interesującej ścieżki i naciśnij ten sam przycisk.
   Eksport Playlist obejmuje wszystkie klipy z tej ścieżki, również powtórzenia,
   przesunięcia, przerwy i miejsca przycięcia. Eksportuj kolejne ścieżki osobno.
2. Skopiuj powstały plik .mpcpattern na USB/SD.
3. Na MPC zapisz bieżący projekt, otwórz nowy testowy projekt, dodaj pustą ścieżkę
   instrumentu i ustaw długość sekwencji co najmniej taką, jak podał edytor.
4. Zatrzymaj transport, wybierz tę ścieżkę, w Browser włącz filtr patternów,
   wskaż plik i wybierz Load. Sprawdź GRID, liczbę i długość nut, velocity.
   To procedura do weryfikacji na MPC One (3.11), nie potwierdzony test sprzętowy.
   Import może zastąpić istniejące nuty. Nie używaj na niezapisanej ścieżce.

Plik zawiera zdarzenia nutowe, nie instrumenty, próbki, ustawienia routingu,
tempo czy automatykę. Długość ilości taktów zakłada 4/4. Wyjściowa długość
patternu w formacie MPC ma specjalną wartość 64-bitową. Pusty eksport i
łączenie różnych tras MIDI w jeden plik są zablokowane. Odtwarzanie MIDI
w edytorze i Make Unique pozostają niezależne.

## Podstawa techniczna i granica weryfikacji

- [MPC CHORD TRACK 2, wydanie 2.0.0](https://github.com/dnkkit/MPC-CHORD-TRACK/releases/tag/chord-track-2-v2.0.0),
  DIRECT.md i archiwum źródłowe (pattern_file.h): struktura JSON zdarzeń
  i 960 impulsów na ćwierćnutę. Kod Jerzy napisany niezależnie,
  bez kopiowania implementacji Chord Track.
- [Oficjalne API kontrolerów MPC](https://github.com/inmusic-software/mpc-sdk/blob/main/features/code/midi-controller-scripts/docs/api-reference.md):
  mpc.project.Load(), SaveTrack(), CreateNoteEvent(). Dokumentacja nie wystarcza
  do potwierdzenia zapisu przez CreateNoteEvent (brak osobnej opisanej operacji insert).
- [MPC Standalone OS 3.4 User Guide](https://cdn.inmusicbrands.com/akai/MPC3-NI/MPC%20Standalone%20OS%20-%20User%20Guide%20-%20v3.4.pdf#page=133):
  Browser obsługuje filtr patternów i polecenie Load. Nie jest to dowód
  zgodności naszego eksportu z firmware 3.11.

Oryginalny plugin Chord Track 2 jest deklarowany dla XL / Live III;
weryfikacja One wymaga testu. Nie instalujemy jego kontrolera, nie modyfikujemy
projektu automatycznie, nie ingerujemy w system MPC. Po pomyślnym imporcie
kolejny etap: dedykowana, ograniczona ścieżka zapisu z pluginu do GRID.
