# Changelog

## [Unreleased]

- Project manifest: maturity `functional`, shown by the README files and the banner. Tried with automated tests and simulation, not on real hardware.
- RDS decoder: the alternative FM frequencies that the station announces are read and printed by `mpx_monitor`.
- RDS decoder: the programme type name and the extended country and language codes are read too, and forgotten when another station comes on.
- `mpx_monitor` ends a run with a summary: minimum, mean and maximum of each measurement and the seconds of silence, over every second and not only the printed ones.
- Shared project tool: `ctest` runs with `--no-tests=error`, so a test build that registers no test fails instead of passing.
- The changelog is no longer merged with `merge=union`, which left entries repeated or in the wrong section.
- Common base copied from NEXUSWAVE-FIRMWARE: with `update_github` on, a button of the web panel looks for a newer release on GitHub at once and says how it went, in eight languages. Host tests only.
- No update and no roll back starts while the node says that a restart would cut something.
- Web panel of the node: every password field has a button that shows what is typed and hides it again.

- Common base copied from NEXUSWAVE-FIRMWARE: a warning is switched from the web panel only after a confirmation, and the settings for when a transmitter node takes the server as gone.
- DSP library copied from NEXUSWAVE-AUDIO-DSP 0.0.5: the RDS engine takes the settings keys of traffic messages (`tmc*`) and emergency warnings (`ews*`), off by default, and the rest of its changes. Checked with tests on a PC only; no receiver has been tried.

## [0.0.6] - Node settings grouped by area

- Common base copied from NEXUSWAVE-FIRMWARE: the settings of the web panel are grouped by area (the audio on the network among them) with names in eight languages, and everything that is on or off is chosen from a list. Tried on a PC, not on a board.

## [0.0.5] - Node monitor routes and tests

- `mpx_monitor` refuses a number argument that is not a whole number; `--seconds 30s` or `x` used to run nothing and report success.
- More tests: the command line of `mpx_monitor` with unusable arguments, files and cut input, and the RDS decoder with groups of any content.
- The simulation can be switched on and off from the web panel by the signed-in administrator, not only from the serial port; off at every start and marked as simulated. `set panel_sim 0` closes it. Tried on a PC, not on a board.
- README (eight languages): the sections on what the repository does today and the number of automated tests are up to date.
- CI: a push starts the workflows only on `main`, so a pull request is no longer checked twice.
- SIMULATED readings on the chip (audio level, peak deviation, pilot and RDS injection, silence), off at every start and switched on from the serial port with `sim normal`, `silence`, `deviation` or `pilot`, judged by the limits of `config/`; a reading out of them raises an alarm over MQTT. Shown in the web panel, marked as simulated, and published as `audio.mpx.status` when a period is set. The analyser still has no input. Host tests; not run on a board.
- Common base copied from NEXUSWAVE-FIRMWARE: the web panel has a section with the readings and a new look in white, silver and blue.
- README (eight languages): the number of automated tests is the one the CI of main runs.

## [0.0.4] - Node monitor routes and tests

- `mpx_monitor` says the RDS decoded from the composite (PI, name, RadioText and clock time) with each printed second, not only at the end of the input, so a monitor that runs as a service shows it.
- `mpx_monitor` reads the composite from the standard input (`--file -`), can print one second of every N (`--every`) and, with `--simulated`, marks its readings as computed by a program (node `mpx-monitor-sim`, `SIMULATED` on the status lines). Used by the chain of NEXUSWAVE-NODE-IP-MPX.
- Common base copied from NEXUSWAVE-FIRMWARE: the MQTT link can publish the readings of a node, off by default (`mqtt readings <ms>` on the serial port). This node measures nothing on the chip yet, so it publishes no reading.
- Common base copied from NEXUSWAVE-FIRMWARE: a package sent to the node arrives through the web panel (HTTPS, signed in) and the plain HTTP port 80 is gone; the address of the broker (`mqtt_uri`) is changed on the serial port only.
- Common base copied from NEXUSWAVE-FIRMWARE: a web panel over HTTPS, off by default, with a password set on the serial port and no factory password (status, settings, pin map, restart, eight languages), and the pin map of the board with every pin marked as not confirmed. Compiled, not run on a board.
- MQTT link of the common base (copied from NEXUSWAVE-FIRMWARE): capabilities, heartbeat and health reports, and orders checked (topic, envelope, destination, time limit), carried out once and answered with `ack`, `nack`, `done` or `failed`. TLS and an account are required unless `mqtt plaintext 1` or `mqtt anonymous 1` (serial port). New setting `ntp_server`, empty by default. The ESP32 client has not run on a board.
- The node takes `identify` and `restart`; its health report says that the MPX analyser has no input on the chip, and it sends no measurement.
- CodeQL workflow: newer pinned version of the CodeQL action.
- README (eight languages) and architecture figure: the MPX analyser, the RDS decoder and the PC program that runs them, tried on simulated signals only.
- Common base of the nodes, copied from NEXUSWAVE-FIRMWARE: a node can add its own commands to the serial console.
- The project manifest and the texts of the README files (eight languages) describe what the repository does today in place of calling it a skeleton.

### Changed

- Project manifest: `evidence` is now `simulator`, from the `monitor_sim` and `mpx_monitor --simulate` tests of `tests/CMakeLists.txt` (`ctest`). The maturity does not change; nothing has run on hardware.

## [0.0.3] - Node monitor routes and tests

- README in eight languages brought up to date with what is on `main`, generated from NEXUSWAVE-DOCS.

- README (eight languages): describe the limits, statistics, telemetry message and simulated node; the firmware sends none of it. The repository structure figure is up to date.
### Added

- MPX analyser (`core/mpx_analyzer.hpp`): deviation, stereo pilot level and frequency, RDS level and left and right audio levels calculated from the samples of a composite; what cannot be obtained is left out.
- RDS decoder (`core/rds_decoder.hpp`): block synchronisation and PI, PTY, TP, TA, programme name, RadioText and clock time, with block error counters; damaged blocks are dropped, not corrected.
- `mpx_monitor`, a PC program that runs the analyser on a simulated signal or on a file of samples and prints the telemetry messages and statuses. Tried only on simulated signals; the firmware does not run it and no received signal has been measured.
- A locked copy of the NEXUSWAVE-AUDIO-DSP headers in `core/dsp/` (`audio_dsp.lock`, `tools/sync_audio_dsp.py`).
- Frequency deviation limits and silence detection (`config/broadcast.conf`), statistics of a period, the `audio.mpx.status` telemetry message and a simulated node that prints it (`monitor_sim`). Host code only; the firmware does not send it.
- The common base of the nodes, copied from NEXUSWAVE-FIRMWARE: settings that are kept, identity and status, signed updates by direct package or from GitHub (both off by default) and rollback, with tests on a simulated node (`docs/NODE_BASICS.md`). Nothing has been tried on hardware.
- Build workflow that packs the ESP32-P4 images unsigned, one per chip revision family (not run on a board).
- Waveshare ESP32-P4-ETH: Ethernet through its IP101 PHY with DHCP or a fixed address, settings changed on the serial port, a self-test that needs the PHY to answer, and the two ways of updating wired in (both off by default). Steps to write the board in `docs/FLASHING.md`. Not tried on the board.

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
