# Prüfprotokoll · CIC 1019C-car 0.5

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

## SHA-256 der ausgelieferten Binärdateien

```text
9d773fda92d8543e81d03a69176ee205a22b45a868e9d85a63b0235d375e8b8e  ParkingMenu.so
a620e7483e8c7eee7ecf4e191956b61017240ac7245c5a61bb60e1a17377b832  MAINT
```

Die Dateien stammen aus dem lokalen Build. Keine BMW-Firmware und keine Diagnose- oder Sicherungsdaten sind in den USB-Archiven enthalten. Die Prüfung umfasst lokale Codekontrolle und automatisierte Tests. Eine unabhängige Zweitprüfung des Quelltexts steht aus.
