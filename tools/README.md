# Werkzeuge für Klang und Tests

Alle Befehle aus dem Hauptordner. Benötigt Python 3 mit numpy und scipy.

    c++ -O3 -ffast-math -std=c++17 -shared -fPIC tools/lib.cpp src/Params.cpp src/Presets.cpp -o tools/lib.so
    python3 tools/chk.py      # Stimmung, Pegel und CPU-Last aller Driver und Effekte
    python3 tools/genpre.py   # erzeugt src/factory.inc (Werksklänge) neu, danach Plugin bauen
    python3 tools/stimmung.py # prüft die Stimmung der Werksklänge
    python3 tools/fit.py      # passt Klänge an eigene Aufnahmen in wav/ an, schreibt tools/fit.json

Die Aufnahmen für `fit.py` liegen nicht im Repository.

Neue Klänge: eine Zeile in `tools/klaenge.txt` ergänzen (Name | Rezept | Werte), dann `genpre.py` starten und die Bibliothek neu bauen. Die Grundrezepte stehen in `tools/rezepte.py`.
