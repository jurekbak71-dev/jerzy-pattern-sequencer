# Raport etapów

## Aktualizacja 0.3.0

- **Wykonano.** Podłączono silnik Song do instrumentu VST2. Wyjście korzysta z dwóch już sprawdzonych sprzętowo portów ALSA. Zakładka MIDI udostępnia Song. Testowy utwór odtwarza perkusję i bas z oddzielnych patternów, powiązane instancje oraz Make Unique.
- **Zweryfikowano.** Lokalny test integracyjny wywołuje VST2, przetwarza transport i sprawdza wiadomości na symulowanym ALSA. Potwierdza początek perkusji i basu oraz dodatkową nutę unikalnej instancji po skoku do 8,5 ćwierćnuty.
- **NIEZWERYFIKOWANE.** Routing, odtwarzanie całości i zapis przełącznika Song na One G2 wymagają fizycznej próby. Przykład jest wkompilowany i nie jest jeszcze edytowalną Playlist na ekranie urządzenia.
- **Artefakty.** [Pakiet SD](../artifacts/Jerzy-MIDI-Live-0.3.0-SD.zip) · [Testy](../artifacts/tests-0.3.0.log) · [Build](../artifacts/build-0.3.0.log).

## Aktualizacja 0.2.1

- **Sprzęt, relacja użytkownika dla 0.2.0.** Użytkownik potwierdził działanie wersji na MPC One G2 i zgłosił, że wygląd interfejsu wymaga poprawy. Poszczególnych prób odbiorczych tej wersji nie udokumentowano oddzielnie.
- **Wykonano.** Układ dwóch sekcji kroków oraz osobnej sekcji routingu i pętli. Akcent miętowy dla A i bursztynowy dla B. Kroki i velocity są teraz suwakami z podpisem i wartością. Zachowano mapowania Q-Link, identyfikatory parametrów i dotychczasowe zachowanie silnika.
- **Testy.** Kompilacja ARM, walidacja SDK i regresja sekwencera na lokalnym symulatorze ALSA. Wygląd skórki i obsługę suwaków na fizycznym One G2 trzeba sprawdzić po instalacji.
- **Źródła i artefakty.** [Projekt skórki](../plugin/ui.json) · [Generator teł](../tools/draw_skin.py) · [Wynik kompilacji](../artifacts/build-0.2.1.log) · [Log testów](../artifacts/tests-0.2.1.log).

## Aktualizacja 0.2.0

- **Sprzęt, relacja użytkownika dla 0.1.0.** MPC One G2 wykrywa porty ALSA. Dwie natywne ścieżki grają równocześnie także po zmianie aktywnej ścieżki, gdy odbiorniki mają Monitor → In. Transport, Transpose i Panic działają. Użytkownik potwierdził przywrócenie działającego układu po zapisie oraz wyłączeniu i ponownym włączeniu urządzenia. Test nie obejmował pełnej matrycy 16 kanałów, pomiaru czasu ani nagrania audio.
- **Wykonano w 0.2.0.** Dodano natywne zakładki dwóch patternów. Każdy ma do ośmiu monofonicznych kroków, osobny port i kanał, długość i velocity. Oba patterny odtwarzają się równocześnie. Przełącznik Patterns zachowuje dostęp do wcześniejszego demo.
- **Zweryfikowano lokalnie.** Testy obejmują niezależne długości, pauzę, transpozycję, zawijanie pętli, zwolnienie nuty na wcześniejszej trasie przy zmianie portu i wspólną nutę obu partii. Test VST2 wczytuje chunk do nowej instancji i sprawdza zapisane nuty, velocity, port i kanał na symulowanym ALSA oraz Panic na niestandardowej trasie.
- **Niezweryfikowane i niewykonane.** Fizyczny odbiór i ponowne otwarcie projektu z patternami 0.2.0. Natywny Piano Roll i Playlist pozostają otwarte. Zakładki kroków służą do potwierdzenia zapisu edytowalnych nut i routingu.
- **Artefakty.** [Pakiet 0.2.0](../artifacts/Jerzy-MIDI-Live-0.2.0-SD.zip) · [Kompilacja](../artifacts/build-0.2.0.log) · [Testy](../artifacts/tests-0.2.0.log) · [Symulator](../artifacts/host-sim-0.2.0.log).

