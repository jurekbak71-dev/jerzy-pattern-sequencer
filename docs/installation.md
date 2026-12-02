# Jerzy MIDI Live 0.3.0 na karcie SD

1. Sprawdź, czy MPC ma OS 3.10.1 lub nowszy i włącz **Preferences → Enhancements (Beta) → Enable Enhancements → External Plugin Support**.
2. Rozpakuj archiwum SD do katalogu głównego karty. Sprawdź ścieżkę `VST2 Plugins/Jerzy - VST - Jerzy MIDI Live/plugin.json`.
3. Otwórz pusty projekt i wstaw jedną instancję **Jerzy MIDI Live** jako instrument z **External Plugins**. Sekwencer zaczyna z wyłączonym **Enabled**.
4. Otwórz Preferences → MIDI i włącz Track dla obu portów, jeśli są widoczne. Skonfiguruj osobne ścieżki odbiorcze i włącz monitorowanie wejścia. Szukaj klienta **Jerzy MIDI Live** i portów **Jerzy A** dla kanałów 1–8 oraz **Jerzy B** dla 9–16. Ścieżka wtyczki powinna wykluczać własne porty z wejścia.
5. Ustaw **Enabled**, naciśnij **PLAY START**. Na każdym kanale prototyp wysyła dwudźwięk. Na kanale 1 pierwsza para to nuty 36 i 43, na kanale 9 to 52 i 59. **Transpose** zmienia wysokość kolejnych akordów, a **Velocity** ich dynamikę.
6. Sprawdź **STOP**, skok transportu i pętlę. Przełącz **Panic** na On, aby wygasić odtwarzanie i wysłać CC64=0, CC123 i CC120. Ustaw Off, aby wznowić.
7. Do odinstalowania usuń folder tej wtyczki z karty. Pozostałe pliki projektu i systemu są niezależne od instalacji.

Pakiet przeszedł walidację SDK. Ładowanie na urządzeniu, odświeżanie portów po wstawieniu wtyczki, Q-Link i odbiór przez natywne ścieżki wymagają próby na One G2. Komunikat „ALSA ready” oznacza utworzenie portów, a subskrypcje odbiorcze sprawdza się osobno. Po błędzie wysyłki prototyp przechodzi w stan „MIDI fault” i wymaga ponownego wstawienia. Skrypt `tools/device-diagnostics.sh` odczytuje wersję ELF, model i stan ALSA w istniejącej powłoce urządzenia.

## Dwa patterny na ekranie MPC

W zakładce **MIDI** ustaw **Enabled** i **Patterns**. **Pat A** i **Pat B** mają po osiem kroków. Wybierz nutę albo **Rest**, ustaw **Length** na liczbę kroków od 1 do 8 i wybierz **Port**, **Channel** oraz **Velocity** niezależnie dla każdego patternu. Domyślne trasy to Jerzy A / kanał 1 i Jerzy B / kanał 9. Włącz **Monitor → In** na obu ścieżkach odbiorczych. Kroki są szesnastkami. Globalne **Transpose** steruje obiema partiami.

Zapisz projekt MPC, zamknij go i otwórz ponownie. Sprawdź nuty i routing obu patternów. Przy wymianie 0.1.0 zastąp cały folder wtyczki jedną wersją. Zachowano identyfikator VST2, nazwy portów i wcześniejsze parametry. **Patterns** domyślnie jest wyłączone, co zachowuje tryb demonstracyjny.

Jeśli po wymianie skórka pokazuje poprzednią kartę, uruchom MPC ponownie, żeby odświeżyć widok. Wersja formatu skórki pozostaje 0.1.0.0 zgodnie z wymaganiem walidatora SDK.

W 0.2.1 wysokość nuty i velocity zmienia się poziomym przeciągnięciem suwaka lub pokrętłem Q-Link. Nazwa nuty i pauza **Rest** nadal są wyświetlane w każdym kroku.

## Próba Playlist 0.3.0 na MPC One G2

1. Zainstaluj folder wtyczki z ZIP na kartę SD. Po wymianie skórki zamknij instancję i uruchom MPC ponownie.
2. W projekcie ustaw istniejące dwa odbiorniki na **Monitor → In**. Dla tej próby perkusja korzysta z **Jerzy A / kanał 1**, bas z **Jerzy B / kanał 1**.
3. W zakładce **MIDI** ustaw **Enabled → On** oraz **Song → On**. Wciśnij PLAY START od początku sekwencji MPC. Tempo pochodzi z MPC.
4. Przy 120 BPM perkusja powtarza jednotaktowy wzór przez cztery takty. Bas ma pattern długości trzech ćwierćnut i instancję długości piętnastu ćwierćnut. Na początku taktu 3 druga instancja perkusji zawiera dodatkowy hi-hat MIDI 42 w połowie pierwszej ćwierćnuty. To test powiązania patternów oraz Make Unique w silniku.
5. Wciśnij STOP, zmień pozycję i sprawdź, czy nie zostają zawieszone nuty. Zapisz projekt i otwórz go ponownie. **Song** powinien pozostać włączony.

Utwór testowy jest na tę próbę zaszyty w bibliotece VST. Natychmiastowa edycja nut i bloków na ekranie MPC nie jest jeszcze podłączona. Zakładki **Pat A** i **Pat B** działają po wyłączeniu **Song** i włączeniu **Patterns**.
