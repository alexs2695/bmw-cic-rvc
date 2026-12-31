<h1 align="center">BMW CIC Rückfahrkamera</h1>

<p align="center">
  <a href="README.md">English</a> · <strong>Deutsch</strong>
</p>

<p align="center">Das Plugin zeigt im BMW-Parkmenü das Bild der direkt am CIC angeschlossenen Kamera neben der serienmäßigen Einparkhilfe.</p>

<p align="center">
  <strong>E91 · CIC 1019C Build 91</strong> · Im Emulator getestet. Fahrzeugtest und Rückbau am echten CIC stehen aus.
</p>

<p align="center">
  <strong><a href="https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-DE.zip">USB-Paket auf Deutsch</a></strong> · <a href="https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-EN.zip">English</a> ·
  <a href="#mitentwickeln">Simulator &amp; Entwicklung</a> ·
  <a href="#installation">Installation</a> ·
  <a href="docs/roadmap.de.md">Roadmap</a>
</p>

<p align="center">
  <img src="docs/e91/reverse.png" width="880" alt="Simulierte Rückfahransicht im E91 mit farbigen Hilfslinien und der BMW-Einparkhilfe rechts">
</p>

*E91 im Simulator mit 360° Lenkradeinschlag. Rechts siehst du die Abstände vorne und hinten.*

## So lief der Test mit meinem E91

Ich habe die CIC-Software aus meinem BMW E91 im Simulator getestet. Beim Einlegen des Rückwärtsgangs öffnete sich die Kameraansicht. Die Hilfslinien folgten dem Lenkrad und rechts blieben die Abstände der Parksensoren sichtbar.

Als ich das Kamerabild unterbrach, wechselte das CIC automatisch zur großen Heckansicht der Einparkhilfe. Nach dem Gangwechsel war das Bild wieder da. [Bild bei Videoausfall ansehen](docs/e91/fallback.png)

## Installation

**CIC 1019C Build 91** · [Deutsch (DE)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-DE.zip) · [Englisch (EN)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-EN.zip) · [Release und Prüfsumme](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0)

Die Prüfversion setzt vier Parksensoren vorne und vier hinten voraus. Prüfe die CIC-Version und den Kameraanschluss vor dem Einsatz am Prüfstand.

<p align="center">
  <img src="docs/e91/menu.png" width="880" alt="USB-Menü im E91-Emulator mit ausgewählter Plugin-Installation und Hinweis auf das automatische Backup">
</p>

1. [CIC-Version prüfen](docs/install.de.md#1-welches-cic-habe-ich). Die Bilder zeigen den Anschluss von [Cinch auf Quadlock](docs/install.de.md#cinch-auf-quadlock) und die [Stromversorgung der Kamera](docs/install.de.md#stromversorgung-der-kamera). Die Kamera muss CVBS am Eingang FBAS 1 liefern.
2. Die ZIP direkt auf einen leeren FAT32-Stick entpacken. Am Prüfstand das CIC vollständig hochfahren lassen und den Stick im Handschuhfach einstecken.
3. Im Menü mit iDrive **Plugin installieren** wählen. Drücken, auf **Bestätigen** drehen und erneut drücken. Der Balken zeigt den Fortschritt von der Sicherung bis zur Prüfung des Plugins.
4. Bei **100 %** und **Plugin installiert** das Menü schließen, den Stick abziehen und das CIC neu starten. Die Einparkhilfe prüfen. Denselben Stick erneut einstecken.
5. Sobald **Plugin gestartet** erscheint, **Kamera codieren** bestätigen. Nach **Kamera codiert** das Menü schließen, den Stick abziehen und das CIC neu starten. Das Bild im Stand prüfen.

Über dasselbe Menü kannst du **Sicherung erstellen**, **Diagnose speichern** oder mit **Rückbau** die ursprüngliche Codierung wiederherstellen und das Plugin entfernen. Die Dateinamen auf dem Stick bleiben gleich.

[Schritt für Schritt mit demselben Stick](docs/e91/usb.de.md) · [Installation rückgängig machen](docs/e91/usb.de.md#rückbau)

## Mitentwickeln

**Am Rechner ausprobieren.** Starte den [Simulator](docs/e91/lab.de.md) mit deiner eigenen CIC-Software. Gib im Terminal `demo` ein. Mit `bildaus` siehst du, wie die Einparkhilfe bei einem Bildausfall übernimmt.

**Dein CIC hat eine andere Version?** [Melde deine Variante](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml). Baureihe, Baujahr und die Softwareversion helfen uns beim nächsten Fahrzeug. Deine Firmware bleibt bei dir.

[Mitwirken und testen](CONTRIBUTING.de.md) · [Checkliste für neue CIC-Versionen](docs/porting.md) · [Problem melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=problem.yml)

## Kompatibilität

| CIC-Software | Stand |
|---|---|
| **B1009-500-1019C · Build 91** | [E91-Testversion](vehicle/TESTS.md) mit iDrive-Menü, Backup, Diagnose und Rückbau. Dynamische Hilfslinien im Simulator. |
| **B1107-501-1121A** | [E60-Ausgangsprojekt](docs/e91/upstream.md) mit FBAS-Testbild in einem Fahrzeug. |
| **1123L und weitere Builds** | [Prüfung je Softwarestand](docs/roadmap.de.md) nach der 1019C-Abnahme. |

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

Die [Roadmap](docs/roadmap.de.md) zeigt den Stand der Tests und die nächsten CIC-Versionen. Für Codebeiträge gibt es die [Checkliste für neue Varianten](docs/porting.md) und die [Testnachweise](vehicle/TESTS.md).

Grundlage ist [bmw-e60-parkmenu von mr-perfekt](https://github.com/mr-perfekt/bmw-e60-parkmenu/tree/342dd0a74d73e7ebe8f4fca6d8a551e5d22ba103). Der E91-Test nutzt den [BMW CIC Emulator](https://github.com/isaacrivas10/bmw-cic-emulator). Die Bilder zeigen den lokalen Emulator mit simulierten Daten. BMW und CIC gehören den jeweiligen Rechteinhabern. Eigenständiges Projekt unter [GPL-3.0](LICENSE).
