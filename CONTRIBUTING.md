# Help more BMW CIC variants work

**English** · [Deutsch](CONTRIBUTING.de.md) · [Roadmap](docs/roadmap.md) · [Report a variant](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml)

The first priority is the E91 with B1009-500-1019C Build 91. You can report another build now. A useful first contribution is a clear description of what your CIC already does.

## Report your setup

1. Search the [issues](https://github.com/alexs2695/bmw-cic-rvc/issues?q=is%3Aissue) for the full HmiMain string. Add new observations to an existing report if the vehicle and build match.
2. Use the [variant form](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=compatibility.yml) for a new combination, even if the HmiMain version is unknown. Use the [problem form](https://github.com/alexs2695/bmw-cic-rvc/issues/new?template=problem.yml) for a reproducible failure.
3. Copy only the relevant values from an existing version report or diagnostic log. Include the environment for each observation. If a function is untested, mark it as such.

A report can look like this. The example uses simulated data.

```text
Vehicle: E91, 2010, Europe
CIC: B1009-500-1019C Build 91, revision 41787
PDC: 4 front, 4 rear, PDC button
Camera: CVBS test image, simulated
Environment: QEMU, lab 0.4
Observed: reverse opens the camera view, rear PDC returns on video loss
Pending: physical camera, steering calibration and USB installation
```

Keep full backups, VINs, keys, firmware, raw logs, coding files and photos with identifiers private. Redact examples before posting. Send security concerns privately to the maintainer.

## Help with testing

Run the [host tests](README.md#first-test-without-a-car) with synthetic data or the [simulator](docs/e91/lab.md) using your own local CIC files. Report the exact commit, the expected result and the observed result. A bench report should include backup verification, behaviour on signal loss and recovery after removal. Refer to the [USB guide](docs/e91/usb.md) for the supported test procedure.

## Contribute code

1. Pick a [ready issue](https://github.com/alexs2695/bmw-cic-rvc/issues?q=is%3Aissue+is%3Aopen+label%3Astatus%2Fready) or agree on the scope in an existing issue. Work on a branch in an authorised checkout. Link the issue in the pull request.
2. For new hardware, follow the [porting checklist](docs/porting.md). Keep build checks explicit. Test unknown firmware, missing inputs and failure recovery using disposable fixtures.
3. Run the tests relevant to your changes. The [vehicle build guide](vehicle/README.md) in German covers the USB tests and the two guest runs. Include the commands, observed results and missing hardware checks in the pull request.
4. Update both READMEs when support changes. Link the corresponding guide, milestone and issue. Check screenshots for private data and document the source and licence of any new material.

The project uses [GPL-3.0](LICENSE). The compatibility workflow draws on the build-specific reports in [BMW CIC Android Auto](https://github.com/josemalm32/bmw-cic-androidauto#adding-support-for-your-car) and the [opendbc car porting checklist](https://github.com/commaai/opendbc/blob/master/docs/CAR_PORTING_CHECKLIST.md).
