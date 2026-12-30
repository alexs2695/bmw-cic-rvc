# E91 Parkmenü 0.5 für CIC 1019C

**Prüfversion für B1009-500-1019C, Build 91, Revision 41787.** Die bisherigen Tests liefen auf dem Mac und mit der gesicherten HmiMain unter QNX im Emulator. Der erste Test am echten CIC steht aus.

**Zuerst nur Paket 01 am Prüfstand erproben.** Vor einem Flash-Schreibversuch müssen stabile Stromversorgung und eine unabhängige Wiederherstellungsmöglichkeit für genau dieses CIC vorhanden sein. Ein Ausfall während des Schreibens kann die Headunit unstartbar machen. Ein USB-Stick kann dann wirkungslos sein. Eine intakte Sicherung allein garantiert keine Wiederherstellung.

## Was die vier Pakete machen

| Archiv | Wirkung | Erwarteter letzter Eintrag in RESULT.TXT |
|---|---|---|
| 01-Backup-backup.zip | Liest den Flash und die Codierblöcke HMI und ExBox aus. Der Helfer öffnet keine Schreibphase auf EFS. | `DONE backup` |
| 02-Installation-install.zip | Prüft die Firmware, die Plugin-Freigabe, freien Platz und den Zielordner. Legt vor jeder Neuinstallation ein neues, geprüftes Backup an. Aktiviert die neuen Dateien für den nächsten regulären Start. | `DONE install` |
| 03-Diagnose-logs.zip | Exportiert das aktuelle RAM-Protokoll nach `LOG0001/PARK.TXT` oder in das nächste freie Verzeichnis. | `DONE logs` |
| 04-Rueckbau-remove.zip | Entfernt die zu dieser Ausgabe gehörenden Plugin-Dateien. Funktioniert bei intaktem CIC auch mit einem frischen Stick ohne Sicherungsordner. | `DONE remove` |

**Alle vier Archive zusammen aufheben.** Der Rückbau erkennt die exakten Dateien dieser Ausgabe. Ein abweichender Neubau ist kein Ersatz für das passende Rückbauarchiv.

## Vorbereitung und erste Sicherung

1. Originale, bereits vorhandene Sicherung privat und getrennt aufbewahren. Die BMW-Startfunktion kann die Datei `copie_scr.sh` schon vor Ausführung des Helfers auf der Persistenzpartition speichern. Das gilt auch beim Auslesen und Entfernen. Die neue Sicherung bildet den Zustand vor dem Schreiben des Plugins ab. Sie kann diese Spur des USB-Starts bereits enthalten.
2. Nur ein Paket pro leerem FAT32-Stick entpacken. Für Backup und Installation mindestens 200 MB freien Platz vorsehen. Direkt im Stammverzeichnis müssen `copie_scr.sh`, `E91/MAINT` und `E91/READY.TXT` liegen. Keine Dateien anderer Installer beimischen. Im lokalen Build-Ordner `vehicle/out/media` enthält `SHA256SUMS.txt` die Prüfsummen der vier Archive.
3. Am versorgten Prüfstand den vollständigen Start des CIC abwarten. Den direkten CIC-USB-Anschluss verwenden, beim E91 üblicherweise im Handschuhfach. Jede Aktion ist für eine Ausführung vorgesehen. Der Starter benennt die Freigabe vor dem Start in `USED.TXT` um. Diese Umbenennung allein bestätigt keinen Erfolg.
4. Eine Vollkopie mit zweitem Lesedurchlauf kann mehrere Minuten dauern. Stromversorgung und Stick bis zum bestätigten Ende unverändert lassen. Es gibt keinen erzwungenen Neustart und keine Fortschrittsanzeige im iDrive. Für den ersten Versuch am Prüfstand den Abschluss über die verfügbare Servicekonsole in `RESULT.TXT` auf dem Stick kontrollieren. Fehlende Aktivität der Stick-LED ist kein Abschlussnachweis. Bei `STOP`, `ERROR`, fehlendem Abschluss oder unklarem Schreibschutz keinen weiteren Installationsversuch starten.
5. Den gesamten Ordner `SAVE/B0001` auf dem Mac sichern. Jede neue Kopie erhält eine freie Nummer. Nur eine vollständige Gruppe mit `FS0.IMG`, `HMI.BIN`, `EXBOX.BIN` und `OK.TXT` gilt als Sicherung. Eine `FS0.PRT` ist unvollständig. **Backups können VIN, persönliche Daten und Freischaltungen enthalten. Nicht hochladen.**
6. Am Mac im Verzeichnis `vehicle` die Datei `Backup-pruefen.command` doppelklicken und den betreffenden Ordner B0001 auswählen. Dazu muss `check_backup.py` daneben liegen. Der Prüfer liest ausschließlich diesen Ordner. Er kontrolliert die Größe von 134.217.728 Byte, die CRC32-Prüfsummen aller drei Dateien und den SHA-256-Wert der HmiMain. Den ausgegebenen SHA-256-Wert des vollständigen Abbilds für die eigene Kopie notieren. Auch das frische Backup aus Paket 02 getrennt verwahren.

