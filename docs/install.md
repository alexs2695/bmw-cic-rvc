# Retrofitting a camera in your BMW

**English** · [Deutsch](install.de.md) · [Roadmap](roadmap.md) · [Report a CIC](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

This guide covers identification, installation checks and removal. **Version 0.6.0-rc.2 is a bench candidate for an E91 with 1019C.** The vehicle test and physical rollback are pending.

## 1. Identify your CIC

Look for `HmiMain` in an existing version report. An existing plugin installation log may list the build and revision. Some exports include only partial version information in `CICVER/L6Version.txt`. The short identifier `C13` alone is insufficient.

| Finding | Next step |
|---|---|
| B1009-500-1019C, Build 91, revision 41787 | Compare your own HmiMain locally. |
| B1107-501-1121A | Review the [original E60 project](e91/upstream.md). The E91 ZIP targets 1019C. |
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

## 3. Prepare the USB drive

Download the [English 1019C ZIP (EN)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/BMW-CIC-RVC-1019C-0.6.0-rc.2-EN.zip) and [checksum file](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.2/SHA256SUMS.txt) to the same folder. You need access to the private repository. A local build puts both ZIP files and the checksums in `vehicle/out/media`. [Build guide in German](../vehicle/README.md)

Open a terminal in this folder on macOS and check the ZIP.

```sh
grep -- '-EN\.zip$' SHA256SUMS.txt | shasum -a 256 -c
```

Expect `OK`. Extract the ZIP to an empty FAT32 drive with at least 200 MB free. Check for `copie_scr.sh`, `README.TXT` and the `E91` folder at the root.

## 4. Bench installation

The [USB guide](e91/usb.md) covers the full procedure and backup verification. Use stable power and have an independent recovery route available.

1. **Back up and install.** Wait for the CIC to finish booting and insert the drive in the glovebox USB port. Select **Install plugin** and press the controller. Turn to **Confirm** and press again. Installation starts after backup verification.
2. **Activate the camera.** At **Plugin installed**, close the menu, unplug the drive and restart the CIC. Check the parking sensors. Reinsert the same drive. At **Plugin running** confirm **Code camera**. After **Camera coded**, close the menu, unplug the drive and restart.
3. **Check the picture.** Select reverse with the vehicle secured. Check the picture, PDC and warning tones. [The 1019C hardware test](https://github.com/alexs2695/bmw-cic-rvc/issues/5) tracks the physical results.
4. **Remove.** Reinsert the drive, select **Roll back** and confirm. The installer restores the original settings before removing the plugin. At **Rollback complete**, close the menu, unplug the drive and restart. [Removal details](e91/usb.md#removal)

The [test record](../vehicle/TESTS.md) in German covers the simulator and local USB tests.
