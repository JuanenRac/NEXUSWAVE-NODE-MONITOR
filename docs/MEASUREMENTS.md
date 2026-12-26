# Measurements

Every value states whether it was measured, calculated or estimated. No instrument comparison has been done.

## Alarm thresholds

The limits that turn a reading into a status live in `config/thresholds.conf`, not in the code. The file has no hidden defaults: every key must be present, an unknown or repeated key is refused, and each band must be ordered `alarm_low <= warn_low <= warn_high <= alarm_high`.

| Measurement | Key prefix | Unit |
|---|---|---|
| Audio level | `level_dbfs` | dB relative to full scale (the low side catches silence) |
| Stereo pilot injection | `pilot_percent` | percent of total deviation |
| RDS injection | `rds_percent` | percent of total deviation |

Rules:

- Between `warn_low` and `warn_high` the status is ok. Between a warning limit and an alarm limit it is a warning. Beyond an alarm limit it is an alarm. A limit value itself belongs to the milder status.
- An estimated reading is never trusted enough to raise an alarm on its own: it is capped at a warning. Measured and calculated readings can alarm.
- A reading that is not a number is unknown.

## Chain status

`ChainStatus` holds the status of the level, the pilot and the RDS and the worst of the three. The order from best to worst is ok, warning, unknown, alarm: a missing reading is unknown, never ok, and it hides a warning but not an alarm.

The shipped values are starting numbers for the simulation. None of them has been compared with an instrument or a real station.

## Frequency deviation and silence

`config/broadcast.conf` has, with the same strictness, the peak deviation above which the status is a warning (`deviation_khz.warn_high`) or an alarm (`deviation_khz.alarm_high`), and `silence.threshold_dbfs` with `silence.after_s`: a level that stays under the threshold for that long is silence. A missing level is unknown, not silence, and starts the wait again. `core/broadcast.hpp` also keeps the count, minimum, maximum and mean of a measurement over a period.

## MPX analyser and RDS decoder

`core/mpx_analyzer.hpp` takes the samples of an MPX composite (128 to 768 kHz; 1.0 stands for 75 kHz of deviation) and gives one report per window. It only reads a signal; nothing is transmitted.

| Value | How it is obtained |
|---|---|
| `deviation_khz` | Highest excursion from the mean of the window |
| `pilot_percent` | Mean amplitude at 19 kHz |
| `rds_percent` | Highest amplitude of the 57 kHz subcarrier |
| `level_dbfs`, `left_dbfs`, `right_dbfs` | RMS of the recovered channels, 0 dBFS being a full-scale sine; no de-emphasis. `level_dbfs` is the louder channel, or the mono sum without a pilot |
| `pilot_hz` | Frequency of the pilot the oscillator is locked to |

All of them are `calculated` readings. A value that cannot be obtained is left out: an empty window, more than 1 % of unusable samples, or left, right and pilot frequency without a locked pilot (2 % of the deviation or more).

`core/rds_decoder.hpp` follows the pilot: it demodulates the 57 kHz subcarrier (in phase or in quadrature), finds the bits and the blocks and keeps PI, PTY, TP, TA, music/speech, the programme name, RadioText, clock time, alternative FM frequencies (group 0A), programme type name (10A) and extended country and language codes (1A) of the station on air, with counters of good and bad blocks and of lost synchronisation. A block with a wrong check word is dropped, without error correction. The two methods of the alternative frequencies are not told apart, so a list by method B also holds the tuned frequency. The other group types are not decoded. A station without pilot gives no RDS.

The filters and the check words come from a copy of NEXUSWAVE-AUDIO-DSP in `core/dsp/` (`audio_dsp.lock`, `tools/sync_audio_dsp.py`; edit them there, never here). The host tests feed the analyser with the composite generator of that library, so they show that the two agree, not that either is right on a real signal. No instrument, receiver or broadcast has been compared.

The host build makes `mpx_monitor`, which prints a telemetry message per second on the standard output and the statuses and the RDS on the standard error, from a simulated signal or from a file of raw 32-bit floats (for example the output of `render_mpx` of NEXUSWAVE-AUDIO-DSP):

```
build/tests/mpx_monitor --simulate deviation --seconds 30
build/tests/mpx_monitor --file composite.f32 --rate 192000
```

When it ends it adds `summary` lines to the standard error: the number of values, minimum, mean and maximum of each measurement, and the seconds of the run and of silence. `--file -` reads the standard input, `--every N` prints one second of every N, and `--simulated` marks the readings as computed by a program and not taken from a transmitter (node `mpx-monitor-sim`, `SIMULATED` on the status lines). The chain of NEXUSWAVE-NODE-IP-MPX (`docs/CHAIN.md` there) pipes its composite in this way.

## Telemetry and the simulated node

The node reports with an `audio.mpx.status` message whose payload is telemetry (`node_id` and `metrics`: `level_dbfs`, `deviation_khz`, `pilot_percent`, `rds_percent`); what cannot be measured is left out. Alarms are raised from these messages by NEXUSWAVE-MONITORING.

The host build makes `monitor_sim [normal|silence|deviation|pilot] [seconds] [start_ms] [--live]`, which prints such messages, one per line, with made up values and the fault in the middle third:

```
build/tests/monitor_sim silence 90 0 --live | python -m nexuswave_monitoring serve --dry-run
```

The firmware does not send these messages yet and does not run the analyser: there is no converter or demodulator chosen.

## Simulated readings on the chip

The analyser has no input, so the chip measures nothing. To try the web panel, the alarms and the MQTT messages, `sim normal` on the serial port switches on made-up readings; `silence`, `deviation` and `pilot` put one of them out of its limits, `sim off` or a restart ends it. They are judged by `config/thresholds.conf` and `config/broadcast.conf`, built into the image. Everything that leaves the node is marked: the panel shows a warning, the telemetry carries `simulated`, the alarm codes begin with `sim_` and their message with `Simulated:`.
