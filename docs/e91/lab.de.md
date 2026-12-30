# Parkmenü im Emulator

Die Testumgebung nutzt macOS, Python mit Pillow, einen lokalen SH-4-Emulator und die eigene CIC-Sicherung. Die Kameraansicht verwendet ein simuliertes Parkhaus. Für die optionalen 15 Sekunden mit der MacBook-Kamera ist FFmpeg erforderlich.

## Vorbereitung

1. Das Projekt und den eingerichteten [BMW CIC Emulator](https://github.com/isaacrivas10/bmw-cic-emulator) als benachbarte Ordner ablegen. Der Emulatorordner heißt `bmw-cic-emulator`. Benötigt werden dessen Python-Umgebung, der QEMU-Build mit Videoebene und das E91-Profil.
2. Unter `~/Library/Application Support/BMW CIC Emulator/E91-K10185A` das eigene Profil mit `unit-e91.json`, den Eingabedateien, HmiMain und Bibliotheken bereitstellen. Der Starter prüft die SHA-256-Summe der HmiMain aus Build 91.
3. Für den Neubau die lokale Lima-VM `bmw-cic` mit dem SH-4-Container `bmw-cic-sh4-sdk:qnx632` starten. Das Buildskript erwartet das QNX-SDK 6.3.2 unter `~/Library/Caches/bmw-cic-emulator/build/repo/third_party/downloads/qnx632-sdk`. Im Projektstamm ausführen.

```sh
/bin/zsh -f lab/build.sh
EMU="$PWD/../bmw-cic-emulator"
export CIC_VAR="$HOME/Library/Application Support/BMW CIC Emulator"
export CIC_QEMU="$EMU/var/qemu/build/qemu-system-sh4"
export PYTHONPATH="$EMU/emulator:$HOME/Library/Caches/bmw-cic-emulator/park-render"
"$EMU/.venv/bin/python" -u lab/park.py
```

Der Starter richtet die temporäre Instanz `e91park` ein. Im Terminal `demo` eingeben. Die Linien bewegen sich im Kamerafenster, während die PDC rechts ihre Abstände beibehält. `ende` beendet den Test.

| Eingabe im Terminal | Wirkung |
|---|---|
| `p` | PDC vorwärts mit großer Frontansicht |
| `r` | Rückwärtsgang mit Kamerafenster |
| `demo` | Rückwärtsgang und automatischer Lenktest |
| `links`, `mitte`, `rechts` | Lenkrad auf −360°, 0° oder +360° stellen |
| `winkel -270` | Beliebiger ganzzahliger Lenkradwinkel von −540° bis +540°, positiv nach rechts |
| `keinwinkel` | Ungültiges Signal simulieren. Die Linien verschwinden. Mit `mitte` wieder einblenden. |
| `bildaus` | Video anhalten. Nach kurzer Zeit öffnet sich automatisch die [große BMW-Heckansicht](fallback.png). |
| `bildan` | Video fortsetzen und mit einem simulierten Gangwechsel die [Kamera neu öffnen](straight.png). |
| `kamera` | In der Rückfahransicht die eingebaute MacBook-Kamera für bis zu 15 Sekunden spiegelverkehrt anzeigen. Enter beendet die Vorschau. |
| `nah` | Andere Abstände mit einem nahen Hindernis vorne |
| `normal` | Ursprüngliche Testabstände |
| `aus` | PDC aus und zurück zum Hauptmenü |
| `ende` | Testinstanz beenden |

Im **QEMU-Fenster** wählt Enter die markierte BMW-Funktion. Bei markierter Rückfahrkamera lässt sich so zwischen Kamerafenster und vergrößerter Heckansicht umschalten. Q und E drehen den Regler. Nach einem manuellen Wechsel bei Bedarf mit `aus` und dann `r` neu einparken.


## Prüfung

Mit derselben Umgebung startet `"$EMU/.venv/bin/python" -u lab/park.py --test` eine separate Instanz. Der Test vergleicht die Farben und Positionen der Linien für fünf Winkel, prüft die PDC bei Bildausfall und testet den Wiederanlauf. Das Ergebnis enthält `0 Resets`. Die Einzelbilder liegen im lokalen Verzeichnis `runs/run` unter `CIC_VAR`.



## Wo die Linien entstehen

1. Der [Starter](../../lab/park.py) sendet einen simulierten Lenkradwinkel an die Eigenschaft `CSteeringWheelAngle` des Fahrzeugdienstes in der 1019C-HMI. Die Kennung `0x9191`, die Winkel in Grad, der Gültigkeitswert und die Folgenummer sind ein eigenes Testformat. Der Starter sendet den zuletzt gewählten gültigen Winkel etwa zweimal pro Sekunde.
2. Das SH-4-Plugin berechnet in [trajectory.h](../../src/trajectory.h) je 25 Punkte für die beiden hinteren Fahrzeugecken. Das Einspurmodell nimmt konstanten Lenkeinschlag an. Der Radstand von 2,760 m und die Breite von 1,817 m stammen aus den [BMW-Daten zum 325d Touring](https://treffseiten.de/bmw/info/daten/daten_325d_330d_335d_touring_10_03.pdf#page=1).
3. Für die Projektion sind Lenkübersetzung 16 zu 1, Heckversatz 0,94 m, Kamerahöhe 0,83 m, Neigung 23° und Brennweite 220 Pixel angenommen. Die Projektion enthält keine Korrektur für die Weitwinkeloptik. Die Farben geben keine gemessenen Sicherheitsabstände an.
4. Das Plugin schreibt die Koordinaten und den Zeitstempel im Gast nach `/dev/shmem/e91-curve`. Dort liest sie der SH-4-Prozess [e91-video](../../lab/video.c). Er zeichnet die Spuren mit [guides.h](../../lab/guides.h) auf eine transparente QNX-Grafikebene (GF1) über der Videoebene 6. Die BMW-Bedienelemente bleiben darüber. [picture.py](../../lab/picture.py) liefert vom Mac nur das Parkplatzbild oder die optionale Kameraaufnahme samt Quellenhinweis.
5. Bei ungültigem Winkel oder 1,8 Sekunden ohne aktuelle Werte blendet der Gast die Spuren aus. Bleibt der Bildzähler stehen, deaktiviert der Prozess nach 0,7 Sekunden die Video- und Linienebene. Das Plugin prüft den letzten Bildfortschritt einmal pro Sekunde und wechselt bei mehr als 1,6 Sekunden ohne Lebenszeichen zur PDC. Die Zeiten sind Gastzeiten. Ein weiterlaufender Zähler bei eingefrorenem Bildinhalt wird so nicht erkannt.
