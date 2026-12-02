# Jerzy MIDI Live 0.1.0 na karcie SD

1. Sprawdź, czy MPC ma OS 3.10.1 lub nowszy i włącz **Preferences → Enhancements (Beta) → Enable Enhancements → External Plugin Support**.
2. Rozpakuj archiwum SD do katalogu głównego karty. Sprawdź ścieżkę `VST2 Plugins/Jerzy - VST - Jerzy MIDI Live/plugin.json`.
3. Otwórz pusty projekt i wstaw jedną instancję **Jerzy MIDI Live** jako instrument z **External Plugins**. Sekwencer zaczyna z wyłączonym **Enabled**.
4. Otwórz Preferences → MIDI i włącz Track dla obu portów, jeśli są widoczne. Skonfiguruj osobne ścieżki odbiorcze i włącz monitorowanie wejścia. Szukaj klienta **Jerzy MIDI Live** i portów **Jerzy A** dla kanałów 1–8 oraz **Jerzy B** dla 9–16. Ścieżka wtyczki powinna wykluczać własne porty z wejścia.
5. Ustaw **Enabled**, naciśnij **PLAY START**. Na każdym kanale prototyp wysyła dwudźwięk. Na kanale 1 pierwsza para to nuty 36 i 43, na kanale 9 to 52 i 59. **Transpose** zmienia wysokość kolejnych akordów, a **Velocity** ich dynamikę.
6. Sprawdź **STOP**, skok transportu i pętlę. Przełącz **Panic** na On, aby wygasić odtwarzanie i wysłać CC64=0, CC123 i CC120. Ustaw Off, aby wznowić.
7. Do odinstalowania usuń folder tej wtyczki z karty. Pozostałe pliki projektu i systemu są niezależne od instalacji.

Pakiet przeszedł walidację SDK. Ładowanie na urządzeniu, odświeżanie portów po wstawieniu wtyczki, Q-Link i odbiór przez natywne ścieżki wymagają próby na One G2. Komunikat „ALSA ready” oznacza utworzenie portów, a subskrypcje odbiorcze sprawdza się osobno. Po błędzie wysyłki prototyp przechodzi w stan „MIDI fault” i wymaga ponownego wstawienia. Skrypt `tools/device-diagnostics.sh` odczytuje wersję ELF, model i stan ALSA w istniejącej powłoce urządzenia.
