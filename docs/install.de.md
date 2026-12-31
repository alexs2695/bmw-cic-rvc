# Rückfahrkamera im eigenen BMW nachrüsten

[English](install.md) · **Deutsch** · [Roadmap](roadmap.de.md) · [CIC melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

Die Anleitung führt von der Identifikation des CIC bis zur Prüfung der Installation und des Rückbaus. **Die Version 0.6.0-rc.2 ist eine Prüfversion für den E91 mit 1019C.** Fahrzeugtest und Rückbau am echten CIC stehen aus.

## 1. Welches CIC habe ich?

Suche in deinem vorhandenen Versionsbericht nach `HmiMain`. Ein Installationsprotokoll kann Build und Revision nennen. Die Datei `CICVER/L6Version.txt` enthält je nach Export nur einen Teil der Versionsangaben. Die Angabe `C13` allein reicht für die Auswahl nicht aus.

| Befund | Nächster Schritt |
|---|---|
| B1009-500-1019C, Build 91, Revision 41787 | Die eigene HmiMain lokal vergleichen. |
| B1107-501-1121A | Den Stand des [E60-Projekts](e91/upstream.md) prüfen. Die E91-ZIP gehört zu 1019C. |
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

## 3. USB-Stick vorbereiten

Lade die [deutsche ZIP für 1019C (DE)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/BMW-CIC-RVC-1019C-0.6.0-rc.2-DE.zip) und die [Prüfsummendatei](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/SHA256SUMS.txt) in denselben Ordner. Dafür brauchst du Zugriff auf das private Repository. Bei einem eigenen Build liegen die ZIP-Dateien und die Prüfsummen in `vehicle/out/media`. [Entwicklung und Build](../vehicle/README.md)

Öffne am Mac das Terminal in diesem Ordner und prüfe die ZIP.

```sh
grep -- '-DE\.zip$' SHA256SUMS.txt | shasum -a 256 -c
```

Die Ausgabe endet auf `OK`. Entpacke die ZIP auf einen leeren FAT32-Stick mit mindestens 200 MB freiem Platz. Im Stammverzeichnis findest du `copie_scr.sh`, `LIESMICH.TXT` und den Ordner `E91`.

## 4. Installation am Prüfstand

Die [USB-Anleitung](e91/usb.de.md) erklärt die vollständige Abfolge und die Kontrolle der Sicherung. Verwende eine stabile Stromversorgung und halte einen unabhängigen Wiederherstellungsweg bereit.

1. **Sichern und installieren.** Das CIC vollständig hochfahren lassen und den Stick im Handschuhfach einstecken. Im iDrive-Menü **Plugin installieren** wählen. Auf **Bestätigen** drehen und drücken. Erst nach geprüfter Sicherung installiert der Stick das Plugin.
2. **Kamera aktivieren.** Bei **Plugin installiert** das Menü schließen, Stick abziehen und CIC neu starten. Die Einparkhilfe prüfen. Denselben Stick einstecken. Bei **Plugin gestartet** die Aktion **Kamera codieren** bestätigen. Nach **Kamera codiert** das Menü schließen, den Stick abziehen und neu starten.
3. **Bild prüfen.** Im gesicherten Stand den Rückwärtsgang einlegen. Prüfe Kamerabild, Einparkhilfe und Warntöne. Die [Testreihe für 1019C](https://github.com/alexs2695/bmw-cic-rvc/issues/5) dokumentiert den Nachweis am Gerät.
4. **Rückbau.** Mit demselben Stick **Rückbau** wählen und bestätigen. Der Installer stellt die ursprünglichen Einstellungen wieder her und entfernt danach das Plugin. Nach **Rückbau abgeschlossen** das Menü schließen, den Stick abziehen und neu starten. [Details zum Rückbau](e91/usb.de.md#rückbau)

Die [Testprotokolle](../vehicle/TESTS.md) zeigen die Ergebnisse aus dem Simulator und den lokalen USB-Tests.
