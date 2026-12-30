# BMW CIC Rear-View Camera

**English** · [Deutsch](README.de.md)

Retrofit a rear-view camera into the original BMW CIC parking menu and keep the factory parking sensors (PDC) on screen. The project aims to use the CIC's composite video input and a native plugin without an extra RVC emulator.

[Run the simulator](docs/e91/lab.md) · [Firmware support](#firmware-support) · [USB backup and removal](docs/e91/usb.md) · [Report a problem](https://github.com/alexs2695/bmw-cic-rvc/issues/new/choose)

![CIC parking menu with steering guides and front and rear PDC](docs/e91/reverse.png)

*E91 simulation at +360° steering wheel angle. The QNX renderer draws the guides over a simulated parking bay. Try [straight ahead](docs/e91/straight.png) or [video loss](docs/e91/fallback.png).*

## Firmware support

The target is BMW vehicles equipped with CIC. Each port depends on the exact HmiMain build, the vehicle's PDC and gear signals, and a working FBAS (CVBS) input.

| Target | Evidence | Status |
|---|---|---|
| E60 family · B1107-501-1121A | Upstream 0.3 showed a composite test signal beside factory PDC in one car. | [Original project notes](docs/e91/upstream.md) |
| E91 · B1009-500-1019C, Build 91 | Emulator 0.4 shows dynamic lines, PDC, iDrive switching and fallback when the video stream stops. | [Simulator guide](docs/e91/lab.md) |
| E91 · same build | Vehicle candidate 0.5 logs raw steering, gear and PDC, and requests the native camera view with suitable coding. | [Bench testing pending](vehicle/TESTS.md) · German |
| Other CIC builds and model series | Each needs its own compatibility checks and test evidence. | [Porting checklist](docs/porting.md) |

## First test

From the repository root, run the geometry and raster tests on a Mac with a C and C++ compiler. These tests use synthetic data.

```sh
export SDKROOT="$(xcrun --sdk macosx --show-sdk-path)"
BUILD_DIR="$(mktemp -d)"
c++ -std=c++98 -Wall -Wextra lab/test_trajectory.cpp -o "$BUILD_DIR/cic-trajectory"
"$BUILD_DIR/cic-trajectory"
cc -std=c99 -Wall -Wextra lab/test_guides.c -o "$BUILD_DIR/cic-guides"
"$BUILD_DIR/cic-guides"
```

Expect `54050 points, 1081 steering angles OK` and an `OK` line covering validity, timeout, colours and clipping. The simulator guide explains how to run `demo` with your own CIC data.

## Vehicle build

The [build instructions](vehicle/README.md) in German generate four matched USB packages locally. The current vehicle candidate is specific to the E91 1019C profile. The root build and `stick/` are for the upstream E60 version.

Use the [backup and recovery guide](docs/e91/usb.md) before any bench work. The installer verifies a fresh flash copy and preserves the existing coding. If you have enabled the L6 parking menu separately, restore the original coding before removal. A CIC that cannot boot may require an external programmer.

The next milestone is a verified E91 bench test with live FBAS, PDC and a working rollback. Steering calibration and a test of the actual graphics layer must precede dynamic lines on hardware.

## Contributions and credits

Report the vehicle series, HmiMain build, test environment and observed behaviour. Keep flash images, coding files, identifiers and raw logs private. Use a private channel with the maintainer for security concerns.

Based on [mr-perfekt's bmw-e60-parkmenu](https://github.com/mr-perfekt/bmw-e60-parkmenu/tree/342dd0a74d73e7ebe8f4fca6d8a551e5d22ba103). The E91 lab uses the [BMW CIC Emulator](https://github.com/isaacrivas10/bmw-cic-emulator). Screenshots show the local emulator with synthetic data. BMW and CIC belong to their respective owners. Independent project under [GPL-3.0](LICENSE).
