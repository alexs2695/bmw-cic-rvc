# Roadmap für die BMW-CIC-Rückfahrkamera

[English](roadmap.md) · **Deutsch** · [Milestones](https://github.com/alexs2695/bmw-cic-rvc/milestones) · [Offene Issues](https://github.com/alexs2695/bmw-cic-rvc/issues) · [Installation](install.de.md)

**Zuerst B1009-500-1019C Build 91 im E91.** Mit [#1](https://github.com/alexs2695/bmw-cic-rvc/issues/1) die Sicherung und den Wiederherstellungsweg am Prüfstand verifizieren. Parallel kann [#4](https://github.com/alexs2695/bmw-cic-rvc/issues/4) das Videosignal der vorhandenen Griffkamera und den Eingang klären. Die Messwerte aus #3 werden während der Installation aus #2 erhoben, vor dem Rückbau.

Die [Prüfversion 0.6.0-rc.2](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0-rc.2) enthält zwei USB-Pakete mit deutschem und englischem iDrive-Menü für Sicherung, Installation, Kameracodierung, Diagnose und Rückbau. Die [Simulation](e91/lab.de.md) zeigt bereits bewegliche Linien. Fahrzeugtest und Rückbau am echten CIC stehen aus. [Testprotokoll](../vehicle/TESTS.md)

## Milestones und Reihenfolge

| Ziel | Ergebnis | Issues in Arbeitsreihenfolge |
|---|---|---|
| [0.6 · 1019C](https://github.com/alexs2695/bmw-cic-rvc/milestone/1) | Geprüfte Sicherung, Diagnose bei Serien-PDC und Rückbau auf dem E91-Prüfstand. | [#18](https://github.com/alexs2695/bmw-cic-rvc/issues/18) iDrive-Menü · [#17](https://github.com/alexs2695/bmw-cic-rvc/issues/17) USB-Paket · [#1](https://github.com/alexs2695/bmw-cic-rvc/issues/1) Backup · [#2](https://github.com/alexs2695/bmw-cic-rvc/issues/2) Installation und Rückbau · [#3](https://github.com/alexs2695/bmw-cic-rvc/issues/3) Messwerte · [#4](https://github.com/alexs2695/bmw-cic-rvc/issues/4) Kameraeingang |
| [0.7 · 1019C](https://github.com/alexs2695/bmw-cic-rvc/milestone/2) | Echtes FBAS-Bild neben der PDC. Bei Signalverlust erscheint wieder die Heck-PDC. | [#5](https://github.com/alexs2695/bmw-cic-rvc/issues/5) Livebild · [#6](https://github.com/alexs2695/bmw-cic-rvc/issues/6) Signalverlust · [#7](https://github.com/alexs2695/bmw-cic-rvc/issues/7) Abnahme |
| [0.8 · 1019C](https://github.com/alexs2695/bmw-cic-rvc/milestone/3) | Kalibrierte Linien auf dem echten CIC und ein vollständiger Test mit demselben USB-Paket. | [#8](https://github.com/alexs2695/bmw-cic-rvc/issues/8) Lenkwinkel · [#9](https://github.com/alexs2695/bmw-cic-rvc/issues/9) Grafikebene · [#10](https://github.com/alexs2695/bmw-cic-rvc/issues/10) Kalibrierung · [#11](https://github.com/alexs2695/bmw-cic-rvc/issues/11) Linien · [#12](https://github.com/alexs2695/bmw-cic-rvc/issues/12) Gesamttest |
| [0.9 · Weitere Builds](https://github.com/alexs2695/bmw-cic-rvc/milestone/4) | Je Build eine eigene Prüfung. Zuerst 1123L, danach Vergleich mit 1121A und Auswahl weiterer Kandidaten. | [#13](https://github.com/alexs2695/bmw-cic-rvc/issues/13) Prüfschema · [#14](https://github.com/alexs2695/bmw-cic-rvc/issues/14) 1123L · [#15](https://github.com/alexs2695/bmw-cic-rvc/issues/15) 1121A · [#16](https://github.com/alexs2695/bmw-cic-rvc/issues/16) Weitere Versionen |

## Was für die Abnahme zählt

**Backup und Diagnose.** Die Testwerkzeuge vergleichen eine Kopie des Flashs und sichern die Codierblöcke. Im E91-Emulator wird das Menü mit dem iDrive-Controller bedient. Am Gerät prüfen wir das Öffnen per USB, die Bedienung, die Rückkehr zum BMW-Menü, den zweiten Lesedurchlauf und den Rückbau. Die Abnahme verlangt ein geprüftes Backup und die funktionierende Serien-PDC nach dem Neustart. [USB-Verfahren](e91/usb.de.md)

**Livebild.** Bisher fordert HmiMain das Kamerafenster mit simulierten Fahrzeugsignalen an. Am Prüfstand prüfen wir den echten FBAS-Eingang und die Erkennung von Signalverlust. Das Bild muss beim Rückwärtsgang erscheinen. Nach einem Ausfall muss die Heck-PDC sichtbar sein. [Videoabnahme](https://github.com/alexs2695/bmw-cic-rvc/issues/7)

**Hilfslinien.** Der Emulator nutzt angenommene Kamerawerte und einen Testwinkel. Wir brauchen die echten Messwerte, die Einbaulage und eine freie Grafikebene. Die Linien müssen zu vermessenen Bodenmarken passen und bei ungültigen Werten verschwinden. [Gesamttest](https://github.com/alexs2695/bmw-cic-rvc/issues/12)

**Weitere Varianten.** Die Meldung eines neuen Builds ist schon jetzt möglich. Nach der 1019C-Abnahme beginnt der Pilot für 1123L Build 32. 1121A dient als Vergleich zum E60-Projekt. Die Reihenfolge weiterer Kandidaten hängt von verfügbaren Prüfgeräten und nachvollziehbaren Testergebnissen ab. [Variante melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

## Prüfnachweis pro Build

Bei der Abnahme gehören Commit, HmiMain-Build, Fahrzeug, Prüfumgebung und die Prüfsumme des USB-Archivs zusammen. Für jede Funktion wird festgehalten, ob sie am Rechner, im Emulator, am Prüfstand oder im Fahrzeug beobachtet wurde. Ein Ergebnis gilt für die geprüfte Kombination. Nach der Abnahme werden beide READMEs und die zugehörigen Anleitungen aktualisiert.

[Mithelfen](../CONTRIBUTING.de.md) · [Technische Checkliste auf Englisch](porting.md)
