# Running the E91 simulator

The macOS setup uses Python with Pillow, a local SH-4 emulator and your own CIC data. The simulated parking bay is the default video source. The optional 15-second MacBook camera preview requires FFmpeg.

## Setup

1. Place this checkout beside a configured [BMW CIC Emulator](https://github.com/isaacrivas10/bmw-cic-emulator) directory named `bmw-cic-emulator`. You need its Python environment, the QEMU build with host video support and the E91 profile.
2. Place your own `unit-e91.json` and its input files, including HmiMain and libraries, under `~/Library/Application Support/BMW CIC Emulator/E91-K10185A`. The launcher verifies the Build 91 HmiMain SHA-256 digest.
3. For the build, start the local Lima VM `bmw-cic` with the SH-4 container image `bmw-cic-sh4-sdk:qnx632`. The build expects QNX SDK 6.3.2 at `~/Library/Caches/bmw-cic-emulator/build/repo/third_party/downloads/qnx632-sdk`. Run these commands from the project root.

```sh
/bin/zsh -f lab/build.sh
EMU="$PWD/../bmw-cic-emulator"
export CIC_VAR="$HOME/Library/Application Support/BMW CIC Emulator"
export CIC_QEMU="$EMU/var/qemu/build/qemu-system-sh4"
export PYTHONPATH="$EMU/emulator:$HOME/Library/Caches/bmw-cic-emulator/park-render"
"$EMU/.venv/bin/python" -u lab/park.py
```

The launcher creates a temporary `e91park` unit. Type `demo` in the terminal and press Enter. The guide lines should turn while the PDC distances on the right stay fixed. Type `ende` to exit.

| Terminal command | Result |
|---|---|
| `p`, `r`, `aus` | Front PDC, reverse camera, return to the main menu |
| `links`, `mitte`, `rechts` | Steering wheel at −360°, 0° or +360° |
| `winkel -270` | Set an integer angle from −540° to +540°. Positive values turn right. |
| `keinwinkel` | Invalidate the angle. The lines disappear. |
| `bildaus`, `bildan` | Stop the video to show [rear PDC](fallback.png), then resume with a simulated gear change. |
| `nah`, `normal` | Change the simulated sensor distances and restore them. |
| `kamera` | Preview the built-in MacBook camera. Enter stops the preview. |

In the QEMU window, Q and E rotate the iDrive controller. Enter selects the highlighted function. Select the camera button to toggle the camera view.

## Verification

Run `"$EMU/.venv/bin/python" -u lab/park.py --test` in the same environment. The separate test unit compares colours and positions at five angles and checks PDC fallback, recovery and iDrive switching. Expect `0 Resets`. Screenshots are saved under `runs/run` in `CIC_VAR`.

The [plugin](../../src/plugin.cpp) calculates 25 points per side from a simulated angle. The guest [renderer](../../lab/video.c) draws on QNX layer GF1 over the host picture. The [geometry](../../src/trajectory.h) uses an approximate steering ratio and lens model. The lines disappear after 1.8 seconds without a valid angle. A stopped frame counter triggers a return to PDC. A frozen picture with a running counter can evade this check.
