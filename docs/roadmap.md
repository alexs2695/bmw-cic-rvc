# BMW CIC rear-view camera roadmap

**English** · [Deutsch](roadmap.de.md) · [Milestones](https://github.com/alexs2695/bmw-cic-rvc/milestones) · [Open issues](https://github.com/alexs2695/bmw-cic-rvc/issues) · [Installation](install.md)

**B1009-500-1019C Build 91 on the E91 comes first.** Start with [#1](https://github.com/alexs2695/bmw-cic-rvc/issues/1) to verify the backup and recovery path on the bench. In parallel, [#4](https://github.com/alexs2695/bmw-cic-rvc/issues/4) checks the fitted camera signal and input. Collect the samples for #3 during the installation in #2, before removing the plugin.

The [0.6.0-rc.2 test release](https://github.com/alexs2695/bmw-cic-rvc/releases/tag/v0.6.0-rc.2) includes two USB packages with German and English iDrive menus for backup, installation, camera coding, diagnostics and removal. The [simulator](e91/lab.md) shows the moving guides. The vehicle test and rollback on the physical CIC are pending. [Test evidence](../vehicle/TESTS.md)

## Milestones and sequence

| Target | Expected result | Issues in order |
|---|---|---|
| [0.6 · 1019C](https://github.com/alexs2695/bmw-cic-rvc/milestone/1) | Verified backup, diagnostics with stock PDC and removal on the E91 bench. | [#18](https://github.com/alexs2695/bmw-cic-rvc/issues/18) iDrive menu · [#17](https://github.com/alexs2695/bmw-cic-rvc/issues/17) USB package · [#1](https://github.com/alexs2695/bmw-cic-rvc/issues/1) Backup · [#2](https://github.com/alexs2695/bmw-cic-rvc/issues/2) Install and remove · [#3](https://github.com/alexs2695/bmw-cic-rvc/issues/3) Signals · [#4](https://github.com/alexs2695/bmw-cic-rvc/issues/4) Camera input |
| [0.7 · 1019C](https://github.com/alexs2695/bmw-cic-rvc/milestone/2) | Live FBAS next to PDC and rear PDC fallback on signal loss. | [#5](https://github.com/alexs2695/bmw-cic-rvc/issues/5) Live video · [#6](https://github.com/alexs2695/bmw-cic-rvc/issues/6) Signal loss · [#7](https://github.com/alexs2695/bmw-cic-rvc/issues/7) Acceptance |
| [0.8 · 1019C](https://github.com/alexs2695/bmw-cic-rvc/milestone/3) | Calibrated guides on hardware and a complete test with one matched USB package. | [#8](https://github.com/alexs2695/bmw-cic-rvc/issues/8) Steering · [#9](https://github.com/alexs2695/bmw-cic-rvc/issues/9) Graphics · [#10](https://github.com/alexs2695/bmw-cic-rvc/issues/10) Calibration · [#11](https://github.com/alexs2695/bmw-cic-rvc/issues/11) Guides · [#12](https://github.com/alexs2695/bmw-cic-rvc/issues/12) Full test |
| [0.9 · Other builds](https://github.com/alexs2695/bmw-cic-rvc/milestone/4) | Separate checks for each build. Start with 1123L, then compare 1121A and rank further candidates. | [#13](https://github.com/alexs2695/bmw-cic-rvc/issues/13) Test criteria · [#14](https://github.com/alexs2695/bmw-cic-rvc/issues/14) 1123L · [#15](https://github.com/alexs2695/bmw-cic-rvc/issues/15) 1121A · [#16](https://github.com/alexs2695/bmw-cic-rvc/issues/16) Next builds |

## Acceptance criteria

**Backup and diagnostics.** The tools compare a flash copy and save the coding blocks. The E91 emulator exercises the menu with iDrive input. On the bench, verify USB startup, controller operation, return to the BMW menu, the second read and removal. Acceptance requires a checked backup and working stock PDC after restart. [USB workflow](e91/usb.md)

**Live video.** HmiMain currently requests the camera window with simulated vehicle signals. Check the real FBAS input and loss of sync on the bench. The picture should appear in reverse and rear PDC should take over when the signal fails. [Video acceptance](https://github.com/alexs2695/bmw-cic-rvc/issues/7)

**Guides.** The emulator uses estimated camera parameters and a test angle. Measure the actual inputs, camera position and available display layer. The guides should match measured ground marks and disappear on invalid input. [Complete test](https://github.com/alexs2695/bmw-cic-rvc/issues/12)

**Additional builds.** Contributors can report their CIC now. The 1123L Build 32 pilot starts after 1019C acceptance. Use 1121A to compare with the original E60 project. The next candidates depend on available test units and reproducible results. [Report a variant](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

## Evidence for each build

Record the commit, HmiMain build, vehicle, test environment and the checksum for the USB archive. For each feature distinguish host tests, emulation, bench tests and vehicle observations. Results apply to the tested combination. Update both READMEs and the relevant guides when a target passes.

[Contribute](../CONTRIBUTING.md) · [Technical checklist](porting.md)
