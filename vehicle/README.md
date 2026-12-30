# Parkmenü 1019C-car 0.5

Fahrzeugkandidat für den lokalen E91, bislang ausschließlich offline und in QEMU getestet. [Anleitung und Rückweg](../docs/e91/usb.de.md) und [Testnachweise](TESTS.md).

## Build

Die Werkzeuge erwarten das lokal eingerichtete QNX-SDK 6.3.2, das Container-Image `bmw-cic-sh4-sdk:qnx632` und die eigenen 1019C-Bibliotheken im Profil `E91-K10185A`. Die [Laboranleitung](../docs/e91/lab.de.md) beschreibt den Aufbau.

Im Stammverzeichnis des Projekts auf dem eingerichteten Mac mit laufender Lima-Build-VM `bmw-cic` ausführen.

```sh
/bin/zsh -f vehicle/build.sh
python3 -I vehicle/pack.py
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
python3 vehicle/tests/test_usb.py
python3 vehicle/tests/test_backup.py
python3 vehicle/tests/test_media.py
```

Der Compiler im netzlosen Container erzeugt eine SH-4-Bibliothek mit `E91_CAR_1019C` und zwei eigenständige Werkzeuge. Nur `MAINT` gelangt in die Archive in `vehicle/out/media`. Der USB-Starter verwendet den unveränderten Paketgenerator des Projekts. `REHEARSE` ist für ein simuliertes Dateisystem gebaut und kann keine Partition einhängen. Die generierte Datei `payload.h` enthält die Plugin-Dateien und einen Versionsabgleich für den Abschnitt der originalen HmiMain im 128-MiB-Abbild. Der Build verlangt den SHA-256-Wert der lokal gesicherten HmiMain. Identitätsprüfung und CRC32 schützen vor Verwechslungen und Übertragungsfehlern. Sie authentifizieren keinen fremden Stick.

Für die zwei temporären Testsitzungen in derselben Umgebung wie beim Parkmenü-Starter mit den vorhandenen lokalen E91-Eingaben ausführen.

```sh
EMU="$PWD/../bmw-cic-emulator"
export CIC_VAR="$HOME/Library/Application Support/BMW CIC Emulator"
export CIC_QEMU="$EMU/var/qemu/build/qemu-system-sh4"
export PYTHONPATH="$EMU/emulator:$HOME/Library/Caches/bmw-cic-emulator/park-render"
"$EMU/.venv/bin/python" vehicle/tests/test_guest.py
```

## Betriebsgrenzen

* Der Code nimmt ausschließlich die BMW-Eigenschaften für PDC, Gang und Lenkwinkel entgegen. Die Rohwerte des Lenkwinkels werden in der Diagnose ausgewiesen. Eine Kalibrierung und verlässliche Gültigkeitsprüfung fehlen noch. Der Fahrzeugbuild bindet weder die QEMU-Videoregister noch die simulierte Lenkung oder den Grafikhelfer ein.
* Der Port übernimmt die bestehende interne Parkmenü-Ansteuerung. Bei passender Codierung setzt er die internen BMW-Anzeigewerte und lässt HmiMain den Videoeingang anfordern. Die bestehenden Sicherheitsprüfungen für den Build und die Objektstrukturen bleiben aktiv. Eine sichere Umschaltung auf die Serien-PDC bei Ausfall eines separat codierten Parkmenüs ist noch nicht nachgewiesen.
* Der Installer öffnet `/dev/fs0` ausschließlich lesend. Bei jeder Neuinstallation wird das aktuelle Gesamtbild auf einen frischen USB-Pfad gesichert und vollständig gegen einen zweiten Lesedurchgang geprüft. Die Zieldateien werden einzeln bereitgestellt und zurückgelesen. Das Manifest erscheint zuletzt. Der Rückbau akzeptiert nur den bekannten Bestand inklusive Kennung oder dessen erkennbare Teilmenge. Fremde oder beschädigte Bestände verlangen eine manuelle Prüfung.
* Ein Stromausfall lässt sich nicht durch Signalbehandlung absichern. Zwischen Ordneranlage und Kennung kann ein nicht zuordenbarer Ordner zurückbleiben. Der Installer löscht ihn nicht automatisch. Bei unbekanntem Status den Schreibschutz von EFS und den Inhalt des Zielordners fachkundig prüfen lassen. Die Rückkehr zur vorherigen Codierung obliegt der Stelle, die diese gegebenenfalls separat geändert hat.
* Die vier ZIPs gehören zusammen. Keine Rohabbilder, Codierdaten oder Fahrzeugprotokolle in Git ablegen.
