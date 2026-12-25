# Jerzy Pattern Sequencer MPC

Projekt składa się obecnie z dwóch działających prototypów. **Jerzy MIDI Live 0.2.0** to instrument VST2 z dwoma zapisywanymi patternami edytowalnymi na ekranie MPC. Odtwarza patterny z transportu MPC przez ALSA i zachowuje tryb demonstracyjny routingu. **Edytor przeglądarkowy** pozwala edytować nuty i klipy, odtwarzać je przez Web MIDI oraz zapisywać projekt JSON. Edytor przeglądarkowy i instrument VST2 mają oddzielne formaty danych i tory MIDI. Integracja Piano Roll na ekranie MPC jest otwarta.

- [Audyt techniczny](docs/audit.md)
- [Instalacja prototypu na SD](docs/installation.md)
- [Stan etapów i odbiór sprzętowy](docs/verification.md)

## Lokalna kompilacja

Na Linuksie potrzebne są Git, Python 3, kompilator C++, nagłówki `libasound2-dev` i Zig 0.15.2. Testy edytora wymagają Node.js 22 lub nowszego.

```bash
git clone https://github.com/inmusic-software/mpc-plugin-builder-sdk.git ../mpc-plugin-builder-sdk
git -C ../mpc-plugin-builder-sdk checkout c2a720c87dd68cec2d95fe0382099f9b279c3707
export MPC_SDK="$(realpath ../mpc-plugin-builder-sdk)"
export ZIG="$(command -v zig)"
tools/test.sh
tools/build.sh
```

Skrypt buduje wyłącznie AArch64 (MPC One Gen 2) oraz lokalną bibliotekę testową, sprawdza pakiet walidatorem SDK i zapisuje ZIP w `artifacts/`. Skrypt kopiuje publiczne nagłówki ALSA z /usr/include/alsa do tymczasowego katalogu projektu na czas kompilacji Zig. Na ARM uruchomieniowo potrzebna jest systemowa `libasound.so.2`.

## Edytor przeglądarkowy

```bash
python3 -m http.server 8765 --bind 127.0.0.1 --directory editor
```

Otwórz `http://127.0.0.1:8765`. **Piano Roll** odtwarza wybrany pattern, a **Playlist** odtwarza aranżację. Dotknięcie linijki ustawia pozycję startową. Dotknięcie siatki dodaje element, przeciągnięcie przesuwa go, a chwyt na prawej krawędzi zmienia długość. Dolny wykres edytuje velocity. **Wyjścia MIDI** uruchamia Web MIDI w przeglądarce z obsługą tego API. Możesz przypisać dwa wyjścia. Edycja działa również bez wyjścia, z widocznym playheadem.

Test przeglądarkowy uruchamia się poleceniem `node tests/editor.browser.cjs` przy działającym serwerze i zainstalowanym Playwright oraz Chromium.

## Jerzy FLstoodio 0.6.0
Adds a native selectable-bank/track rack (16 × 16 × 32) and two graphical step pages.
See docs/installation.md. The original modes remain available.

## FLstoodio 0.8.0
Four native tabs: Step Seq, Song, Piano, Settings. See docs/installation.md.
New shared pattern and clip state; dedicated VST integration regression.

0.8.0 is a fresh native MIDI architecture: canonical shared MIDI notes, explicit
clip routes, horizontal Piano Roll, pad note input, discrete native menu overlays,
labelled Q-Links, diagnostics and per-song aliases. The older browser editor remains
separate. No audio sample playback has been added in this release.