## Was nach der Installation sichtbar sein sollte

Die Installation betrifft den Plugin-Ordner `PRK`. Du startest das CIC nach dem Abschluss selbst neu. Bei bereits bytegleich installiertem Plugin meldet er `ALREADY INSTALLED` und schreibt keine neue Kopie. Nach erfolgreicher Neuinstallation den Stick nach Abschluss entfernen und das CIC regulär neu starten. Für den ersten Test die bisherige PDC-Codierung beibehalten.

* **Serien-PDC** – Bei deaktiviertem L6-Parkmenü lauscht das Plugin auf die internen BMW-Dienste. Die bisherige PDC-Seite bleibt aktiv. Das Protokoll enthält `observe only`. Die Kamera bleibt bei dieser Codierung aus.
* **Parkmenü** – Nur bei bereits passender Konfiguration von PDC, BMW-Parkmenü, Rückfahransicht und Eingang fordert das Plugin beim Rückwärtsgang oder über die Kamerataste das native Bild an. Das ist am echten FBAS-Eingang noch nachzuweisen. Der Fahrzeugbuild verwendet dafür den analogen Eingang und die Daten des Fahrzeugs.
* **Diagnose** – Nach dem Start im gesicherten Stand PDC-Taste, Rückwärtsgang, Geradeausstellung und beide Lenkrichtungen prüfen. Vor dem Abschalten Paket 03 verwenden. Das flüchtige Protokoll unter `/dev/shmem/e91prk.log` beginnt ab etwa 128 KiB neu. `pdc`, `3B0`, `304`, `rear`, `front` und `steerRaw` sind Rohwerte mit monotonem Zeitstempel. Ein Gangwert −1 bezeichnet einen nicht verfügbaren Wert. `steerRaw` ist noch kein Winkel in Grad.
* **Grenzen** – Die dynamischen Linien und der Videoausfalltest der Emulatorversion verwenden simulierte Daten. Die Fahrzeugversion benötigt dafür noch die Kalibrierung und eine zuverlässige Erkennung des FBAS-Signals. Bildlage, Lenkwinkelskalierung, Kamerakalibrierung, PDC-Töne, CarPlay PR2 und Wiederanlauf nach Ruhezustand sind offen. Die Version ist für Prüfstandtests vorgesehen.

## Rückbau

1. Ist die Codierung unverändert geblieben, ist kein Codierschritt erforderlich. Wer später das L6-Parkmenü separat aktiviert hat, muss zuerst die ursprüngliche Codierung wiederherstellen und die Serien-PDC prüfen. Sonst kann beim Entfernen des Plugins die PDC-Seite fehlen.
2. Paket 04 derselben Ausgabe auf einem frischen Stick verwenden. Der Helfer prüft die Firmware sowie Eigentumsmarke und Dateiinhalte. Er entfernt zuerst die Plugin-Anmeldung, dann nur die zugehörigen Dateien unter `/mnt/EFS_RO/Hmi/data/ro/Plugins/PRK` und den erkannten eigenen Absturzzähler. Bei fremdem Inhalt bricht er ab. Er stellt keine fremden oder manuell vorgenommenen Änderungen zurück.
3. Nach `DONE remove` und `REMOVED PRK` oder `ALREADY ABSENT` den Abschluss abwarten, Stick entfernen, regulär neu starten und Serien-PDC einschließlich Warntönen sowie CarPlay prüfen. Ein bereits geladener Prozess kann bis zum Neustart im RAM verbleiben.
4. Bei `CRITICAL`, beschädigtem Dateisystem, abgebrochenem Flashvorgang oder fehlender USB-Funktion ist der Rückbau per Stick nicht garantiert. Die Stromversorgung am Prüfstand stabil halten und die Wiederherstellung fachkundig bewerten lassen. Das Abbild wird nie automatisch über den kompletten Flash geschrieben. Im Ausfallfall kann ein externer Programmierer erforderlich sein.


[Entwicklung](../../vehicle/README.md) · [Prüfprotokoll](../../vehicle/TESTS.md) · [USB-Start des CIC](https://github.com/isaacrivas10/bmw-cic-emulator/tree/main/car/usb)
