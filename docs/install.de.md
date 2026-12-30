# Rückfahrkamera im eigenen BMW nachrüsten

[English](install.md) · **Deutsch** · [Roadmap](roadmap.de.md) · [CIC melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

Die Anleitung führt von der Identifikation des CIC bis zur Prüfung der Installation und des Rückbaus. **Die Version 0.5 ist ein Prüfstandbuild für den E91 mit 1019C.** Das Livebild am echten Gerät ist noch offen.

## 1. Welches CIC habe ich?

Suche in deinem vorhandenen Versionsbericht nach `HmiMain`. Ein Installationsprotokoll kann Build und Revision nennen. Die Datei `CICVER/L6Version.txt` enthält je nach Export nur einen Teil der Versionsangaben. Die Angabe `C13` allein reicht für die Auswahl nicht aus.

| Befund | Nächster Schritt |
|---|---|
| B1009-500-1019C, Build 91, Revision 41787 | Die eigene HmiMain lokal vergleichen. |
| B1107-501-1121A | Den Stand des [E60-Projekts](e91/upstream.md) prüfen. Die E91-Archive gehören zu 1019C. |
| Anderer oder unbekannter Build | [CIC-Variante melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml) und die [Simulation](e91/lab.de.md) oder die Tests auf dem Rechner verwenden. |

Wenn du bereits eine eigene HmiMain-Datei hast, ziehe sie in das Terminal hinter `shasum -a 256` oder ersetze den Beispielpfad. Vergleiche die Ausgabe mit dem erwarteten Wert.

```sh
shasum -a 256 "/Pfad/zur/HmiMain"
```

**Nur eine eigene `FS0.IMG` vorhanden?** Ersetze den Beispielpfad durch den Pfad zur vorhandenen Sicherung. Der Befehl liest den erwarteten HmiMain-Bereich des 1019C-Profils direkt aus dem Abbild. Er benötigt Python 3 und legt keine Dateien an.

```sh
python3 -I -c 'import hashlib,sys; f=open(sys.argv[1],"rb"); f.seek(0x2AD3000); print(hashlib.sha256(f.read(16556032)).hexdigest())' "/Pfad/zur/FS0.IMG"
```

**Erwarteter SHA-256-Wert für beide Wege**

```text
5514d06f6b6896d0cefa91755b89fd4d30fcd65eae237e3cf6a6d39891156fab
```

Eine abweichende Prüfsumme bedeutet, dass der erwartete 1019C-Bereich fehlt oder abweicht. In diesem Fall die Installation stoppen. Melde den Build über das Formular. Die Datei selbst bleibt bei dir.

## 2. Kamera und Serien-PDC prüfen

Prüfe zuerst die vorhandene PDC in beiden Richtungen. Teste das Kamerasignal am Ende des verlegten Kabels mit einem Monitor oder Tester. Der CIC-Eingang erwartet CVBS/FBAS in Standardauflösung. Bei einer umschaltbaren Kamera die genaue Herstelleranleitung für die Auswahl des Signals verwenden. Ein passives Cinchkabel kann AHD nicht umwandeln. [Decoder-Referenz](https://www.analog.com/en/products/adv7180.html)

Für den E91 ist FBAS 1 ein Kandidat. Die dokumentierte Zuordnung am 40-poligen Stecker A42*1B lautet **18 für FBAS+, 28 für FBAS− und 27 für den Schirm**. Gleiche die Nummerierung und die Belegung mit dem konkreten Kabelbaum ab. Versorgung und Videosignal getrennt führen. Prüfe bei belegtem Eingang zuerst die vorhandene Quelle. [BMW-Einbauanleitung, Seite 25](https://www.motor-talk.de/forum/aktion/Attachment.html?attachmentId=733452#page=25)

## 3. Passende USB-Pakete vorbereiten

Der 1019C-Build verwendet die eigene HmiMain und die zugehörigen Bibliotheken. Für den lokalen Neubau brauchst du den vorbereiteten Mac mit QNX 6.3.2, der Lima-VM und dem SH-4-Container. Das [Buildverfahren](../vehicle/README.md) erzeugt die vier Archive unter `vehicle/out/media`. Der Stammordner `stick/` gehört zum früheren E60-Projekt.

Prüfe die vier Archive im Projektordner. Die Ausgabe muss für alle vier Dateien `OK` enthalten.

```sh
cd vehicle/out/media
shasum -a 256 -c SHA256SUMS.txt
```

Entpacke das **einzelne** Archiv für die gewünschte Aktion auf einen leeren FAT32-Stick mit mindestens 200 MB freiem Platz. So sieht der Stammordner vor dem Start aus.

```text
copie_scr.sh
E91/
  MAINT
  READY.TXT
```

## 4. Prüfstand und erster Start

Die [USB-Anleitung](e91/usb.de.md) beschreibt Stromversorgung, Wiederherstellung und die Prüfung von `RESULT.TXT`. Der BMW-USB-Start kann das Skript bereits vor der Sicherung im Flash ablegen. Ein Ausfall beim Schreiben kann eine Wiederherstellung mit einem externen Programmiergerät erfordern.

1. **Backup 01** · Warte auf `DONE backup`. Kopiere den vollständigen Ordner unter `SAVE/` privat auf den Mac und prüfe ihn mit `vehicle/Backup-pruefen.command`.
2. **Installation 02** · Erst nach dem geprüften Backup und mit bestätigtem Rückweg verwenden. Die Freigabe `REMOTE_HMI` muss aktiv sein. Paket 02 prüft ein weiteres Backup und installiert das Plugin für den nächsten Start. Das CIC nach Abschluss regulär neu starten.
3. **Diagnose 03** · Mit der bisherigen Seriencodierung soll `observe only` im Protokoll stehen. Prüfe PDC und Gang im gesicherten Stand. Vor dem Abschalten die Diagnose exportieren. Die Rohwerte dienen der späteren Kalibrierung.
4. **Rückbau 04** · Die ursprüngliche Codierung zuerst wiederherstellen, falls sie separat geändert wurde. Mit dem passenden Paket entfernen und nach dem Neustart die Serien-PDC prüfen. [Rückbau im Detail](e91/usb.de.md#rückbau)

## 5. Wann erscheint das Bild?

Die bisherige Seriencodierung dient dem ersten Diagnosetest. Für das Kamerafenster muss der CIC die PDC, das L6-Parkmenü und die Rückfahransicht aktiviert haben. Der Wert von `RVC_CIC` muss zum tatsächlichen Eingang passen. Die Zuordnung für den echten 1019C-Aufbau ist Gegenstand von [#5](https://github.com/alexs2695/bmw-cic-rvc/issues/5). Die Werte aus dem Emulator sind Testwerte.

Das Ergebnis für den ersten Durchlauf ist ein geprüftes Backup, eine funktionierende Serien-PDC, ein Diagnoseprotokoll und ein erfolgreicher Rückbau. [Aktueller Prüfstand](../vehicle/TESTS.md) · [Nächster Test](https://github.com/alexs2695/bmw-cic-rvc/issues/1)
