# BMW CIC Rückfahrkamera

[English](README.md) · **Deutsch**

Eine Rückfahrkamera direkt am BMW CIC anschließen und das Livebild neben der serienmäßigen PDC im BMW-Parkmenü anzeigen. Dafür entwickeln wir ein natives Plugin ohne zusätzliches RVC-Modul.

[Installation](#installation-im-eigenen-bmw) · [Kompatibilität](#kompatibilität) · [Mithelfen](#mithelfen) · [Roadmap](docs/roadmap.de.md) · [Simulation](docs/e91/lab.de.md)

> **Aktueller Stand** · Die Prüfversion 0.5 für 1019C läuft im Emulator. Der erste Hardwaretest am E91 steht aus. Die dynamischen Hilfslinien im Bild gehören zur Simulation.

![BMW CIC im E91-Emulator mit dynamischen Hilfslinien und PDC vorne und hinten](docs/e91/reverse.png)

*Simulierter Lenkradeinschlag von +360°. Das CIC zeichnet die Linien unter QNX. Rechts zeigt die BMW-PDC vier Sensoren pro Stoßfänger.*

<details>
<summary>Geradeausfahrt und Rückfall auf PDC bei Bildausfall</summary>

![Die simulierte Rückfahransicht bei geradem Lenkrad](docs/e91/straight.png)

![Große Heck-PDC nach dem Ausfall des simulierten Videos](docs/e91/fallback.png)

</details>

## Kompatibilität

**Entscheidend ist der HmiMain-Build.** Prüfe die vollständige Kennung im vorhandenen Diagnoseprotokoll. Mit einer eigenen `FS0.IMG` kannst du den [1019C-Abgleich](docs/install.de.md#1-welches-cic-habe-ich) auch direkt am Mac machen. Das Baujahr und die Navi-Kartenversion reichen zur Zuordnung nicht aus.

| CIC-Software | Was heute funktioniert | Dein Einstieg |
|---|---|---|
| **B1009-500-1019C · Build 91** | E91-Emulator mit PDC und Linien. Fahrzeugversion 0.5 mit Diagnose und Kameraanforderung im Test. | [1019C prüfen](docs/install.de.md) |
| **B1107-501-1121A** | Das E60-Ausgangsprojekt hat ein FBAS-Testbild in einem Fahrzeug gezeigt. | [Originalprojekt auf Englisch](docs/e91/upstream.md) |
| **1123L und weitere Builds** | Für jeden Build steht die Prüfung noch aus. | [CIC-Variante melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml) |
| **Build unbekannt** | Eine Meldung mit Baureihe und Ausstattung hilft bei der Einordnung. | [Angaben zusammenstellen](CONTRIBUTING.de.md) |

## Installation im eigenen BMW

Für den E91 mit 1019C gibt es vier lokale USB-Pakete für den Prüfstand. **Derzeit gibt es keinen freigegebenen Fahrzeugdownload.** Die Schritte gelten für die Prüfversion 0.5. Für andere Builds kannst du direkt [dein CIC melden](#mithelfen).

1. **CIC und Kamera prüfen.** Vergleiche HmiMain mit dem 1019C-Profil. Die Kamera muss CVBS/FBAS liefern. Prüfe den freien Eingang und die vorhandene PDC. [Kompatibilität und Anschluss](docs/install.de.md)
2. **Pakete vorbereiten.** Verwende die vier zusammengehörenden Archive aus `vehicle/out/media` oder erzeuge sie mit dem [Fahrzeugbuild](vehicle/README.md). Prüfe `SHA256SUMS.txt`. Entpacke pro leerem FAT32-Stick genau ein Archiv ins Stammverzeichnis.
3. **Zuerst sichern.** Nutze Paket 01 am Prüfstand mit stabiler Stromversorgung und verfügbarem Wiederherstellungsweg. Kontrolliere `DONE backup` in `RESULT.TXT` und prüfe den Ordner `SAVE/B0001` am Mac. [Backup prüfen](docs/e91/usb.de.md)
4. **Plugin und Diagnose testen.** Paket 02 prüft ein frisches Backup vor dem Schreiben. Nach `DONE install` das CIC regulär neu starten. Mit Seriencodierung bleibt die bisherige PDC aktiv. Paket 03 exportiert die Messwerte vor dem Abschalten. [Ablauf und Erfolgskontrolle](docs/e91/usb.de.md)
5. **Rückbau prüfen.** Falls du später das L6-Parkmenü separat aktiviert hast, stelle zuerst die ursprüngliche Codierung wieder her. Nutze Paket 04 derselben Ausgabe. Nach dem Neustart PDC und Warntöne kontrollieren. [Rückbau](docs/e91/usb.de.md#rückbau)

**Wichtig für den ersten Test** · Die Kameraansicht braucht eine passende, separat geprüfte Codierung. Für 1019C steht diese Prüfung am Gerät noch aus. Bei einem CIC ohne funktionierenden Start kann die Wiederherstellung ein externes Programmiergerät erfordern.

## Mithelfen

**Du kannst auch ohne Programmierkenntnisse helfen.** Ein Bericht über dein CIC reicht für den ersten Schritt. Nutze ein vorhandenes Protokoll und trage nur diese Angaben ein.

- Baureihe, Baujahr und Markt, beispielsweise E91 · 2010 · Europa.
- Vollständige HmiMain-Kennung mit Build und Revision, soweit bekannt.
- PDC vorne und hinten, PDC-Taste, Kameraanschluss und vorhandene Plugins.
- Was du tatsächlich beobachtet hast und ob ein Prüfstand verfügbar ist.

[Neue CIC-Variante melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml) · [Problem melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=problem.yml) · [Mitwirkungsleitfaden](CONTRIBUTING.de.md)

Bitte keine Fahrzeugkennung, Firmware, Flash-Abbilder, Codierdateien oder Rohprotokolle anhängen. Das Formular nimmt auch unbekannte Builds an. Die [Roadmap](docs/roadmap.de.md) zeigt, wann welche Variante ansteht.

## Erster Test ohne Fahrzeug

Auf einem Mac mit C- und C++-Compiler im Projektordner die Geometrie und das Zeichnen der Linien mit Testdaten prüfen.

```sh
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
BUILD_DIR="$(mktemp -d)"
c++ -std=c++98 -Wall -Wextra lab/test_trajectory.cpp -o "$BUILD_DIR/cic-trajectory"
"$BUILD_DIR/cic-trajectory"
cc -std=c99 -Wall -Wextra lab/test_guides.c -o "$BUILD_DIR/cic-guides"
"$BUILD_DIR/cic-guides"
```

Die Ausgabe enthält `54050 points, 1081 steering angles OK` und ein `OK` für Gültigkeit, Zeitüberschreitung, Farben und Bildgrenzen. Die [Simulationsanleitung](docs/e91/lab.de.md) zeigt, wie du mit deiner eigenen CIC-Sicherung `demo` startest.

## Entwicklung und Quellen

Die [Roadmap](docs/roadmap.de.md) führt von der Sicherung bis zum Livebild und den Hilfslinien auf 1019C. Danach folgt der erste weitere Port. Für Codebeiträge gibt es die [Checkliste für neue Varianten](docs/porting.md) und die [Testnachweise](vehicle/TESTS.md).

Grundlage ist [bmw-e60-parkmenu von mr-perfekt](https://github.com/mr-perfekt/bmw-e60-parkmenu/tree/342dd0a74d73e7ebe8f4fca6d8a551e5d22ba103). Der E91-Test nutzt den [BMW CIC Emulator](https://github.com/isaacrivas10/bmw-cic-emulator). Die Bilder zeigen den lokalen Emulator mit simulierten Daten. BMW und CIC gehören den jeweiligen Rechteinhabern. Eigenständiges Projekt unter [GPL-3.0](LICENSE).