## Etap 0 · audyt

- **Wykonano.** Przegląd kodu, kontraktu SDK, skryptów budowania i generowania skórek, historii, licencji, testów upstream i otwartych zgłoszeń. Wybrano zwykły instrument VST2 z wyjściem ALSA.
- **Zweryfikowano.** Architektura One G2 na podstawie publicznej analizy drzew urządzeń i obrazu Gen2, kontrakt VST2 i odrzucanie standardowego MIDI OUT przez hosta, precedens alternatywnego routingu ALSA. Ustalono granice skórek.
- **Testy.** Weryfikacja dokumentacyjna i kodu z podanymi rewizjami.
- **Niezweryfikowane i niewykonane.** Fizyczny rozmiar i tryb ekranu egzemplarza użytkownika, aktualne repozytorium i licencja portu Groover, interaktywny renderer natywny na ACVA3.
- **Źródła i artefakty.** [Audyt, rejestr licencji, API i macierz ryzyka](audit.md) · [Plan pierwszego przekroju](implementation.md).

## Etap 1 · środowisko

- **Wykonano.** Skrypty budowania, walidacji, pakowania i diagnostyki, workflow GitHub Actions oraz dokumentację SD. SDK przypięte do rewizji `c2a720c87dd68cec2d95fe0382099f9b279c3707`, Zig do `0.15.2`.
- **Zweryfikowano.** ELF64 AArch64 i ELF32 ARM, eksport `VSTPluginMain`, wymóg GLIBC 2.27, zgodność charakterystyk obu bibliotek z manifestem, TUI i pliki Q-Link. Walidator końcowy zwrócił 0 błędów i 0 ostrzeżeń.
- **Testy.** Kompilacja cross i natywna, walidacja SDK oraz kontrola integralności ZIP. Workflow dodany do repozytorium lokalnego.
- **Niezweryfikowane i niewykonane.** Uruchomienie w GitHub Actions i instalacja z SD na fizycznym egzemplarzu.
- **Źródła i artefakty.** [Kompilacja](../tools/build.sh) · [Log budowania](../artifacts/build.log) · [ZIP SD](../artifacts/Jerzy-MIDI-Live-0.1.0-SD.zip) · [Instalacja](installation.md).

## Etap 2 · MIDI LIVE Proof of Concept

- **Wykonano.** Instrument jest niemy. Aktywacja przełącznikiem, dwa nazwane porty ALSA, 16 kanałów, dwudźwięki z regulacją transpozycji i velocity, PPQ, nuty na granicy bloku i pętli, zwolnienie na STOP i skoku, Panic. Warstwa wyjścia koduje też wiadomości CC, Pitch Bend, Program Change i obie postaci aftertouch. Demo emituje nuty oraz komunikaty CC potrzebne do Panic.
- **Zweryfikowano.** Na komputerze wywołania VST2 przepływają przez scheduler, kolejkę i worker aż do testowej implementacji ABI ALSA. Kierowanie do subskrybentów, 16 kanałów, dwa porty, równoczesne nuty, STOP, Panic i osiem cykli ładowania są objęte asercjami. Test kolejki obciąża ją współbieżnie 500 000 wiadomości i sprawdza przepełnienie.
- **Testy.** Scheduler i integracja pod ASan/UBSan. Wyłączony LeakSanitizer ze względu na konflikt jego odczytu procesu z sandboxem. Host simulator wykazał 18 zaliczeń z jednym oczekiwanym ostrzeżeniem o ciszy instrumentu. Symulacja hosta potwierdziła zapis i odczyt pięciu parametrów VST oraz bezpieczne odrzucenie wadliwego chunku. Konsola symulatora zgłosiła brak `/dev/snd/seq` przy próbie otwarcia rzeczywistej ALSA.
- **Niezweryfikowane i niewykonane.** Subskrypcje i odbiór przez MPC, zachowanie przy zmianach projektu, pomiary latencji, jittera, dryfu i CPU na One G2. Demo wysyła zdarzenia na poziomie bloków i ma ustalony routing. Automatyzacja kontrolerów, nagrywanie i pełny silnik czasu pozostają otwarte. Realne próby po utracie subskrypcji i pod obciążeniem DSP pozostają otwarte.
- **Źródła i artefakty.** [Adapter VST](../plugin/src/plugin.cpp) · [SPSC i scheduler](../plugin/src) · [Testy](../artifacts/tests.log) · [Host simulator](../artifacts/host-sim.log).

