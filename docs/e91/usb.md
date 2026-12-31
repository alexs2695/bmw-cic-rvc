# USB installation for BMW CIC 1019C

**English** · [Deutsch](usb.de.md) · [Check your CIC](../install.md) · [Download the ZIP](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/BMW-CIC-RVC-1019C-0.6.0-rc.2.zip)

**Test build 0.6.0-rc.2 for the E91 with B1009-500-1019C Build 91, revision 41787.** Installation, activation and restoration have been exercised with test data. The vehicle test and removal on the physical CIC are pending.

## Before you connect the drive

- Check your firmware and stock parking sensors. This build expects four sensors at each end, plugin loading enabled (`REMOTE_HMI`) and stock parking settings without an existing camera or Top View.
- For activation, check that the camera supplies CVBS on the free FBAS 1 input. [Wiring and firmware check](../install.md)
- Use a bench with stable power and an independent recovery path. A CIC that cannot boot after a failed write may require an external programmer.
- Download the [ZIP](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/BMW-CIC-RVC-1019C-0.6.0-rc.2.zip) and [checksum](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/SHA256SUMS.txt) from the same private release. Repository access is required.

## 1. Prepare the drive

Extract the ZIP to an empty FAT32 drive with at least 200 MB free. Check the drive root in Finder or Explorer.

```text
copie_scr.sh
LIESMICH.TXT
E91/
  MAINT
  START.TXT
```

Keep `MAINT` and `START.TXT` in the `E91` folder. Use iDrive to select each action. The menu labels are in German.

## 2. Open the menu and install the plugin

1. Wait until the CIC has finished booting. Insert the drive into the glovebox USB port. The **Rückfahrkamera** menu shows the current status at the top right.
2. Turn the controller to **Plugin installieren** (install plugin). The first turn establishes the controller position. Press the controller. **Zurück** (back) is selected by default. Turn to **Bestätigen** (confirm) and press again. Use **BACK** to cancel.
3. The installer automatically creates and verifies a backup. It reads the flash twice and compares the USB copy with the original. It then installs the plugin. The coding remains unchanged in this step.
4. Leave the CIC powered on and the drive connected until **Plugin installiert** appears. This may take several minutes. Press the controller to close the menu and unplug the drive.
5. Copy the newest numbered folder from `SAVE` to your Mac. A complete backup contains `FS0.IMG`, `HMI.BIN`, `EXBOX.BIN` and `OK.TXT`. Keep these files private.
6. Run [Backup-pruefen.command](../../vehicle/Backup-pruefen.command) from the project's `vehicle` folder with `check_backup.py` alongside it. Select the backup folder. Keep the backup on the drive too.

For a separate backup, choose **Sicherung erstellen**. Each installation creates its own fresh backup.

## 3. Activate the camera

1. Restart the CIC. Check the parking sensors and warning tones.
2. Reinsert the same drive after startup. **Plugin gestartet** means the plugin has detected the factory parking sensors. If you see **Plugin installiert**, camera coding is still locked. You can export the log with **Diagnose speichern**.
3. Select **Kamera codieren** and confirm. The installer checks the backup and reads the new settings back after writing them.
4. At **Kamera codiert**, close the menu, unplug the drive and restart the CIC. Select reverse with the vehicle secured. Check the picture, PDC, warning tones and iDrive switching.

Dynamic guides are available in the [simulator](lab.md). The vehicle build uses the BMW parking view. Calibration and physical video-loss detection are tracked in the [roadmap](../roadmap.md).

## Removal

1. Insert the same drive into the fully booted CIC. Select **Rückbau** and confirm.
2. The installer restores the original coding from the local recovery record and checks it. It then removes the plugin.
3. At **Rückbau abgeschlossen**, close the menu, unplug the drive and restart the CIC. Check the parking sensors, warning tones and existing features such as CarPlay.

The tool stops on unrelated changes or a damaged local recovery record. The original USB backup remains available. The BMW USB launcher may save its script before the backup starts. Removal covers the plugin files and changed settings.

## Diagnostics and other actions

| Menu option | On-screen result | USB log |
|---|---|---|
| Sicherung erstellen (backup) | Sicherung geprüft | `DONE backup` |
| Plugin installieren (install) | Plugin installiert | `DONE install` |
| Kamera codieren (code camera) | Kamera codiert | `DONE activate` |
| Diagnose speichern (save diagnostics) | Diagnose gespeichert | `DONE logs` |
| Rückbau (remove) | Rückbau abgeschlossen | `DONE remove` |
| Schließen (close) | BMW menu | `MENU closed` |

Each insertion allows one action. Close the menu and reconnect the drive for the next action. Diagnostics go to `LOG0001/PARK.TXT` or the next available folder. Export them before restarting because the log is stored in RAM.

If you see **Vorgang abgebrochen** or the success message is missing, check `RESULT.TXT` on the drive. Stop before the next step if you see `STOP`, `ERROR`, `CRITICAL` or no `DONE` entry. The latest run starts at the last `START 1019C 0.6 menu` line.

[Test record in German](../../vehicle/TESTS.md) · [Build guide in German](../../vehicle/README.md) · [CIC USB launcher](https://github.com/isaacrivas10/bmw-cic-emulator/tree/main/car/usb)
