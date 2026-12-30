# USB backup, installation and removal

The experimental 0.5 build targets CIC B1009-500-1019C, Build 91, revision 41787. The tests used macOS and the QNX emulator. Physical CIC testing is pending. Start with the backup on a bench with stable power and an independent recovery method. An interrupted flash write can prevent startup and make USB recovery unavailable.

## Preparing the media

Build the four matched archives using the [development guide](../../vehicle/README.md) in German. Keep the matching removal archive. The installer stores a verified backup before each fresh installation. BMW's USB launcher may have already saved its script to the persistence partition when that backup starts.

Use one archive per empty FAT32 drive with at least 200 MB free. Check the hashes in `vehicle/out/media/SHA256SUMS.txt`. Extract the contents to the drive root. The root must contain `copie_scr.sh`, `E91/MAINT` and `E91/READY.TXT`.

| Archive | Operation | Completion in `RESULT.TXT` |
|---|---|---|
| `01-Backup-backup.zip` | Save flash and coding data | `DONE backup` |
| `02-Installation-install.zip` | Verify compatibility, back up, install | `DONE install` |
| `03-Diagnose-logs.zip` | Export session data to `LOG0001/PARK.TXT` or the next available folder | `DONE logs` |
| `04-Rueckbau-remove.zip` | Remove the matching plugin files | `DONE remove` |

## Checking the backup

1. Wait until the CIC has fully started, then use its direct USB port. The launcher renames `READY.TXT` to `USED.TXT` before execution. Use the bench service console to confirm the final status in `RESULT.TXT` before removing the drive. The two flash reads can take several minutes. Stop on `ERROR`, `STOP`, `CRITICAL` or missing completion.
2. Copy the complete `SAVE/B0001` folder, or the next numbered folder, to private storage. A complete backup contains `FS0.IMG`, `HMI.BIN`, `EXBOX.BIN` and `OK.TXT`. An image ending in `.PRT` is incomplete.
3. On macOS open `vehicle/Backup-pruefen.command` and select the folder. The checker verifies the 134,217,728-byte image, CRC32 values for all three data files and the HmiMain SHA-256 digest. Keep the resulting image digest with your private copy. Backups contain sensitive data.

## Installation and diagnostics

The installer checks HmiMain, plugin loading, free space and ownership of the destination. It compares a fresh flash image to a second read before writing the new `PRK` files. An identical installation reports `ALREADY INSTALLED`. After completion, remove the drive and restart the CIC normally.

Keep the original PDC coding for the first test. The plugin reports `observe only` and records PDC, gear and raw steering values. With compatible parking menu and camera coding it can request the native FBAS view. The vehicle build still needs steering calibration and validation of signal loss. Dynamic lines are currently limited to the emulator.

Export the log using archive 03 before powering down. The RAM log starts over at about 128 KiB. A gear value of −1 means unavailable. `steerRaw` contains raw fields.

## Removal

Restore any separately changed parking menu coding first and check the original PDC page. Without the plugin, active L6 menu coding can leave the car without the PDC display.

Use archive 04 from the matching build on a fresh drive. The tool checks the ownership marker and file contents before removing the manifest and the remaining plugin files. It stops on foreign content. After `DONE remove`, remove the drive and restart normally. Check PDC, warning tones and CarPlay.

The USB procedure removes the plugin. Restoring an unbootable unit may require an external programmer. Keep the original backup separate from the new ones. [German instructions](usb.de.md) · [Test record in German](../../vehicle/TESTS.md)
