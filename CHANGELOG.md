## 0.15.0
- Rack defaults to sixteen large touch steps across four lanes; optional 32.
- Musical note values in ticks independent of grid; selected note resize/delete, duration readout and continuous Piano bars; grid changes no longer round pattern length.
- Default pad MIDI input toggles corresponding step; configurable first note, bank, pitch-select option, diagnostic incoming MIDI count.
- Song selects or inserts on one touch. Explicit track route retained; move/copy/trim/append and MIDI export preserved.
- VST UID JrPF. Old projects do not migrate automatically across UIDs.

## 0.12.0 — Audio input and ergonomic layout

- Stereo VST2 insert, real input monitor/peak, record into a WAV file and add independent Song clip.
- 8-row touch file browser with system root and direct sample/Song loading; larger Step and Song controls.
- Persist selected clip, note and view metadata in extra state. Physical MPC input and pad delivery remain unverified.

# Historia zmian

## 0.3.0 · próba Playlist na MPC

- Silnik Playlist jest podłączony do VST2 i wysyła MIDI przez istniejące porty ALSA.
- Utwór testowy zawiera dwie niezależne długości patternów, powiązane instancje i Make Unique.
- Przełącznik Song zachowuje stan w projekcie. Test VST2 sprawdza routing i dodatkową nutę unikalnej instancji.


## 0.2.1 · skórka MPC

- Wizualny podział kroków, routingu i pętli. Osobne akcenty kolorystyczne patternów A i B.
- Suwaki z czytelnymi wartościami nut i velocity. Mapowania Q-Link i stan VST2 zachowane.

## 0.2.0 · prototyp

- Dwa niezależne, zapisywane patterny edytowane w natywnych zakładkach.
- Własny port, kanał, długość i velocity każdego patternu.
- Wspólny transport dla demo i patternów oraz Panic dla tras użytych przez patterny.
- Test odtworzenia patternów i routingu po wczytaniu stanu VST2.

## 0.1.0 · prototyp · 2026-12-02

- Instrument VST2 do testowania transportu MPC i routingu przez ALSA, z dwoma portami i 16 kanałami.
- Pakiet SD dla ARM64 i ARMv7, walidacja SDK, skórka sterowania i konfiguracja Q-Link.
- Prototyp przeglądarkowy Piano Roll i Playlist, powiązane patterny, Make Unique, Undo/Redo i wersjonowane pliki JSON.
- Testy silnika, wątku wyjścia, kolejki, modelu danych i edycji w Chromium.

## Rozwój po 0.2.1 · bez wydania sprzętowego

- Wyodrębniono model Song dla niezależnych patternów, nut i instancji Playlist.
- Dodano lokalny test połączonego odtwarzania i Make Unique.
- Zidentyfikowano granicę oficjalnego API dotyku przed projektowaniem natywnego Piano Roll.

## Eksperymentalny most MPC — 2026-12-22 (edytor, bez wydania VST2)

- Eksport wybranego patternu z Piano Roll lub ścieżki z Playlist do pliku
  .mpcpattern; zachowuje pozycje, długości, pitch i velocity, powtórzenia oraz przycięcia.
- Blokada pustego eksportu, pomieszanych tras i nadmiernej liczby zdarzeń.
- Testy modelu i eksportu. Import na sprzęcie MPC One 3.11 wymaga potwierdzenia.
- Szczegóły: docs/mpc-pattern-export.md.

## 0.5.0 — Jerzy Pattern Studio (eksperymentalna)
- Native Export tab writes editable pattern A/B, 1–16 bars, to new .mpcpattern files.
- Worker-thread file output, stopped transport, arm on OFF, no overwrite.
- New plugin ID and menu name; keeps prior 0.3.2 source's controls.
- Hardware import still requires test; no automatic replacement of native GRID.

## 0.6.0 — Jerzy FLstoodio
- Separate plugin UID JrP6; preserves legacy modes.
- 16 banks × 16 tracks × 32 pitch/rest steps; MIDI routing, length, velocity, mute/solo, deterministic chance, swing, bank copy and project chunk serialization.
- Rack selected-track MPC pattern export with swing and chance.

## 0.7.0 — native Step Seq / Song / Piano / Settings
- Separate UID JrP7 and new state schema; previous version available unchanged.
- 32 live step toggles with per-step pitch, shared numbered pattern library.
- Song placement/removal by route and bar; Piano Roll polyphonic tap editing,
  grid, duration, octave and time paging; transport synced to MPC.
- Native parameter-bound graphical interface, export and copy pattern.

## 0.8.0 — 2026-12-25
- One canonical MIDI note vector per pattern; Step and Piano share selection and data.
- Song clips carry explicit output routes; no rejection for a different default preview route.
- Horizontal Piano Roll, separate blue playhead LEDs, labelled Q-Link banks and discrete menu overlays.
- Pad MIDI input edits steps in either 16-pad bank. No unsupported physical pad-light API.
- Explicit MIDI test note; ALSA receiver and send/error counters, host-clock diagnostic, per-route send failures no longer permanently disable all routes.
- Project title and instrument aliases stored in chunk; role choices or Jerzy Names.txt import, host-managed preset file name.
- Audio investigation: SDK outputs support stereo PCM, but external sample browser and direct audio track APIs are not exposed by the VST wrapper. Separate follow-up: non-real-time WAV decoder/cache, audio scheduling and mixing tests, file reference persistence. No audio controls that pretend to work.

## 0.9.0
- Pattern grid/length independent per pattern; triplets, global velocity, individual step velocity and swing on grid.
- Song repeat counts, variable placement grid and host-cycle unrolling.
- Native direct touch controls; audio tab with WAV sampler, linear playback and waveform peak overview.

## 0.11.0
- Fixed arrangement tracks, independent clock, exact append, song endpoint and loop, per-note velocity, fine length controls, 4-knob bank labels, drive WAV browser and preview.

## 0.14.0
- 8 portów MIDI Jerzy A-H, 128 tras, stan C z odczytem starszych stanów.
- Piano: bezpośredni port/kanał/nazwa instrumentu, dotykowe operacje.
- Song: wybierz, dodaj, przenieś/kopiuj przez dotknięcie celu, dokładne wstawianie za klipem, pełne przyciski trim/split/extend, przypisanie MIDI z patternu.
- Kontrastowe filmstripy stanu i osobny pasek pozycji, polskie opisy, szybsze odświeżanie.