## Etap 3 · interaktywny Proof of Concept

- **Wykonano.** Płótno dostępne w przeglądarce, dotykowe dodawanie, przeciąganie, zmiana długości, usuwanie, powielanie, zoom, przewijanie, playhead, edytor velocity i przydział nazw perkusyjnych.
- **Zweryfikowano.** Chromium w logicznym widoku 1280×800. Test wykonał dotknięcia, przesunięcie, zmianę długości, edycję velocity i usunięcie nuty, Undo, powielenie i przesuwanie klipu, Make Unique, zapis i odczyt. Test modelu wyjścia przeglądarkowego sprawdza bajty MIDI, port i Note Off na symulowanym wyjściu.
- **Niezweryfikowane i niewykonane.** Natywny Piano Roll i Playlist na ekranie MPC. Istnieje strona natywna skórki sterująca prototypem MIDI. Edytor przeglądarkowy ma własny transport i model stanu. Połączenie edytora z wtyczką pozostaje otwarte.
- **Źródła i artefakty.** [Edytor](../editor/index.html) · [Test przeglądarkowy](../tests/editor.browser.cjs) · [Log Chromium](../artifacts/editor.log).

## Etapy 4–9 · postęp i pozostałe kryteria

- **Wykonano częściowo w edytorze.** Pattern z niezależnym ID i routingiem, powiązane klipy, Make Unique, długość niezależna od patternu, przycinanie i powtórzenia, tryb odtwarzania wybranego patternu i aranżacji, Undo/Redo oraz wersjonowany JSON.
- **Testy.** Powiązania, Make Unique, niezależna długość, przycinanie, odtwarzanie testowe, round trip JSON, wadliwy format i osierocone ID.
- **Niewykonane.** Integracja silnika patternów i aranżera z hostem, wielokrotne zaznaczanie i reszta narzędzi Piano Roll, zaawansowany transport, metrum i groove, nagrywanie z padów i MIDI, odtworzenie całego projektu na MPC, zweryfikowany eksport audio, profilowanie sprzętowe, funkcje rozszerzone i Channel Rack.
- **Źródła i artefakty.** [Model projektu](../editor/project.mjs) · [Test modelu](../tests/project.test.mjs).

## Próba odbioru na urządzeniu

1. Na czystym projekcie załaduj jedną instancję z SD. Zapisz model, wersję OS, widok skórki oraz reakcję czterech Q-Linków. Sprawdź wykrycie obu portów w Preferences → MIDI.
2. Przypisz dwa instrumenty testowe z krótkim atakiem do portów i kanałów. Sprawdź pełną matrycę 16 kanałów, polifonię, STOP, PLAY START, skok, pętlę i Panic. Po zapisie zamknij projekt, wyłącz urządzenie i zweryfikuj porty oraz odbiór po ponownym uruchomieniu.
3. Nagraj na rozdzielonych kanałach audio impuls referencyjny z natywnej ścieżki i impulsy instrumentu sterowanego przez ALSA. Powtórz przy różnych rozmiarach bloku, automatyzacji BPM, dużej liczbie zdarzeń i wysokim obciążeniu DSP. Z osi próbek oblicz rozkład odchyleń i trend w czasie. Zanotuj opuszczone oraz powtórzone impulsy.
4. W pustym projekcie sprawdź zachowanie Mixdown i Bounce przy ustawieniu Enabled na On. Porównaj liczbę i położenie zdarzeń z nagraniem uzyskanym przez wejście wewnętrznego resamplingu na ścieżce audio podczas PLAY w normalnym tempie. Zapisz rezultat WAV i zweryfikuj odsłuchem oraz pomiarem. Do pozostałych prac używaj zwykłego PLAY, a przed innymi eksportami wyłącz Enabled.
