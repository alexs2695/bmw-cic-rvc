# So hilfst du bei weiteren BMW-CIC-Versionen

[English](CONTRIBUTING.md) · **Deutsch** · [Roadmap](docs/roadmap.de.md) · [Variante melden](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

Zuerst prüfen wir B1009-500-1019C Build 91 im E91. Du kannst dein CIC schon jetzt melden. Für den Einstieg genügt eine kurze Beschreibung deiner Ausstattung und deiner Beobachtungen.

## Dein Fahrzeug melden

1. Suche in den [Issues](https://github.com/alexs2695/bmw-cic-rvc/issues?q=is%3Aissue) nach der vollständigen HmiMain-Kennung. Wenn Fahrzeug und Build übereinstimmen, ergänze dort deine Beobachtungen.
2. Nutze das [Formular für eine neue Variante](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml) auch bei unbekanntem Softwarestand. Für einen reproduzierbaren Fehler gibt es ein [eigenes Formular](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=problem.yml).
3. Übernimm aus einem vorhandenen Versions- oder Diagnosebericht nur die relevanten Angaben. Gib an, wo du eine Funktion getestet hast und welche Tests noch fehlen.

So kann ein Bericht aussehen. Das Beispiel verwendet simulierte Daten.

```text
Fahrzeug: E91, 2010, Europa
CIC: B1009-500-1019C Build 91, Revision 41787
PDC: 4 vorne, 4 hinten, PDC-Taste
Kamera: simuliertes CVBS-Testbild
Umgebung: QEMU, Laborversion 0.4
Beobachtung: Rückwärtsgang öffnet die Kameraansicht, bei Bildausfall erscheint die Heck-PDC
Offen: echte Kamera, Lenkwinkel-Kalibrierung und USB-Installation
```

Halte vollständige Sicherungen, VIN, Schlüssel, Firmware, Rohprotokolle, Codierdateien und Fotos mit Kennzeichen privat. Schwärze persönliche Daten in Auszügen. Melde Sicherheitsprobleme direkt und vertraulich an die Projektleitung.

## Beim Testen helfen

Starte die [Tests ohne Fahrzeug](README.de.md#erster-test-ohne-fahrzeug) mit Testdaten oder die [Simulation](docs/e91/lab.de.md) mit deinen eigenen lokalen CIC-Dateien. Nenne den Commit, das erwartete Ergebnis und deine Beobachtung. Bei einem Prüfstandtest gehören die Backup-Prüfung, das Verhalten bei Bildausfall und der Rückbau in den Bericht. [USB-Anleitung](docs/e91/usb.de.md)

## Code beisteuern

1. Wähle ein [vorbereitetes Issue](https://github.com/alexs2695/bmw-cic-rvc/issues?q=is%3Aissue+is%3Aopen+label%3Astatus%2Fready) oder stimme den Umfang im vorhandenen Issue ab. Arbeite auf einem eigenen Branch in einem berechtigten Checkout. Verlinke das Issue im Pull Request.
2. Nutze für neue Hardware die [englische Checkliste](docs/porting.md). Prüfe den genauen Build. Teste unbekannte Firmware, fehlende Signale und den Rückbau mit temporären Testdaten.
3. Führe die passenden Tests aus. Der [Fahrzeugbuild](vehicle/README.md) beschreibt die USB-Tests und die zwei Emulatorläufe. Nenne im Pull Request die Befehle, Ergebnisse und noch offenen Hardwaretests.
4. Aktualisiere beide READMEs, wenn sich die Kompatibilität ändert. Verlinke Anleitung, Milestone und Issue. Prüfe Bilder auf private Angaben und dokumentiere Quellen und Lizenzen neuer Inhalte.

Das Projekt verwendet [GPL-3.0](LICENSE). Als Vorbild für die Meldung neuer Builds dienen [BMW CIC Android Auto](https://github.com/josemalm32/bmw-cic-androidauto#adding-support-for-your-car) und die [Checkliste für neue Fahrzeugvarianten von opendbc](https://github.com/commaai/opendbc/blob/master/docs/CAR_PORTING_CHECKLIST.md).
