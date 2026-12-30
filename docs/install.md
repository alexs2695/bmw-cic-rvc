# Retrofitting a camera in your BMW

**English** · [Deutsch](install.de.md) · [Roadmap](roadmap.md) · [Report a CIC](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

This guide covers identification, installation checks and removal. **Version 0.5 is a bench candidate for an E91 with 1019C.** Live video on physical hardware is pending.

## 1. Identify your CIC

Look for `HmiMain` in an existing version report. An existing plugin installation log may list the build and revision. Some exports include only partial version information in `CICVER/L6Version.txt`. The short identifier `C13` alone is insufficient.

| Finding | Next step |
|---|---|
| B1009-500-1019C, Build 91, revision 41787 | Compare your own HmiMain locally. |
| B1107-501-1121A | Review the [original E60 project](e91/upstream.md). The E91 packages target 1019C. |
| Another or unknown build | [Report the variant](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml) and use the [simulator](e91/lab.md) or host tests. |

If you already have your own HmiMain file, replace the example path below and compare the output to the expected SHA-256 digest.

```sh
shasum -a 256 "/path/to/HmiMain"
```

**Only have your own `FS0.IMG`?** Replace the example path with your existing backup path. This Python 3 command reads the expected HmiMain region for the 1019C profile directly from the image. It creates no files.

```sh
python3 -I -c 'import hashlib,sys; f=open(sys.argv[1],"rb"); f.seek(0x2AD3000); print(hashlib.sha256(f.read(16556032)).hexdigest())' "/path/to/FS0.IMG"
```

**Expected SHA-256 digest for either method**

```text
5514d06f6b6896d0cefa91755b89fd4d30fcd65eae237e3cf6a6d39891156fab
```

A different digest means the expected 1019C region is missing or differs. Stop the installation in that case. Report the build and keep the file private.

## 2. Check the camera and stock PDC

Check front and rear PDC. Use a video tester or monitor at the end of the camera cable. The CIC input expects standard-definition CVBS/FBAS. For a switchable camera, follow its manufacturer's instructions. A passive RCA lead cannot convert AHD. [Decoder reference](https://www.analog.com/en/products/adv7180.html)

FBAS 1 is a candidate for the E91. The documented assignment on the 40-pin A42*1B connector is **18 for FBAS+, 28 for FBAS− and 27 for the shield**. Verify numbering and availability on the specific harness. Keep power and video separate. Identify any source already connected to that input. [BMW installation reference, p. 25](https://www.motor-talk.de/forum/aktion/Attachment.html?attachmentId=733452#page=25)

## 3. Prepare matching packages

The 1019C build uses your own HmiMain and libraries. The local build needs a configured Mac with QNX 6.3.2, the Lima VM and the SH-4 container. The [build procedure](../vehicle/README.md) in German generates the four archives in `vehicle/out/media`. The top-level `stick/` directory belongs to the original E60 project.

Run these commands from the repository root. Expect an `OK` for all four archives.

```sh
cd vehicle/out/media
shasum -a 256 -c SHA256SUMS.txt
```

Extract **one** archive for the selected operation to an empty FAT32 drive with at least 200 MB free. The drive root should look like this before use.

```text
copie_scr.sh
E91/
  MAINT
  READY.TXT
```

## 4. Bench test and first startup

The [USB guide](e91/usb.md) covers stable power, recovery and reading `RESULT.TXT`. The BMW USB launcher may save its script to flash before the backup begins. An interrupted write can require recovery with an external programmer.

1. **Backup 01** · Wait for `DONE backup`. Save the complete folder under `SAVE/` privately on the Mac and check it using `vehicle/Backup-pruefen.command`.
2. **Installation 02** · Proceed after verifying the backup and recovery path. `REMOTE_HMI` must be active. Package 02 verifies another backup before installing the plugin for the next boot. Restart normally after completion.
3. **Diagnostics 03** · Expect `observe only` with stock coding. Check PDC and gear while the vehicle is stationary and secured. Export the log before shutdown. The raw readings support later calibration.
4. **Removal 04** · Restore the original coding first if you changed it separately. Use the matching archive and verify stock PDC after restart. [Removal steps](e91/usb.md#removal)

## 5. When will the picture appear?

The initial diagnostic test uses stock coding. The camera view requires PDC, the L6 parking menu and rear view to be enabled. `RVC_CIC` must match the actual input. [Issue #5](https://github.com/alexs2695/bmw-cic-rvc/issues/5) tracks the physical 1019C configuration. The emulator uses test values.

The first check should produce a verified backup, working stock PDC, a diagnostic log and successful removal. [Test evidence in German](../vehicle/TESTS.md) · [Next test](https://github.com/alexs2695/bmw-cic-rvc/issues/1)
