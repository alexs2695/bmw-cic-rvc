# Prüfprotokoll · 1019C-car 0.6.0

**Fahrzeugtest und Rückbau am echten CIC stehen aus.** Die [USB-Pakete für v0.6.0](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0) sind für den E91 mit B1009-500-1019C Build 91, Revision 41787. Im Vergleich zu v0.6.0-rc.2 hat sich in den ZIP-Dateien nur die Versionsangabe in der jeweiligen Anleitung geändert. Die Installer, USB-Starter und Prüfdateien sind bytegleich.

Alle 27 lokalen Tests für Sicherung, Installation, Rückbau und USB-Pakete bestanden. Im E91-Emulator prüfte `vehicle/tests/test_guest.py` beide Menüs mit Testdaten. Ein simulierter Lesefehler stoppte die Installation bei 45 %. Beim erneuten Versuch erreichten beide Menüs 100 %. Der Rückbau stellte die ursprüngliche Codierung bytegenau wieder her. Ein dritter Durchlauf prüfte die aktive Parkansicht mit simulierten Fahrzeugsignalen.

Die folgenden Prüfsummen gehören zur Version 0.6.0.

```text
16b9031506fde36b98209f5f7f1c7688d4641f717802ca9c437874c01c26eabd  BMW-CIC-RVC-1019C-0.6.0-DE.zip
1e07248a5aa7f94d69ed77acfcc03c41b52a050dc1a1497246ee3b4deb31b383  BMW-CIC-RVC-1019C-0.6.0-EN.zip
```

## Vorabversion 0.6.0-rc.2

