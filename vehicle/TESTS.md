# Prüfprotokoll · 1019C-car 0.6.0-rc.1

**Fahrzeugtest und Rückbau am echten CIC stehen aus.** Der [USB-Release](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0-rc.1) ist eine Prüfversion für den E91 mit 1019C Build 91. Der getestete Ablauf verwendet ein einziges Archiv.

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
