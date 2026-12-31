# USB-Installation für BMW CIC 1019C

[English](usb.md) · **Deutsch** · [CIC-Version prüfen](../install.de.md) · [ZIP auf Deutsch (DE)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/BMW-CIC-RVC-1019C-0.6.0-rc.2-DE.zip)

**Prüfversion 0.6.0-rc.2 für den E91 mit B1009-500-1019C Build 91, Revision 41787.** Die Installation, Aktivierung und Wiederherstellung wurden mit Testdaten geprüft. Fahrzeugtest und Rückbau am echten CIC stehen aus.

## Vor dem Einstecken

- Prüfe, ob dein CIC zum Paket passt und die serienmäßige Einparkhilfe funktioniert. Das Paket erwartet vier Sensoren vorne und vier hinten, die aktive Plugin-Freigabe `REMOTE_HMI` und die ursprüngliche Parkmenü-Codierung ohne Kamera oder Top View.
- Für die Aktivierung muss die Kamera ein CVBS-Bild am freien Eingang FBAS 1 liefern. [Anschluss und Versionsprüfung](../install.de.md)
- Verwende einen Prüfstand mit stabiler Stromversorgung und verfügbarem Wiederherstellungsweg. Wenn das CIC nach einem Schreibfehler nicht startet, kann ein externes Programmiergerät nötig sein.
- Lade die [deutsche ZIP (DE)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/BMW-CIC-RVC-1019C-0.6.0-rc.2-DE.zip) und die [Prüfsumme](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/SHA256SUMS.txt) herunter. Beide Dateien gehören zur selben Ausgabe. Der Download ist für Mitglieder des privaten Repositorys verfügbar.

## 1. Stick vorbereiten

Entpacke nur die gewählte ZIP auf einen leeren FAT32-Stick mit mindestens 200 MB freiem Platz. Öffne den Stick im Finder oder Explorer. Diese Dateien müssen direkt im Stammverzeichnis liegen.

```text
copie_scr.sh
LIESMICH.TXT
E91/
  MAINT
  START.TXT
```

Im Ordner `E91` liegen `MAINT` und `START.TXT`. Lass beide Dateien unverändert. Die Auswahl erfolgt ausschließlich über iDrive.

## 2. Menü öffnen und Plugin installieren

1. Warte, bis das CIC vollständig hochgefahren ist. Stecke den Stick in den USB-Anschluss im Handschuhfach. Das Menü **Rückfahrkamera** zeigt den Status rechts oben.
2. Drehe den Controller bis **Plugin installieren** markiert ist. Die erste Drehbewegung dient dem Einlesen der Position. Drücke den Controller. In der Rückfrage ist **Zurück** vorausgewählt. Drehe auf **Bestätigen** und drücke erneut. Mit **BACK** brichst du die Auswahl ab.
3. Der Installer erstellt und prüft das Backup automatisch. Er liest den Flash-Speicher zweimal und vergleicht die Kopie mit dem Original. Erst danach installiert er das Plugin. Die Codierung bleibt in diesem Schritt unverändert.
4. Der Balken zeigt den Fortschritt in Schritten von fünf Prozentpunkten. Lass das CIC eingeschaltet und den Stick eingesteckt, bis **100 %** und **Plugin installiert** erscheinen. Das kann mehrere Minuten dauern. Schließe das Menü mit einem Druck auf den Controller und ziehe dann den Stick ab.
5. Kopiere den neuesten nummerierten Ordner aus `SAVE` auf deinen Mac. Ein vollständiges Backup enthält `FS0.IMG`, `HMI.BIN`, `EXBOX.BIN` und `OK.TXT`. Bewahre die Daten privat auf.
6. Prüfe das Backup mit [Backup-pruefen.command](../../vehicle/Backup-pruefen.command) aus dem Projektordner `vehicle`. Die Datei `check_backup.py` liegt daneben. Wähle den Sicherungsordner. Lass die Sicherung auch auf dem Stick.

