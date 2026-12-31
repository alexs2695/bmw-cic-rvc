# Parkmenü 1019C-car 0.6

E91-Prüfversion mit einem USB-Stick für Installation, Aktivierung, Diagnose und Rückbau. Fahrzeugtest und Rückbau am echten CIC stehen aus. [Anleitung und Rückweg](../docs/e91/usb.de.md) und [Testnachweise](TESTS.md).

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

Der Compiler im netzlosen Container erzeugt eine SH-4-Bibliothek mit `E91_CAR_1019C`. Beide Menüsprachen verwenden dieselbe Plugin-Datei und dieselbe Sicherungslogik. `MAINT` enthält den deutschen Installer, `MAINT-EN` den englischen. Der Paketgenerator legt die beiden ZIP-Dateien mit den Endungen `-DE.zip` und `-EN.zip` sowie `SHA256SUMS.txt` in `vehicle/out/media` ab. In beiden Archiven heißt die Fahrzeugfassung `E91/MAINT`. Der USB-Starter verwendet den unveränderten Paketgenerator des Projekts. `REHEARSE` und `REHEARSE-EN` sind für das simulierte Dateisystem gebaut und können keine Partition einhängen. Die generierte Datei `payload.h` enthält die Plugin-Dateien und einen Versionsabgleich für den Abschnitt der originalen HmiMain im 128-MiB-Abbild. Der Build verlangt den SHA-256-Wert der lokal gesicherten HmiMain. Identitätsprüfung und CRC32 schützen vor Verwechslungen und Übertragungsfehlern. Sie authentifizieren keinen fremden Stick.

Mit `/bin/zsh -f vehicle/build.sh --reuse-plugin` lassen sich beide Installer mit den vorhandenen Plugin-Dateien aus `vehicle/out/PRK` bauen. So bleibt die Kennung einer bereits installierten Fassung erhalten. Prüfe für das Release die Prüfsumme von `ParkingMenu.so` im [Testprotokoll](TESTS.md).

Der folgende Befehl startet drei temporäre Sitzungen mit den vorhandenen lokalen E91-Eingaben. Die ersten beiden prüfen jeweils einen ZIP-Starter mit iDrive-Ereignissen im Emulator. Die Prüfung umfasst Anzeige, Abbruch, Backup, Installation, Codierung, Diagnose und Rückbau mit Testdateien. Der Menütest prüft den Balken anhand der Bildpunkte und die Reihenfolge der Prozentwerte. Ein simulierter Fehler beim Rücklesen stoppt die Installation bei 45 %. Die dritte Instanz prüft das aktive Parkmenü.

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
* Ein Stromausfall lässt sich nicht durch Signalbehandlung absichern. Zwischen Ordneranlage und Kennung kann ein nicht zuordenbarer Ordner zurückbleiben. Der Installer löscht ihn nicht automatisch. Bei unbekanntem Status den Schreibschutz von EFS und den Inhalt des Zielordners fachkundig prüfen lassen. Bei fremden Codieränderungen wird der Rückbau abgebrochen.
* Die ZIP und ihre Prüfsumme gehören zusammen. Keine Rohabbilder, Codierdaten oder Fahrzeugprotokolle in Git ablegen.

## Fortschritt bei der Installation

Das Menü zeigt bei **Plugin installieren** bzw. **Install plugin** den aktuellen Schritt und einen Balken mit Prozentwert. Die Anzeige folgt den abgeschlossenen Arbeitsschritten.

| Anzeige | Schritt |
|---|---|
| 0–5 % | Firmware, Codierung und Voraussetzungen prüfen |
| 5–45 % | Flash-Abbild auf den Stick kopieren |
| 45–85 % | Kopie mit dem Original vergleichen |
| 85–90 % | Codierdaten sichern und Prüfbeleg schreiben |
| 90–95 % | Voraussetzungen erneut prüfen und Wiederherstellungsdaten speichern |
| 95–100 % | Plugin installieren, Dateien vergleichen und Schreibschutz prüfen |

Bei den beiden Durchläufen über den Flash-Speicher erhöht sich der Wert nach jedem Achtel der Daten um fünf Prozentpunkte. Ein Fehler stoppt den Balken beim letzten Wert. Während der Schreibphase bleibt die Anzeige auf 95 %. Erst nach erfolgreichem Abschluss zeigt sie 100 %.

## Ein Stick für alle Aktionen

Der [USB-Starter](launcher.sh) prüft die Paketkennung in `E91/START.TXT`, kopiert `MAINT` in den Arbeitsspeicher und startet das [Menü](menu.c). Die [Anzeige](screen.c) verwendet eine eigene Fläche des QNX-Layermanagers auf dem 1280 × 480 Display. Nach dem Schließen kehrt sie zum BMW-Menü zurück. Die Schrift und das Layout stammen aus diesem Projekt.

Das Menü liest die iDrive-Ereignisse über `/dev/ipc/ioc/ch4`. Der erste Drehwert setzt den Bezugspunkt. Ein Druck mit anschließendem Loslassen öffnet die Rückfrage. Dort ist **Zurück** bzw. **Back** vorausgewählt. Erst die Wahl von **Bestätigen** bzw. **Confirm** und ein weiterer Tastendruck führen die Aktion aus. Nach 90 Sekunden ohne Eingabe schließt das Menü. `RESULT.TXT` hält Auswahl und Ergebnis fest.

Die Steuerung liest die Eingaben parallel zur BMW-Oberfläche. Am Prüfstand müssen wir prüfen, ob diese während der Bedienung im Hintergrund reagiert. Das Menü ändert den Arbeitsspeicher von HmiMain nicht. Die [IOC-Beschreibung](https://github.com/isaacrivas10/bmw-cic-emulator/blob/main/docs/research/CH4-WIRE-FORMAT.md) dokumentiert die Ereignisse. [Menütest](tests/test_guest.py) und [Prüfprotokoll](TESTS.md) zeigen den Ablauf.

Die [Transaktion](transaction.inc) sichert die HMI- und ExBox-Blöcke für den Rückbau zusätzlich im lokalen Datensatz `/mnt/hbdebug/e91prk-06.orig`. Bei Aktivierung vergleicht der Helfer die USB-Sicherung erneut mit dem Datensatz. Der Plugin-Start mit Serien-PDC legt nach Prüfung der Dienste `/dev/shmem/e91prk.ready` an. Die Aktivierung benötigt dieses Signal und die passende Sicherung.

Für 1019C setzt die Aktivierung in ExBox den Kameraeingang FBAS 1, die Rückfahransicht und die senkrechte Darstellung. Die Freigabe des L6-Parkmenüs erfolgt zuletzt. Der Rückbau beginnt mit dieser Freigabe. Die Sensorzahl und andere Einstellungen bleiben erhalten. Die Prüfung erwartet vier Sensoren vorne und vier hinten. `REMOTE_HMI` muss bereits aktiv sein.

Die Fahrzeugfassung liest die Codierung nach jeder Änderung erneut aus. Die Schreiberoutine verwendet den Codierdienst des CIC. Die Tests ersetzen diesen Dienst durch Dateien in einem temporären Verzeichnis. Ein Abgleich der Diagnosekonsistenz am realen Gerät steht aus. [Technischer Hintergrund](https://github.com/isaacrivas10/bmw-cic-emulator/blob/main/docs/research/CODING-WRITE-PATH.md)
