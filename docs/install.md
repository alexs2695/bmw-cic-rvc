# Retrofitting a camera in your BMW

**English** · [Deutsch](install.de.md) · [Roadmap](roadmap.md) · [Report a CIC](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

This guide covers identification, installation checks and removal. **Version 0.6.0 is a bench candidate for an E91 with 1019C.** The vehicle test and physical rollback are pending.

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

Check the factory parking sensors at both ends of the car. Secure the vehicle against rolling. [RCA to Quadlock](#rca-to-quadlock) · [Camera power supply](#camera-power-supply)

### RCA to Quadlock

1. **Check the video signal.** Power the camera as specified by its manufacturer. First connect the yellow RCA plug behind the CIC to a video tester. Look for a steady **CVBS (FBAS)** picture in PAL or NTSC. If the tester shows AHD, follow the camera instructions to switch to CVBS and test again. A passive adapter cannot convert AHD. [Decoder reference](https://www.analog.com/en/products/adv7180.html)
2. **Check the input.** Version 0.6.0 selects FBAS 1. Compare the 40-pin Quadlock (X13812 / A42\*1B) with the wiring diagram for your E91. The illustration applies to a confirmed, unused input. If any contacts are occupied, identify the existing source before connecting the camera. [BMW installation guide, pp. 6 and 12](https://www.e90post.com/forums/attachment.php?attachmentid=1164691&d=1425036692#page=6)

![RCA plug and adapter socket. Yellow leads to pin 18, blue to pin 28. Pin 27 is marked separately for the shield.](e91/cinch-rca.png)

3. **Check the adapter.** Use a female RCA socket with a compatible CIC harness. Check the wiring with a continuity tester while the adapter is unplugged. The colors in the drawings identify the functions.

| Adapter connection | Quadlock | Function |
|---|---|---|
| RCA center contact | **18** | FBAS+ · Video signal |
| RCA outer ring | **28** | FBAS− · Video return |
| Separate harness shield as specified by the adapter diagram | **27** | Shield |

**Keep 12 V off the video pins.** If the adapter has only two video wires, leave pin 27 empty. Do not bridge pins 27 and 28. Keep the video return separate from chassis ground. Insulate any unused auxiliary wire on the RCA cable at both ends.

![Quadlock with pins 18, 28 and 27 highlighted. The CIC socket is on the left and the mirrored contact side of the harness plug is on the right.](e91/quadlock-fbas1.en.png)

4. **Connect the plug.** Disconnect power following BMW's procedure before removing or inserting terminals. With the same top edge facing up, the wire side of the plug matches view A. The contact side is mirrored as shown in view B. Check the numbers molded into the housing. Lock the terminals into place, secure the insert and plug the yellow RCA lead into the adapter socket. [Connector view, figure 3 on page 10](https://www.bmwcustomretrofit.com/Manuals/Extended_BMW_Exx_CIC_Camera_Emulator_Rev_2.pdf#page=10)

### Camera power supply

The drawing applies to cameras rated by the manufacturer for **12 V automotive use**. Check the voltage, polarity and current draw of your model. Choose **one** of the two sources. Fuse the positive lead as close to the power tap as possible. Size the fuse for the manufacturer's specifications and the wire gauge.

![Two alternative power sources. A shows switched power from the fuse box behind the glovebox and a chassis ground. B shows power and ground from the socket on the left of the trunk. Both positive leads are fused.](e91/camera-power.en.png)

- **A · Passenger-side fuse box.** Use the fuse chart behind the glovebox to identify a suitable switched accessory circuit. Fit a compatible fuse tap with a separate fuse for the camera and retain the original fuse. Connect the negative lead to a designated chassis ground point. [BMW owner's manual, p. 236](https://www.carmanualsonline.info/bmw-3-series-2010-owners-manual/?srch=glove+box)
- **B · 12 V socket on the left side of the trunk.** If the socket is fitted and switched, use a matching plug with a fused output. Run both positive and negative leads from the plug to the camera. A correctly rated fuse inside the plug can protect the outgoing cable. [BMW E91 Sports Wagon, p. 18](https://bmwtechinfo.bmwgroup.com/sib_attachments/B061105E91SportWagon.pdf#page=18)

**Measure before installation.** Check the voltage at the camera under load, including with the engine running. With the ignition on, the camera needs power even when you open the parking view using the PDC button. Lock the car, let it go to sleep and confirm that the supply switches off. Choose a different source if voltage remains.

*The project illustrations show the wiring schematically. Use your vehicle's fuse chart to locate the correct fuse.*

## 3. Prepare the USB drive

Download the [English 1019C ZIP (EN)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-EN.zip) and [checksum file](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/SHA256SUMS.txt) to the same folder. A local build puts both ZIP files and the checksums in `vehicle/out/media`. [Build guide in German](../vehicle/README.md)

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
