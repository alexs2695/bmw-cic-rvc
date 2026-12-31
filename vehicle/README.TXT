BMW CIC Rear-view camera | 1019C Build 91 | 0.6.0-rc.2 | EN

Bench test build for the E91 with four front and four rear parking
sensors. Tested with sample data in the E91 emulator. Installation
and rollback on the physical CIC are still pending.
https://github.com/alexs2695/bmw-cic-rvc/blob/main/docs/install.md

1. Check the CIC version. The camera must supply CVBS on the free
   FBAS 1 input. Use a stable power supply and have an independent
   recovery method available at the bench.

2. Extract the ZIP to an empty FAT32 drive with at least 200 MB free.
   Check that copie_scr.sh, README.TXT and the E91 folder are at the
   root of the drive. Keep all file names unchanged.

3. Wait until the CIC has finished booting. Insert the drive into the
   glovebox USB port. Turn the iDrive controller to select an action
   and press it. Turn to Confirm and press again to begin.
   Choose Back or press BACK to cancel.

4. Select Install plugin. The installer saves and verifies your original
   data first. Select Create backup for a backup alone. Leave the USB
   drive connected until the operation finishes. The bar reaches 100%
   once the plugin and the read-only status have been verified.

5. When Plugin installed appears, close the menu and remove the drive.
   Keep a private copy of the SAVE folder. Restart the CIC, check the
   parking sensors and reinsert the same drive with the backup on it.

6. When Plugin running appears, confirm Code camera. At Camera coded,
   close the menu, unplug the drive and restart the CIC. Check the
   picture, parking sensors and warning tones while stationary.

Roll back restores the original coding and removes the plugin. Restart
the CIC and check the parking sensors, warning tones and CarPlay.
Save diagnostics writes the log to LOG0001/PARK.TXT or the next free
folder. Each insertion allows one action.

If an operation fails, check RESULT.TXT before continuing. The backup
contains private data. The ZIP contains no BMW firmware.
