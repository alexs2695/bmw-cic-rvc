# BMW CIC rear-view camera

Use [the roadmap](docs/roadmap.md) and its linked GitHub issues for the current priorities. Keep 1019C ahead of new ports. Use [the porting checklist](docs/porting.md) for a new target.

- Identify the exact HmiMain build, vehicle and test environment for every compatibility claim. Keep the emulator, bench and vehicle results distinct.
- For changes to the installer or recovery path, run the disposable USB tests and document rollback evidence. For changes to rendering, check the geometry, raster and guest tests. Record which checks require hardware.
- When a user-visible capability changes, update both READMEs and the relevant guides. Check the milestone, issue links and supported combinations against the observed result.
- Keep backups, firmware, raw logs, coding files and generated packages outside Git. Review screenshots for private data and record sources and licences for added materials.
- Follow the [contribution guide](CONTRIBUTING.md) and [PR template](.github/pull_request_template.md). For a candidate, record its commit and package hashes. Track hardware qualification separately from publication.