**Fahrzeugtest und Rückbau am echten CIC stehen aus.** Der [USB-Release](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0-rc.2) ist eine Prüfversion für den E91 mit B1009-500-1019C Build 91, Revision 41787. [Menü-Implementierung](https://github.com/alexs2695/bmw-cic-rvc/commit/3f9219622bcce3d5f082b097672b90e4c9d47ed1) · [USB-Anleitung](../docs/e91/usb.de.md)

## Installationsfortschritt · Deutsch und Englisch

Die [Fortschrittsanzeige](https://github.com/alexs2695/bmw-cic-rvc/commit/4ffbf2dbe8ca50c7b9a94af39fe85ced687453d3) gehört zum USB-Installer. Die Pakete nutzen dieselbe geprüfte Plugin-Datei wie die frühere Ausgabe. Der Balken zeigt den jeweiligen Schritt und steigt in Fünf-Prozent-Schritten. [Deutsch](../docs/e91/install-progress.png) · [English](../docs/e91/install-progress-en.png)

| Prüfung | Ergebnis |
|---|---|
| Lokale Tests | 27 Tests bestanden. Bei Fehlern beim Kopieren, Rücklesen und Prüfen des Plugins blieb die Anzeige bei 5 %, 45 % bzw. 95 %. |
| E91 mit Serien-PDC | Englisch 20261231T111715, Deutsch 20261231T112021. Beide SH-4-Testfassungen zeigten alle 21 Werte von 0 bis 100 %. Der Test prüfte die gefüllte Breite und den Prozentbereich im Bild. `DONE install` ging der Anzeige von 100 % voraus. |
| Fehler beim Rücklesen | Beim simulierten Lesefehler blieb die Anzeige in beiden Sprachen bei 45 %. Das Plugin wurde nicht installiert. Nach dem erneuten Start gelang die Installation. |
| Rückbau und Parkmenü | Beide Testläufe stellten die ursprüngliche Codierung bytegenau wieder her. Lauf 20261231T112332 prüfte die aktive Parkansicht. |

Im ersten englischen Durchlauf löste ein Abbruch der BMW-Oberfläche beim erneuten Installationsversuch einen Neustart des Emulators aus. Der Test startet jede USB-Sitzung jetzt vom BMW-Hauptmenü aus. Die Auswertung der Rückkehr zur BMW-Oberfläche vergleicht den Bereich der Menüeinträge. Beide vollständigen Menütests und der Test der aktiven Parkansicht liefen danach ohne HMI-Neustart durch.

### Prüfsummen für 0.6.0-rc.2

```text
4c1cd9fc703774809a0e209fb2bcc37579976581115ea5cc56af7f6656991e74  BMW-CIC-RVC-1019C-0.6.0-rc.2-DE.zip
042bba240e1dd407b8e1a558d6ddc787089e0d8f6f1a5ab3fe8bc1594a816a09  BMW-CIC-RVC-1019C-0.6.0-rc.2-EN.zip
566f4e56559957d0d89b3f204459661751d3acc4588edf22864d30048475af13  E91/MAINT (DE)
08a2a59670d003502dceeeec8d937b21d077f0a0649c9b0c57e7b2332d57dc03  E91/MAINT (EN)
bf48168a00666bc71230cec5962b1e41987cd37fd80a367e6ad4dfcbddb18522  ParkingMenu.so
```

## Frühere Ausgabe ohne Fortschrittsanzeige

Die [Sprachvarianten](https://github.com/alexs2695/bmw-cic-rvc/commit/ef06b0f6ffa2da7f059321e0ea32eef63dd0c8be) verwenden dasselbe Plugin. Die deutsche ZIP ist bytegleich mit dem ursprünglichen Archiv und trägt jetzt den Zusatz `-DE`. Die englische ZIP enthält das übersetzte Menü und `README.TXT`. Die Menüaufnahmen stammen aus dem eigenen E91-Emulator. [Deutsch](../docs/e91/menu.png) · [English](../docs/e91/menu-en.png)

| Prüfung | Ergebnis |
|---|---|
| Paketprüfung | Alle 25 lokalen Tests bestanden. Beide Starter akzeptierten ihre eigene `START.TXT` und lehnten die Paketkennung der anderen Sprache ab. Die eingebetteten Plugin-Dateien stimmen überein. |
| E91 mit Serien-PDC | Englisch 20261231T105033, Deutsch 20261231T105330. Beide Testfassungen prüften die Menüauswahl, den Abbruch, die Sperre vor der Freigabe und alle fünf Aktionen. Nach dem Rückbau entsprach der gesamte ExBox-Block wieder dem Ausgangszustand. |
| Aktives Parkmenü | Lauf 20261231T105616 mit aktiver Codierung. Das Kamerafenster öffnete beim simulierten Rückwärtsgang. |
| Englisches Release-Paket | Lauf 20261231T105705. Der englische Installer aus der ZIP öffnete und schloss das Menü am simulierten USB-Pfad. Ohne passendes Flash-Abbild blieb die Installation gesperrt. |

### Frühere Prüfsummen der beiden ZIP-Dateien

```text
d7b385a756ebcb0dbd7790fa6a75068f0f241b2d2a948d36996514902bb4b7de  BMW-CIC-RVC-1019C-0.6.0-rc.2-DE.zip
dfbb6ee0ff895c063f081147c9629b255db1913b5199d762dd7f3ae765117713  BMW-CIC-RVC-1019C-0.6.0-rc.2-EN.zip
7fc21613471a3856e60555e797c714a1fab893a0df56682ed9458273fe31ac8c  E91/MAINT (EN)
```

## Ursprüngliche deutsche Ausgabe

| Prüfung | Ergebnis |
|---|---|
| Lokale Tests | 25 Tests für Installer, Menü, Backup und ZIP. Abbruch, fehlende Bestätigung, unvollständige Eingaben, fremde Software und fehlende Sicherungen wurden geprüft. Die Grafiktests für 54.050 Punkte und 1.081 Lenkwinkel sowie der Rastertest waren erfolgreich. |
| iDrive-Menü im E91 | Lauf 20261231T012918. Das Menü wurde auf dem 1280 × 480 Display geöffnet. Die Drehbewegungen und Tastendrücke kamen über den iDrive-Kanal des Emulators. Die Rückfrage startete auf **Zurück**. Abbruch und Rückkehr zur BMW-Anzeige funktionierten. [Bild aus dem Emulator](../docs/e91/menu.png) |
| Sicherung und Installation | Der Starter aus der ZIP öffnete die SH-4-Testfassung `REHEARSE`. Eine separate Sicherung und das automatische Backup bei der Installation wurden geprüft. Die Kopie war bytegleich mit der HmiMain-Testdatei. Die Codierung blieb zunächst unverändert. |
| Freigabe und Diagnose | **Kamera codieren** blieb bis zum Bereitschaftssignal gesperrt. Der Test übernahm das Signal vom laufenden Serien-PDC-Plugin und verifizierte danach die neue ExBox-Codierung. **Diagnose speichern** erzeugte `PARK.TXT`. |
| Rückbau | **Rückbau** stellte alle 120 Bytes des ursprünglichen ExBox-Blocks wieder her. Der Plugin-Ordner und der lokale Wiederherstellungsdatensatz waren anschließend entfernt. |
| Aktives Parkmenü | Lauf 20261231T013201. Im separaten E91 mit aktiver Codierung öffnete der Rückwärtsgang das Kamerafenster. PDC-Abstände und Gangwechsel wurden erkannt. |
| Original-ZIP | Lauf 20261231T013524. Der unveränderte Starter und `MAINT` aus dem Archiv öffneten das Menü am simulierten USB-Pfad `/fs/usb0`. Ohne passendes Flash-Abbild zeigte die Fahrzeugfassung **CIC-Version nicht erkannt** und sperrte die Schreibaktionen. **BACK** schloss das Menü. |
| Abschluss | Alle drei E91-Läufe endeten ohne HMI-Neustart, ohne Änderungen am emulierten Flash und ohne Schreibvorgänge im emulierten Codierspeicher. Die Schreibtests verwendeten temporäre Dateien. |

Das Testskript startet das dekodierte USB-Skript mit QNX `ksh`. Die USB-Erkennung im Handschuhfach, die Bedienung am Fahrzeug, die echte Codierung, das FBAS-Bild und der Rückbau am Gerät gehören zur [Hardwareabnahme](../docs/roadmap.de.md). Die Aufnahme des Menüs stammt aus dem eigenen E91-Testlauf. Schrift und Layout wurden für das Projekt erstellt.

### Prüfsummen der ursprünglichen Ausgabe

```text
d7b385a756ebcb0dbd7790fa6a75068f0f241b2d2a948d36996514902bb4b7de  BMW-CIC-RVC-1019C-0.6.0-rc.2.zip
8802448bbd2e409bd4289d541ea61472bc3e96dc34e4fc3289f86e313423098f  MAINT
bf48168a00666bc71230cec5962b1e41987cd37fd80a367e6ad4dfcbddb18522  ParkingMenu.so
```

## Frühere Version 0.6.0-rc.1

**Fahrzeugtest und Rückbau am echten CIC stehen aus.** Der [USB-Release](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0-rc.1) ist eine Prüfversion für den E91 mit 1019C Build 91. Der getestete Ablauf verwendete ein einziges Archiv.

| Prüfung | Ergebnis |
|---|---|
| Mac · 128 MiB | Eine lokale Kopie des vorhandenen Flash-Abbilds diente als schreibgeschütztes Testgerät. Die PDC-Codierung im Test war synthetisch. Sicherung und Original waren bytegleich. Die Aktivierung änderte nur die vorgesehenen Werte. Nach dem Rückbau entsprach der gesamte ExBox-Block wieder dem Ausgangszustand. |
| Installer und ZIP | 20 Tests für den Installer, je ein Test für Sicherungsprüfung und USB-Starter. Fehlende und beschädigte Sicherungen, falsche Software, fremde Dateien, Mehrfachaufrufe und unterbrochene Codierung wurden geprüft. |
| QNX mit Serien-PDC | Lauf 20261231T005916. Das Fahrzeug-Plugin meldete Bereitschaft. Der aus der ZIP dekodierte Starter führte im temporären Dateisystem Installation, Aktivierung, Diagnose und Rückbau aus. Die Testfassung ersetzte den Gerätespeicher durch eine separate HmiMain und die Codierblöcke durch Dateien. |
| QNX mit aktivem Parkmenü | Lauf 20261231T010042. Der Fahrzeugbuild öffnete bei simuliertem Rückwärtsgang das Kamerafenster. PDC-Abstände und Gangwechsel wurden erkannt. Der echte FBAS-Eingang lässt sich damit nicht prüfen. |
| Abschluss | Beide QNX-Läufe endeten mit null HMI-Neustarts, null Änderungen am emulierten Flash und null Schreibvorgängen im simulierten Codierspeicher. Schreibtests liefen ausschließlich auf temporären Dateien. |

Das physische USB-Verhalten, die Änderungen am Codierdienst, das Livebild und die Serien-PDC nach dem Rückbau müssen am Gerät bestätigt werden. [Prüfschritte](../docs/roadmap.de.md) · [USB-Anleitung](../docs/e91/usb.de.md)

### Prüfsummen der Testversion

```text
d698dfcacf12f6306fa6da2c16f20c2099df0f72d37381b99cb95de6e1575ff9  BMW-CIC-RVC-1019C-0.6.0-rc.1.zip
d5b0a2eeea85f84183ec2da4e1651259bbf9ce8cec6d4d663519289f75e8b696  MAINT
c1c1c77969e463db55a6dc2a1e5667e4675c3b7fac42dc6da54301992b73f892  ParkingMenu.so
```

## Frühere Version 0.5

Stand 30.12.2026. Keine Verbindung zum Fahrzeug, keine Änderung an der vorhandenen Sicherung. Die folgenden Tests liefern keinen Nachweis für den realen USB-Start, einen Stromausfall, die Schreibbarkeit der echten EFS-Partition oder ein reales Kamerabild.

| Schritt | Zunächst beobachteter Fehler | Geprüftes Ergebnis |
|---|---|---|
| Fahrzeug-Build | Bibliothek und Installer fehlten. | QNX 6.3.2 SH-4, alle 32 Plugin- und 33 Installer-Importe in den lokalen Bibliotheken gefunden. |
| Diagnose mit Serien-PDC | Der Laborstand benötigte QEMU-Erweiterungen. | Der Fahrzeugbuild läuft ohne Labor-Marker und ohne Videohelfer. Im Lauf 20261230T235150 meldet er `observe only`, beide PDC-Zustände, acht Abstände, Gang und simulierte rohe Lenkwerte. |
| Vorcodiertes Menü | Erst getrennt mit virtuellem Parkmenü prüfbar. | Lauf 20261230T235302 mit simulierten Fahrzeugsignalen und Videodiensten. BMW-Fenster öffnet und schließt, Abstände reagieren, HmiMain fordert Video an. Das Fenster ohne reale FBAS-Quelle ist schwarz. |
| USB-Probe unter QNX | Die reguläre HmiMain-Datei war im Gerät unter dem vermuteten Pfad verdeckt. | Eine separate unveränderte HmiMain als 16.556.032-Byte-Testgerät verwendet. In einem temporären Verzeichnis sichert der SH-4-Prüfbuild, installiert, erkennt Wiederholung, exportiert, entfernt und erkennt erneutes Entfernen. KSH-Start des Logexports unter QNX erfolgreich. Hier wurden keine echten Mount-Befehle verwendet. |
| Fehlersimulation auf dem Mac | Die erste Fassung erkannte fehlende Plugin-Freigabe nicht. | Elf Installer-Tests einschließlich falscher Firmware, fehlender Freigabe, fehlenden Platzes, falscher Daten, Schreibfehlern, simuliertem Remount-Fehler, fremder Dateien und Wiederholung bestanden. ASan und UBSan ohne Befund. LLVM-Zeilenabdeckung der Host-Testfassung des Installers 97,02 %. Hardware-Code ist darin nicht enthalten. |
| 128-MiB-Probe | Ein vorhandener Dateiname allein wäre kein Nachweis. | Kopie des vorhandenen FS0-Abbildes als schreibgeschütztes Testgerät auf dem Mac, Codierblöcke aus dem Emulator. Vollsicherung, SHA-256-Vergleich, Wiederholung, Erhalt einer fremden Datei und Rückbau bestanden. Temporäre Kopien wurden entfernt. |
| Sicherungsprüfer | Eine beschädigte Codierdatei gleicher Länge blieb zunächst unentdeckt. | Geänderte Codierdatei, fehlerhaftes Abbild, falsche HmiMain und fehlender Beleg werden abgewiesen. Vollständiges Testbackup über die Mac-Startdatei erfolgreich überprüft. |
| USB-Pakete | Installationsmedien fehlten. | Alle vier ZIPs entpackt und geprüft. Jeder Starter wurde mit einem lokalen Testprogramm und dem jeweiligen Aktionsmerkmal genau einmal ausgeführt. Fremdes Merkmal und Wiederholung blockiert. SHA-256-Listenprüfung der Ausgabekopien bestanden. |

Beide finalen QNX-Läufe endeten mit **0 HMI-Neustarts, 0 geänderten Flash-Einheiten, 0 EFS-Schreibfenstern und 0 Codierschreibvorgängen**. Diese Werte betreffen den Emulator. Der reale Installer benötigt bei Installation und Rückbau ein beschreibbares EFS-Fenster.

### SHA-256 der Binärdateien von 0.5

```text
9d773fda92d8543e81d03a69176ee205a22b45a868e9d85a63b0235d375e8b8e  ParkingMenu.so
a620e7483e8c7eee7ecf4e191956b61017240ac7245c5a61bb60e1a17377b832  MAINT
```

Die Dateien stammen aus dem lokalen Build. Keine BMW-Firmware und keine Diagnose- oder Sicherungsdaten sind in den USB-Archiven enthalten. Die Prüfung umfasst lokale Codekontrolle und automatisierte Tests. Eine unabhängige Zweitprüfung des Quelltexts steht aus.
