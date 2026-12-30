# BMW CIC Rückfahrkamera

[English](README.md) · **Deutsch**

Eine Rückfahrkamera im originalen BMW-CIC-Parkmenü nachrüsten und die serienmäßigen Parksensoren (PDC) weiter anzeigen. Ziel ist der direkte Anschluss am FBAS-Eingang des CIC mit einem nativen Plugin ohne zusätzlichen RVC-Emulator.

[Simulation starten](docs/e91/lab.de.md) · [Unterstützte Softwarestände](#unterstützte-softwarestände) · [USB-Backup und Rückbau](docs/e91/usb.de.md) · [Problem melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new/choose)

![CIC-Parkmenü mit Hilfslinien und PDC vorne und hinten](docs/e91/reverse.png)

*E91-Simulation bei +360° Lenkradeinschlag. QNX zeichnet die Hilfslinien über ein simuliertes Parkhaus. Weitere Ansichten für [Geradeausfahrt](docs/e91/straight.png) und [Bildausfall](docs/e91/fallback.png).*

## Unterstützte Softwarestände

Das Projekt richtet sich an BMW-Baureihen mit CIC. Für jeden Port zählen der genaue HmiMain-Build, die PDC- und Gangsignale des Fahrzeugs sowie ein nutzbarer FBAS-Eingang (CVBS).

| Ziel | Bisher geprüft | Stand |
|---|---|---|
| E60-Familie · B1107-501-1121A | Das ursprüngliche Plugin 0.3 zeigte in einem Fahrzeug ein FBAS-Testbild neben der Serien-PDC. | [Originalprojekt auf Englisch](docs/e91/upstream.md) |
| E91 · B1009-500-1019C, Build 91 | Emulator 0.4 zeigt dynamische Linien, PDC, iDrive-Umschaltung und Rückfall auf PDC bei Bildausfall. | [Anleitung zur Simulation](docs/e91/lab.de.md) |
| E91 · gleicher Build | Fahrzeugversion 0.5 protokolliert Lenkwinkel-Rohwerte, Gang und PDC. Bei passender Codierung fordert sie das Kamerabild an. | [Prüfstandtest ausstehend](vehicle/TESTS.md) |
| Weitere CIC-Builds und Baureihen | Kompatibilität und Funktionen pro Variante prüfen. | [Checkliste auf Englisch](docs/porting.md) |

## Erster Test

Auf einem Mac mit C- und C++-Compiler im Projektordner die Geometrie und das Zeichnen der Linien mit Testdaten prüfen.

```sh
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
BUILD_DIR="$(mktemp -d)"
c++ -std=c++98 -Wall -Wextra lab/test_trajectory.cpp -o "$BUILD_DIR/cic-trajectory"
"$BUILD_DIR/cic-trajectory"
cc -std=c99 -Wall -Wextra lab/test_guides.c -o "$BUILD_DIR/cic-guides"
"$BUILD_DIR/cic-guides"
```

Die Ausgabe enthält `54050 points, 1081 steering angles OK` und ein `OK` für Gültigkeit, Zeitüberschreitung, Farben und Bildgrenzen. Die Simulationsanleitung zeigt, wie du mit deiner eigenen CIC-Sicherung `demo` startest.

## Fahrzeugversion

Die [Build-Anleitung](vehicle/README.md) erzeugt lokal vier aufeinander abgestimmte USB-Pakete. Die aktuelle Fahrzeugversion ist für das E91-Profil 1019C ausgelegt. Das Buildskript im Stammverzeichnis und `stick/` gehören zur ursprünglichen E60-Version.

Vor dem Prüfstandtest die [Anleitung für Backup und Rückbau](docs/e91/usb.de.md) lesen. Der Installer prüft eine frische Flash-Sicherung und lässt die Codierung unverändert. Falls du das L6-Parkmenü separat aktiviert hast, stelle vor dem Entfernen die ursprüngliche Codierung wieder her. Ein nicht mehr startfähiges CIC kann ein externes Programmiergerät erfordern.

Als Nächstes steht der E91-Prüfstandtest mit echtem FBAS-Bild, PDC und geprüftem Rückbau an. Vor dem Einsatz dynamischer Linien müssen wir die Lenkung kalibrieren und die Grafikebene am Gerät testen.

## Mitarbeit und Quellen

Bei einem Fehler Baureihe, HmiMain-Build, Testumgebung und Beobachtung angeben. Flash-Abbilder, Codierdateien, Fahrzeugkennungen und Rohprotokolle privat halten. Sicherheitsprobleme direkt und vertraulich an die Projektleitung melden.

Grundlage ist [bmw-e60-parkmenu von mr-perfekt](https://github.com/mr-perfekt/bmw-e60-parkmenu/tree/342dd0a74d73e7ebe8f4fca6d8a551e5d22ba103). Der E91-Test nutzt den [BMW CIC Emulator](https://github.com/isaacrivas10/bmw-cic-emulator). Die Bilder zeigen den lokalen Emulator mit simulierten Daten. BMW und CIC gehören den jeweiligen Rechteinhabern. Eigenständiges Projekt unter [GPL-3.0](LICENSE).
