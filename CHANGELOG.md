# Changelog

## [Unreleased]

### Added

- The common base of the nodes, copied from NEXUSWAVE-FIRMWARE: settings that are kept, identity and status, signed updates by direct package or from GitHub (both off by default) and rollback, with tests on a simulated node (`docs/NODE_BASICS.md`). Nothing has been tried on hardware.
- Build workflow that packs the ESP32-P4 image unsigned (candidate chip; no network is brought up and it has not run on a board).

## [0.0.2] - First release

- README (eight languages): states the alarm thresholds and the status built from given readings, and that no signal is measured. The repository structure figure lists the folders the repository has now.
- Alarm thresholds for the audio level, the stereo pilot and the RDS injection (warning and alarm limits on both sides) are read from `config/thresholds.conf`; the parser refuses missing, unknown, repeated, non-numeric and disordered values.
- A chain status built from the three measurements: each one is ok, warning, unknown or alarm, and the overall status is the worst of them; a missing reading is unknown and an estimated reading can only raise a warning.
- Host tests for the bands and their limits, the origin and not-a-number rules, the chain status, the parser and the shipped file.
- Host tests of the limit values and the failure paths of the thresholds: degenerate and infinite bands, not-a-number and infinite readings, the order of the statuses, every missing or malformed key, bad number spellings, Windows line endings, the order check of each band and the untouched output after a failed parse.
- The project manifest states its level of evidence (`evidence`: `none`, nothing has been shown to work on a bench or in use) and whether the repository depends on hardware (`hardware_bound`: `true`).

### Changed

- The banner has the same composition as in the sister ecosystem: the emblem on the left, the name, the group and the technologies.
- The name and e-mail of the author are now in the file headers and in an author section of the README in the eight languages.
- The shared validator requires `evidence` and `hardware_bound` in the project manifest.
- The workflows use the newer pinned versions of the actions they call.

## [0.0.1]

- Repository skeleton: manifest, documentation in eight languages, shared checks and CI.
- Audio, MPX and RDS monitor and analyser node: first minimal structure with its tests.
