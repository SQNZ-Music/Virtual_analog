# Saitenwerk

Physical-Modeling-Synthesizer als VST3 für Windows und Mac. Ein Impuls, eine Welle oder Rauschen regt je Element zwei gekoppelte Saiten an. Das Konzept orientiert sich am F/VA-Verfahren des Yamaha VP1 von 1994.

![Spielansicht](docs/spielen.png)

[Hörprobe (MP3)](docs/hoerprobe.mp3) · [Klangbrowser](docs/browser.png) · [Ansicht „Klang“](docs/klang.png) · [Ansicht „Modulation“](docs/modulation.png)

## Mac

    git clone https://github.com/SQNZ-Music/Virtual_analog.git
    cd Virtual_analog
    ./bauen_mac.sh

Das Skript baut für Apple Silicon und Intel (ab macOS 10.15) und installiert nach `~/Library/Audio/Plug-Ins/VST3`. Nötig sind nur die Command Line Tools (`xcode-select --install`). Der Ordnerpfad darf keine Leerzeichen enthalten. Mit `--nur-bauen` bleibt das Plugin in `bin/`.

## Windows

Unter **Actions** den neuesten Lauf öffnen und `Saitenwerk-Windows-VST3` laden. Den Ordner `Saitenwerk.vst3` nach `C:\Program Files\Common Files\VST3` kopieren und in der DAW neu scannen. Das Plugin ist nicht signiert.

Selbst bauen geht unter Linux oder WSL mit `./bauen_windows.sh`.

## Spielen

- **Scenes:** überblenden stufenlos zwischen drei Stellungen aller Controller. Ein bewegter Regler wird in der nächstliegenden Scene gespeichert.
- **Lichtkugel:** steuert zwei Ziele zugleich.
- **Regler:** Umschalt = fein, Doppelklick = Wert des Klangs, Mausrad geht auch.
- **Klänge:** 431 Werksklänge in 13 Kategorien. Ein Klick auf den Klangnamen öffnet den Browser.
- **Elemente:** bis zu acht je Klang.
- **Stimmen:** „Original“ teilt wie das Vorbild 16, 8, 5 oder 4 Stimmen auf (ab vier Elementen immer 4). „16 Stimmen“ hebt das auf und braucht mehr Rechenleistung.

| MIDI | Funktion |
|---|---|
| CC1, CC13 | Mod 1, Mod 2 |
| CC16, CC17 | Ball X, Ball Y |
| CC18, CC19 | Slider 1, Slider 2 |
| CC4, CC2 | Fußpedal, Blaswandler |
| CC64 | Sustain |
| Aftertouch, Pitchbend | frei zuweisbar, ± 2 Halbtöne |

Eigene Klänge speichert die DAW.

## Aufbau

| Pfad | Inhalt |
|---|---|
| `src/Engine.hpp` | Klangerzeugung, unabhängig vom Plugin-Framework |
| `src/Params.*`, `src/Presets.cpp`, `src/factory.inc` | Parameter und Werksklänge |
| `src/Plugin.*`, `src/UI.cpp` | Plugin-Hülle und Oberfläche |
| `tools/` | Klangtests, Preset-Generator, Anpassung an Aufnahmen |
| `dpf/` | [DISTRHO Plugin Framework](https://github.com/DISTRHO/DPF), Stand `b2db699` |

## Rechtliches

Unabhängiges Projekt ohne Originaldaten und ohne Verbindung zu Yamaha. DPF steht unter der ISC-Lizenz (`dpf/LICENSE`), die Schrift Oxanium unter der SIL OFL 1.1 (`src/OFL.txt`).
