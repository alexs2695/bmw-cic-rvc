# USB installation for BMW CIC 1019C

**English** · [Deutsch](usb.de.md) · [Check your CIC](../install.md) · [Download the ZIP](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.1/BMW-CIC-RVC-1019C-0.6.0-rc.1.zip)

**Test build 0.6.0-rc.1 for the E91 with B1009-500-1019C Build 91, revision 41787.** Installation, activation and restoration have been exercised with test data. The vehicle test and removal on the physical CIC are pending.

## Before you connect the drive

- Check your firmware and stock parking sensors. This build expects four sensors at each end, plugin loading enabled (`REMOTE_HMI`) and stock parking settings without an existing camera or Top View.
- For activation, check that the camera supplies CVBS on the free FBAS 1 input. [Wiring and firmware check](../install.md)
- Use a bench with stable power and an independent recovery path. A CIC that cannot boot after a failed write may require an external programmer.
- Download the [ZIP](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.1/BMW-CIC-RVC-1019C-0.6.0-rc.1.zip) and [checksum](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.1/SHA256SUMS.txt) from the same private release. Repository access is required.

## 1. Prepare the drive

Extract the ZIP to an empty FAT32 drive with at least 200 MB free. Check the drive root in Finder or Explorer.

```text
copie_scr.sh
LIESMICH.TXT
E91/
  INSTALL.TXT
  MAINT
```

The filename in `E91` selects what happens when you connect the drive. **For backup only**, rename `INSTALL.TXT` to `BACKUP.TXT` before connecting it. For installation, leave its name unchanged.

## 2. Install and check the backup

1. Wait until the CIC has fully started. Insert the drive into the direct CIC USB port in the glove box.
2. The installer checks the firmware and saves the flash image and both coding blocks. It reads the flash a second time and compares it with the USB copy before installing. The first step preserves the parking menu settings.
3. The copy may take several minutes. Use the bench service console to check the last line of `RESULT.TXT`. Wait for `DONE install` or `DONE backup`. The file `FERTIG.TXT` indicates that the command was accepted. Stop if you see `STOP`, `ERROR`, `CRITICAL` or no completion message.
4. Remove the drive after completion. Copy the full `SAVE/B0001` folder, or the latest numbered folder, to your Mac. A complete backup contains `FS0.IMG`, `HMI.BIN`, `EXBOX.BIN` and `OK.TXT`. Keep these files private.
5. On the Mac, use [Backup-pruefen.command](../../vehicle/Backup-pruefen.command) from the `vehicle` directory with `check_backup.py` beside it. Select the backup folder. The checker verifies sizes, checksums and the HmiMain version. Leave a copy on the drive.

For backup only, stop here. To install later, rename `FERTIG.TXT` to `INSTALL.TXT`. The installer creates a new backup folder.

## 3. Activate the camera

1. Restart the CIC normally and confirm that stock PDC and the warning tones work.
2. On your computer, rename **`E91/FERTIG.TXT` to `E91/AKTIV.TXT`**. Change only the name. If extensions are hidden, rename `FERTIG` to `AKTIV`.
3. Reinsert the same drive. The installer checks the running plugin and the backup, then enables the input and parking menu. It reads the settings back after each change.
4. Wait for `DONE activate`. Remove the drive, restart the CIC and test the reverse view, PDC, warning tones and iDrive switching with the vehicle secured.

Dynamic guides are available in the [simulator](lab.md). The vehicle build uses the BMW parking view. Calibration and physical video-loss detection are tracked in the [roadmap](../roadmap.md).

## Removal

1. Rename `E91/FERTIG.TXT` to **`E91/RUECK.TXT`**. Use the matching installer version.
2. Reinsert the drive into the running CIC. The installer reads the original settings from its local recovery record. It restores and checks the coding before removing the plugin.
3. Wait for `DONE remove`. Remove the drive, restart and verify stock PDC, warning tones and any installed features such as CarPlay.

The tool stops on unrelated changes or a damaged recovery record. The original USB backup remains available. The BMW USB launcher may save its script before the backup begins. Removal covers the plugin files and the affected settings.

## Diagnostics and other actions

| Filename in `E91` | Action | Last line of `RESULT.TXT` |
|---|---|---|
| `BACKUP.TXT` | Backup only | `DONE backup` |
| `INSTALL.TXT` | Back up and install | `DONE install` |
| `AKTIV.TXT` | Activate the camera and parking menu | `DONE activate` |
| `LOG.TXT` | Export session data | `DONE logs` |
| `RUECK.TXT` | Restore coding and remove the plugin | `DONE remove` |

For each action rename `FERTIG.TXT` once. Export the log before shutdown. The result is in `LOG0001/PARK.TXT` or the next available folder. Restart clears the log in RAM.

[Test record in German](../../vehicle/TESTS.md) · [Build guide in German](../../vehicle/README.md) · [CIC USB launcher](https://github.com/isaacrivas10/bmw-cic-emulator/tree/main/car/usb)