[Fortschrittsanzeige im E91-Emulator](install-progress.png)

Für eine reine Sicherung wählst du **Sicherung erstellen**. Jede Installation erstellt ein eigenes neues Backup.

## 3. Kamera aktivieren

1. Starte das CIC neu. Prüfe die Einparkhilfe und ihre Warntöne.
2. Stecke denselben Stick nach dem Start wieder ein. **Plugin gestartet** zeigt an, dass das Plugin die serienmäßige Einparkhilfe erkannt hat. Bei **Plugin installiert** ist die Codierung noch gesperrt. In diesem Fall kannst du **Diagnose speichern** wählen.
3. Wähle **Kamera codieren** und bestätige. Die Software prüft das Backup und liest die geänderten Einstellungen nach dem Schreiben zurück.
4. Bei **Kamera codiert** das Menü schließen, den Stick abziehen und das CIC neu starten. Im gesicherten Stand den Rückwärtsgang einlegen. Prüfe Bild, Einparkhilfe, Warntöne und das Umschalten per iDrive.

Die dynamischen Hilfslinien sind in der [Simulation](lab.de.md) verfügbar. Die Fahrzeugversion zeigt die BMW-Parkansicht. Die Kalibrierung und die Erkennung eines echten Bildausfalls gehören zu den [Hardwaretests](../roadmap.de.md).

## Rückbau

1. Stecke denselben Stick in das vollständig gestartete CIC. Wähle **Rückbau** und bestätige.
2. Der Installer stellt die ursprüngliche Codierung aus seiner lokalen Sicherung wieder her und vergleicht die Werte. Erst nach dieser Prüfung entfernt er das Plugin.
3. Bei **Rückbau abgeschlossen** das Menü schließen, den Stick abziehen und das CIC neu starten. Prüfe die Einparkhilfe, die Warntöne und vorhandene Zusatzfunktionen wie CarPlay.

Bei fremden Änderungen oder einem beschädigten lokalen Sicherungsdatensatz stoppt der Rückbau. Das Backup auf dem Stick bleibt erhalten. Der BMW-USB-Start kann das Startskript bereits vor der Sicherung im Flash speichern. Der Rückbau betrifft die Plugin-Dateien und die geänderten Einstellungen.

## Diagnose und weitere Aktionen

| Auswahl im Menü | Ergebnis auf dem Bildschirm | Protokoll auf dem Stick |
|---|---|---|
| Sicherung erstellen | Sicherung geprüft | `DONE backup` |
| Plugin installieren | 100 % · Plugin installiert | `DONE install` |
| Kamera codieren | Kamera codiert | `DONE activate` |
| Diagnose speichern | Diagnose gespeichert | `DONE logs` |
| Rückbau | Rückbau abgeschlossen | `DONE remove` |
| Schließen | BMW-Menü | `MENU closed` |

Pro Einstecken ist eine Aktion möglich. Für die nächste Aktion das Menü schließen und den Stick erneut einstecken. Die Diagnose liegt in `LOG0001/PARK.TXT` oder im nächsten freien Ordner. Exportiere sie vor dem Neustart, weil das Protokoll nur im Arbeitsspeicher liegt.

Bei einem Fehler bleibt der Balken beim letzten erreichten Wert stehen. Bei **Vorgang abgebrochen** oder ausbleibender Erfolgsmeldung prüfe `RESULT.TXT` auf dem Stick. Bei `STOP`, `ERROR`, `CRITICAL` oder fehlendem `DONE` den nächsten Schritt aussetzen. Die Einträge gehören jeweils zum letzten Durchlauf ab `START 1019C 0.6 menu`.

[Testprotokoll](../../vehicle/TESTS.md) · [Entwicklung](../../vehicle/README.md) · [USB-Start des CIC](https://github.com/isaacrivas10/bmw-cic-emulator/tree/main/car/usb)
