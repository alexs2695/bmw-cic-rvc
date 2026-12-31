<h1 align="center">BMW CIC Rear-View Camera</h1>

<p align="center">
  <strong>English</strong> · <a href="README.de.md">Deutsch</a>
</p>

<p align="center">The BMW parking menu shows the camera view beside the factory parking sensors. The camera connects directly to the CIC.</p>

<p align="center">
  <strong><a href="https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.1/BMW-CIC-RVC-1019C-0.6.0-rc.1.zip">Download USB package</a></strong> ·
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

**[Download the USB package for CIC 1019C Build 91](https://github.com/alexs2695/bmw-cic-rvc/releases/download/v0.6.0-rc.1/BMW-CIC-RVC-1019C-0.6.0-rc.1.zip)** · [Release and checksum](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0-rc.1)

This is an E91 test build. **The vehicle test and rollback on the physical CIC are still pending.** The USB workflow was checked with test data. The download requires access to the private repository.

1. [Check your CIC version and wiring](docs/install.md). The camera must supply CVBS on FBAS input 1.
2. Extract the ZIP to an empty FAT32 drive. Insert it on the bench. It saves and verifies the original data before installation.
3. After `DONE install`, restart the CIC and check the parking sensors. Rename `E91/FERTIG.TXT` to `AKTIV.TXT` and reinsert the drive.
4. Restart after `DONE activate`. Select reverse while stationary and check the picture.

[Step-by-step guide](docs/e91/usb.md) · [Remove the installation](docs/e91/usb.md#removal)

## Contribute

**Try it on your computer.** Start the [simulator](docs/e91/lab.md) with your own CIC software. Type `demo` in the terminal. Use `bildaus` to see the parking sensors take over when video stops.

**Different CIC version?** [Report a variant](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml). Share the vehicle series, year and software version if known. Keep your firmware private.

[Contribute and test](CONTRIBUTING.md) · [Porting checklist](docs/porting.md) · [Report a problem](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=problem.yml)

## Compatibility

| CIC software | Status |
|---|---|
| **B1009-500-1019C · Build 91** | [E91 test build](vehicle/TESTS.md) with backup, diagnostics and rollback. Dynamic guides in the simulator. |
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
