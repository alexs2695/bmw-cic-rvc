# Rückfahrkamera im eigenen BMW nachrüsten

[English](install.md) · **Deutsch** · [Roadmap](roadmap.de.md) · [CIC melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

Die Anleitung führt von der Identifikation des CIC bis zur Prüfung der Installation und des Rückbaus. **Die Version 0.6.0 ist eine Prüfversion für den E91 mit 1019C.** Fahrzeugtest und Rückbau am echten CIC stehen aus.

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

Prüfe zuerst die serienmäßige Einparkhilfe vorne und hinten. Sichere das Fahrzeug gegen Wegrollen. [Cinch auf Quadlock](#cinch-auf-quadlock) · [Stromversorgung der Kamera](#stromversorgung-der-kamera)

### Cinch auf Quadlock

1. **Videosignal prüfen.** Versorge die Kamera nach Herstellerangabe. Stecke den gelben Cinchstecker hinter dem CIC zuerst in einen Videotester. Du brauchst ein stabiles **CVBS-Bild (FBAS)** in PAL oder NTSC. Zeigt der Tester AHD, stelle die Kamera nach ihrer Anleitung auf CVBS um und prüfe erneut. Ein passiver Adapter wandelt AHD nicht um. [Decoder-Referenz](https://www.analog.com/en/products/adv7180.html)
2. **Eingang prüfen.** Version 0.6.0 wählt FBAS 1. Gleiche die Belegung am 40-poligen Quadlock (X13812 / A42\*1B) mit dem Stromlaufplan deines E91 ab. Die Zeichnung gilt für einen bestätigten, freien Eingang. Sind Kontakte belegt, kläre die vorhandene Quelle vor dem Anschluss. [BMW-Einbauanleitung, Seiten 6 und 12](https://www.e90post.com/forums/attachment.php?attachmentid=1164691&d=1425036692#page=6)

![Cinchstecker und Adapterbuchse. Gelb führt zu Pin 18, Blau zu Pin 28. Pin 27 ist separat als Schirm markiert.](e91/cinch-rca.png)

3. **Adapter prüfen.** Verwende eine Cinchbuchse mit passendem CIC-Kabelsatz. Prüfe die Zuordnung am abgezogenen Adapter mit dem Durchgangsprüfer. Die Farben in den Zeichnungen kennzeichnen Funktionen.

| Anschluss am Adapter | Quadlock | Funktion |
|---|---|---|
| Mittelkontakt der Cinchbuchse | **18** | FBAS+ · Videosignal |
| Außenring der Cinchbuchse | **28** | FBAS− · Videorückleiter |
| Separater Schirm des Kabelsatzes laut Adapterplan | **27** | Abschirmung |

**Keine 12 V auf die Videopins geben.** Hat der Adapter nur zwei Videoadern, bleibt Pin 27 frei. Verbinde Pin 27 und 28 nicht miteinander. Den Videorückleiter von der Karosseriemasse getrennt halten. Eine ungenutzte Zusatzader am Cinchkabel an beiden Enden isolieren.

![Quadlock mit markierten Pins 18, 28 und 27. Links die Gerätebuchse, rechts die gespiegelte Kontaktseite des Kabelsteckers.](e91/quadlock-fbas1.de.png)

4. **Stecker anschließen.** Vor dem Auspinnen oder Einsetzen der Kontakte die Stromversorgung nach BMW-Vorgabe trennen. Die Kabelseite des Steckers entspricht bei gleicher Oberkante der Ansicht A. Blickst du auf die Kontakte, gilt die gespiegelte Ansicht B. Prüfe die eingeprägten Nummern am Gehäuse. Kontakte verrasten, Einsatz sichern und den gelben Stecker in die Cinchbuchse stecken. [Steckeransicht, Abbildung 3 auf Seite 10](https://www.bmwcustomretrofit.com/Manuals/Extended_BMW_Exx_CIC_Camera_Emulator_Rev_2.pdf#page=10)

### Stromversorgung der Kamera

Die Zeichnung gilt für eine Kamera, die laut Hersteller für **12 V im Fahrzeug** geeignet ist. Prüfe Spannung, Polung und Stromaufnahme am konkreten Modell. Wähle **eine** der beiden Stromquellen. Die Sicherung gehört in die Plusleitung möglichst nahe am Abgriff. Ihre Größe richtet sich nach den Herstellerangaben und dem Leitungsquerschnitt.

![Zwei alternative Stromquellen. A zeigt geschaltetes Plus am Sicherungskasten hinter dem Handschuhfach und einen Massepunkt. B zeigt Plus und Masse an der linken Kofferraumsteckdose. Beide Plusleitungen sind abgesichert.](e91/camera-power.de.png)

- **A · Sicherungskasten auf der Beifahrerseite.** Hinter dem Handschuhfach anhand des fahrzeugeigenen Sicherungsplans einen geeigneten geschalteten Zubehörstromkreis auswählen. Mit einem passenden Sicherungsadapter die Kameraleitung separat absichern und die Originalsicherung beibehalten. Minus an einen vorgesehenen Karosseriemassepunkt anschließen. [BMW-Betriebsanleitung, Seite 135](https://www.kfz-handbuch.de/bmw/3er-reihe/e90-e91-e92-e93/65e1e3b18fe1e355378883?p=135)
- **B · 12-V-Steckdose links im Kofferraum.** Falls vorhanden und geschaltet, einen passenden 12-V-Stecker mit abgesichertem Ausgang verwenden. Plus und Minus vom Stecker zur Kamera führen. Bei integrierter Sicherung schützt diese bereits die abgehende Leitung, sofern sie passend dimensioniert ist. [BMW E91 Touring, Seite 18](https://bmwtechinfo.bmwgroup.com/sib_attachments/B061105E91SportWagon.pdf#page=18)

**Vor der Installation messen.** Prüfe die Spannung direkt an der Kamera unter Last, auch bei laufendem Motor. Sie muss bei eingeschalteter Zündung auch beim Aufruf über die PDC-Taste verfügbar sein. Prüfe nach dem Verriegeln und Einschlafen des Fahrzeugs, dass die Versorgung abschaltet. Bleibt Spannung anliegen, wähle einen anderen Abgriff.

*Die Zeichnungen stammen aus dem Projekt. Die Anschlussbilder zeigen schematisch, wie die Leitungen verlaufen. Die Sicherungsplätze entnimmst du dem Plan deines Fahrzeugs.*

## 3. USB-Stick vorbereiten

Lade die [deutsche ZIP für 1019C (DE)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-DE.zip) und die [Prüfsummendatei](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/SHA256SUMS.txt) in denselben Ordner. Bei einem eigenen Build liegen die ZIP-Dateien und die Prüfsummen in `vehicle/out/media`. [Entwicklung und Build](../vehicle/README.md)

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
