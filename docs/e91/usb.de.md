# USB-Installation für BMW CIC 1019C

[English](usb.md) · **Deutsch** · [CIC-Version prüfen](../install.de.md) · [ZIP herunterladen](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.1/BMW-CIC-RVC-1019C-0.6.0-rc.1.zip)

**Prüfversion 0.6.0-rc.1 für den E91 mit B1009-500-1019C Build 91, Revision 41787.** Die Installation, Aktivierung und Wiederherstellung wurden mit Testdaten geprüft. Fahrzeugtest und Rückbau am echten CIC stehen aus.

## Vor dem Einstecken

- Prüfe, ob dein CIC zum Paket passt und die serienmäßige Einparkhilfe funktioniert. Das Paket erwartet vier Sensoren vorne und vier hinten, die aktive Plugin-Freigabe `REMOTE_HMI` und die ursprüngliche Parkmenü-Codierung ohne Kamera oder Top View.
- Für die Aktivierung muss die Kamera ein CVBS-Bild am freien Eingang FBAS 1 liefern. [Anschluss und Versionsprüfung](../install.de.md)
- Verwende einen Prüfstand mit stabiler Stromversorgung und verfügbarem Wiederherstellungsweg. Wenn das CIC nach einem Schreibfehler nicht startet, kann ein externes Programmiergerät nötig sein.
- Lade die [ZIP](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.1/BMW-CIC-RVC-1019C-0.6.0-rc.1.zip) und die [Prüfsumme](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.1/SHA256SUMS.txt) herunter. Beide Dateien gehören zur selben Ausgabe. Der Download ist für Mitglieder des privaten Repositorys verfügbar.

## 1. Stick vorbereiten

Entpacke die ZIP auf einen leeren FAT32-Stick mit mindestens 200 MB freiem Platz. Öffne den Stick im Finder oder Explorer. Diese Dateien müssen direkt im Stammverzeichnis liegen.

```text
copie_scr.sh
LIESMICH.TXT
E91/
  INSTALL.TXT
  MAINT
```

Der Stick startet beim Einstecken die Aktion, die durch den Dateinamen im Ordner `E91` ausgewählt ist. **Zum reinen Sichern** benenne `INSTALL.TXT` vor dem ersten Einstecken in `BACKUP.TXT` um. Für die Installation lässt du den Namen stehen.

## 2. Installieren und Sicherung prüfen

1. Warte, bis das CIC vollständig gestartet ist. Stecke den Stick in den direkten CIC-Anschluss im Handschuhfach.
2. Der Installer prüft die Software und sichert das Flash-Abbild sowie die Einstellungen für die Bedienoberfläche und die Einparkhilfe. Er liest das Abbild ein zweites Mal und vergleicht es mit der USB-Kopie. Erst danach installiert er das Plugin. Die Parkmenü-Einstellungen bleiben beim ersten Schritt erhalten.
3. Der Vorgang kann mehrere Minuten dauern. Prüfe am Prüfstand über die Servicekonsole die letzte Zeile von `RESULT.TXT`. Warte auf `DONE install` oder bei reiner Sicherung auf `DONE backup`. Die Datei `FERTIG.TXT` zeigt nur an, dass der Stick den Befehl angenommen hat. Bei `STOP`, `ERROR`, `CRITICAL` oder fehlendem Abschluss den nächsten Schritt aussetzen.
4. Ziehe den Stick nach Abschluss ab. Kopiere den gesamten Ordner `SAVE/B0001` oder den zuletzt angelegten nummerierten Ordner auf den Mac. Eine vollständige Sicherung enthält `FS0.IMG`, `HMI.BIN`, `EXBOX.BIN` und `OK.TXT`. Bewahre die Daten privat auf.
5. Prüfe die Sicherung mit [Backup-pruefen.command](../../vehicle/Backup-pruefen.command) aus dem Projektordner `vehicle`. Die Datei `check_backup.py` liegt daneben. Wähle den Sicherungsordner. Der Prüfer vergleicht die Dateigrößen, die Prüfsummen und die CIC-Version. Lass die Sicherung auch auf dem Stick.

Bei einer reinen Sicherung endet der Ablauf hier. Für die Installation kannst du später `FERTIG.TXT` in `INSTALL.TXT` umbenennen. Der Installer legt dann einen neuen Sicherungsordner an.

## 3. Kamera aktivieren

1. Starte das CIC regulär neu. Prüfe, ob die bisherige Einparkhilfe mit Warntönen funktioniert.
2. Benenne am Rechner im Ordner `E91` die Datei **`FERTIG.TXT` in `AKTIV.TXT`** um. Ändere nur den Namen. Falls dein Rechner Dateiendungen ausblendet, benenne `FERTIG` in `AKTIV` um.
3. Stecke denselben Stick wieder ein. Der Installer prüft, ob das Plugin seit dem Neustart läuft und das Backup zum Gerät passt. Dann aktiviert er den Kameraeingang und das Parkmenü. Die Einstellungen werden einzeln zurückgelesen.
4. Warte auf `DONE activate`. Ziehe den Stick ab und starte das CIC neu. Prüfe bei gesichertem Fahrzeug das Bild im Rückwärtsgang, die Einparkhilfe, die Warntöne und das Umschalten über iDrive.

Die dynamischen Hilfslinien sind in der [Simulation](lab.de.md) verfügbar. Die Fahrzeugversion zeigt die BMW-Parkansicht. Die Kalibrierung und die Erkennung eines echten Bildausfalls gehören zu den [Hardwaretests](../roadmap.de.md).

## Rückbau

1. Benenne `E91/FERTIG.TXT` in **`E91/RUECK.TXT`** um. Verwende dieselbe Ausgabe des Installers.
2. Stecke den Stick in das gestartete CIC. Der Installer liest die ursprünglichen Einstellungen aus seinem lokalen Sicherungsdatensatz. Er stellt zuerst die Codierung wieder her und vergleicht die Werte. Erst nach dieser Prüfung entfernt er das Plugin.
3. Warte auf `DONE remove`. Ziehe den Stick ab, starte das CIC neu und prüfe Einparkhilfe, Warntöne und vorhandene Zusatzfunktionen wie CarPlay.

Bei fremden Änderungen oder einer beschädigten Sicherungsdatei stoppt der Rückbau. Die Sicherung auf dem Stick bleibt erhalten. Der BMW-USB-Start kann das Startskript schon vor der Sicherung im Flash speichern. Der Rückbau betrifft die Plugin-Dateien und die geänderten Einstellungen.

## Diagnose und weitere Aktionen

| Dateiname im Ordner `E91` | Aktion | Abschluss in `RESULT.TXT` |
|---|---|---|
| `BACKUP.TXT` | Sicherung allein | `DONE backup` |
| `INSTALL.TXT` | Sichern und installieren | `DONE install` |
| `AKTIV.TXT` | Kamera und Parkmenü aktivieren | `DONE activate` |
| `LOG.TXT` | Diagnose auf den Stick kopieren | `DONE logs` |
| `RUECK.TXT` | Einstellungen wiederherstellen und Plugin entfernen | `DONE remove` |

Für jede weitere Aktion benennst du nur `FERTIG.TXT` um. Die Diagnose liegt in `LOG0001/PARK.TXT` oder im nächsten freien Ordner. Exportiere sie vor dem Abschalten. Der Arbeitsspeicher verliert das Protokoll beim Neustart.

[Testprotokoll](../../vehicle/TESTS.md) · [Entwicklung](../../vehicle/README.md) · [USB-Start des CIC](https://github.com/isaacrivas10/bmw-cic-emulator/tree/main/car/usb)
