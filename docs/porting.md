# Adding a CIC variant

A vehicle series can have several CIC software versions. Track the vehicle and its HmiMain build together. For each new target, record the test environment and the evidence for each feature.

1. **Identify the target.** Record the model series, HmiMain version and build, PDC layout and available composite input. Check the firmware against a local, privately held copy. The [E60](../src/hmimain.h) and [1019C](../src/hmimain_1019c.h) mappings are separate.
2. **Verify the service layout.** Validate function signatures, object types and all required properties. A mismatched build must leave the plugin inactive. Check stock PDC with the menu disabled before testing the camera path.
3. **Record input behaviour.** Confirm reverse, PDC button, sensor order and invalid values. Compare actual steering readings with known positions. Keep the [simulation format](../src/lab_frame.h) confined to the laboratory.
4. **Test video on the bench.** Verify image routing, orientation, iDrive switching and return to PDC on loss of sync. Test cold start, sleep and recovery with a known FBAS source.
5. **Validate the overlay.** Check layer ownership, camera projection and steering calibration. Confirm that invalid or stale data hides the guides and that PDC remains visible.
6. **Exercise recovery.** Verify the backup and rollback of the exact build, repeat both operations, and test a foreign plugin folder. Record the original coding and confirm stock PDC after removal.

Update both READMEs when a variant changes status. Report emulator results and physical tests separately. Keep firmware, raw measurements, customer data and generated USB media outside Git.
