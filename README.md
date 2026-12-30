# BMW CIC Rear-View Camera

**English** · [Deutsch](README.de.md)

Connect a rear-view camera directly to the BMW CIC and see live video alongside factory PDC in the original parking menu. We are developing a native plugin that works without an additional RVC module.

[Installation](#installation-in-your-bmw) · [Compatibility](#compatibility) · [Contribute](#contribute) · [Roadmap](docs/roadmap.md) · [Simulator](docs/e91/lab.md)

> **Current status** · The 0.5 test build for 1019C runs in the emulator. The first E91 hardware test is pending. The dynamic guides shown here are part of the simulation.

![BMW CIC in the E91 emulator with dynamic guides and front and rear PDC](docs/e91/reverse.png)

*Simulated steering wheel angle of +360°. The CIC draws the guides under QNX. The BMW PDC display on the right shows four sensors per bumper.*

<details>
<summary>Straight ahead and rear PDC after video loss</summary>

![Simulated reversing view with the wheel centred](docs/e91/straight.png)

![Large rear PDC view after simulated video loss](docs/e91/fallback.png)

</details>

## Compatibility

**Check the HmiMain build.** Look for the full identifier in an existing diagnostic report. With your own `FS0.IMG`, you can also [check for 1019C locally](docs/install.md#1-identify-your-cic). Model year and navigation map version alone cannot identify the build.

| CIC software | Current evidence | Start here |
|---|---|---|
| **B1009-500-1019C · Build 91** | E91 emulator with PDC and guides. Vehicle build 0.5 tested with diagnostics and camera requests. | [Check 1019C](docs/install.md) |
| **B1107-501-1121A** | The upstream E60 project showed a composite test signal in one car. | [Upstream notes](docs/e91/upstream.md) |
| **1123L and other builds** | Each build needs separate verification. | [Report your CIC](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml) |
| **Unknown build** | A report with the vehicle series and equipment helps identify the target. | [Collect the details](CONTRIBUTING.md) |

## Installation in your BMW

The E91 1019C bench workflow uses four locally built USB packages. **A vehicle release is still pending.** These steps describe test build 0.5. For other builds, [report your CIC](#contribute).

1. **Check the CIC and camera.** Match HmiMain to the 1019C profile. Confirm the camera outputs CVBS and check for a free FBAS input and working factory PDC. [Compatibility and wiring](docs/install.md)
2. **Prepare the packages.** Use the matched set in `vehicle/out/media` or generate it with the [vehicle build](vehicle/README.md) in German. Verify `SHA256SUMS.txt`. Extract one archive per empty FAT32 drive to its root.
3. **Back up first.** Run package 01 on a bench with stable power and a working recovery method. Check for `DONE backup` in `RESULT.TXT` and verify `SAVE/B0001` on your Mac. [Check the backup](docs/e91/usb.md)
4. **Test installation and diagnostics.** Package 02 verifies a fresh backup before writing. Restart normally after `DONE install`. With stock coding the original PDC stays active. Export the readings using package 03 before shutdown. [Procedure and checks](docs/e91/usb.md)
5. **Test removal.** If you separately enabled the L6 parking menu, restore the original coding first. Use package 04 from the matching set. Check PDC and warning tones after the restart. [Removal](docs/e91/usb.md#removal)

**For the first test** · Camera activation requires separately verified coding. Hardware validation for 1019C is pending. A CIC that cannot boot may require an external programmer for recovery.

## Contribute

**You can help without writing code.** Start with a report about your CIC. Use an existing diagnostic report and enter only these details.

- Vehicle series, model year and market, for example E91 · 2010 · Europe.
- Full HmiMain identifier, build and revision where available.
- Front and rear PDC, PDC button, camera connection and installed plugins.
- What you observed and whether you have a bench setup.

[Report a CIC variant](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml) · [Report a problem](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=problem.yml) · [Contribution guide](CONTRIBUTING.md)

Keep VINs, firmware, flash images, coding files and raw logs private. The form accepts unknown builds. The [roadmap](docs/roadmap.md) explains the order of work.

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
