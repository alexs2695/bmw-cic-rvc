<h1 align="center">BMW CIC Rear-View Camera</h1>

<p align="center">
  <strong>English</strong> · <a href="README.de.md">Deutsch</a>
</p>

<p align="center">The plugin brings a camera connected directly to the CIC into the BMW parking menu alongside the factory parking sensors.</p>

<p align="center">
  <strong>E91 · CIC 1019C Build 91</strong> · Tested in the emulator. Vehicle testing and rollback on the physical CIC are still pending.
</p>

<p align="center">
  <strong><a href="https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-EN.zip">English USB package</a></strong> · <a href="https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-DE.zip">Deutsch</a> ·
  <a href="#contribute">Simulator &amp; development</a> ·
  <a href="#installation">Installation</a> ·
  <a href="docs/roadmap.md">Roadmap</a>
</p>

<p align="center">
  <img src="docs/e91/reverse.png" width="880" alt="Simulated E91 reversing view with moving guides and the BMW parking sensors on the right">
</p>

*E91 simulator at 360° steering wheel angle. Front and rear distances appear on the right.*

## Testing with my E91

I tested the CIC software from my BMW E91 in the simulator. Selecting reverse opened the camera view. The guides followed the steering wheel and the parking sensors stayed visible on the right.

When I stopped the video feed, the CIC switched to the large rear PDC view. Changing gears brought the camera view back. [See the PDC fallback](docs/e91/fallback.png)

## Installation

**CIC 1019C Build 91** · [English (EN)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-EN.zip) · [German (DE)](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0/BMW-CIC-RVC-1019C-0.6.0-DE.zip) · [Release and checksum](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0)

This test build requires four front and four rear parking sensors. Check your CIC version and camera wiring before using the USB package on a test bench.

<p align="center">
  <img src="docs/e91/menu-en.png" width="880" alt="English USB menu in the E91 emulator with plugin installation selected and a note about the automatic backup">
</p>

1. [Check your CIC version](docs/install.md#1-identify-your-cic). Follow the illustrated guides for [RCA to Quadlock](docs/install.md#rca-to-quadlock) and [camera power](docs/install.md#camera-power-supply). The camera must supply CVBS on FBAS 1.
2. Extract the ZIP directly onto an empty FAT32 drive. At the bench, wait for the CIC to finish booting and plug the drive into the glovebox USB port.
3. Turn the iDrive controller to **Install plugin** and press it. Turn to **Confirm** and press again. The progress bar tracks the backup, verification and plugin installation.
4. When the bar reaches **100%** and **Plugin installed** appears, close the menu, unplug the drive and restart the CIC. Check the parking sensors and reinsert the same drive.
5. Once you see **Plugin running**, confirm **Code camera**. After **Camera coded**, close the menu, unplug the drive and restart the CIC. Check the picture while stationary.

The menu also offers **Create backup**, **Save diagnostics** and **Roll back** to restore the original coding and remove the plugin. Keep the original file names.

[Step-by-step USB guide](docs/e91/usb.md) · [Undo the installation](docs/e91/usb.md#removal)

## Contribute

**Try it on your computer.** Start the [simulator](docs/e91/lab.md) with your own CIC software. Type `demo` in the terminal. Use `bildaus` to see the parking sensors take over when video stops.

**Different CIC version?** [Report a variant](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml). Share the vehicle series, year and software version if known. Keep your firmware private.

[Contribute and test](CONTRIBUTING.md) · [Porting checklist](docs/porting.md) · [Report a problem](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=problem.yml)

## Compatibility

| CIC software | Status |
|---|---|
| **B1009-500-1019C · Build 91** | [E91 test build](vehicle/TESTS.md) with iDrive menu, backup, diagnostics and rollback. Dynamic guides in the simulator. |
| **B1107-501-1121A** | [Original E60 project](docs/e91/upstream.md) with a composite test signal in one car. |
| **1123L and other builds** | [Per-build checks](docs/roadmap.md) after 1019C qualification. |

## First test without a car

On a Mac with a C and C++ compiler, run the geometry and raster tests from the project root using synthetic data.

```sh
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
BUILD_DIR="$(mktemp -d)"
c++ -std=c++98 -Wall -Wextra lab/test_trajectory.cpp -o "$BUILD_DIR/cic-trajectory"
"$BUILD_DIR/cic-trajectory"
cc -std=c99 -Wall -Wextra lab/test_guides.c -o "$BUILD_DIR/cic-guides"
"$BUILD_DIR/cic-guides"
```

Expect `54050 points, 1081 steering angles OK` and an `OK` line covering validity, timeout, colours and clipping. The [simulator guide](docs/e91/lab.md) explains how to run `demo` with your own CIC data.

## Development and credits

The [roadmap](docs/roadmap.md) covers backup, live video and guides on 1019C before the next port. See the [porting checklist](docs/porting.md) and [test record](vehicle/TESTS.md) in German.

Based on [mr-perfekt's bmw-e60-parkmenu](https://github.com/mr-perfekt/bmw-e60-parkmenu/tree/342dd0a74d73e7ebe8f4fca6d8a551e5d22ba103). The E91 lab uses the [BMW CIC Emulator](https://github.com/isaacrivas10/bmw-cic-emulator). Screenshots show the local emulator with synthetic data. BMW and CIC belong to their respective owners. Independent project under [GPL-3.0](LICENSE).
