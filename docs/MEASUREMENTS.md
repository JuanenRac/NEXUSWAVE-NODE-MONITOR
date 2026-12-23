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

## Telemetry and the simulated node

The node reports with an `audio.mpx.status` message whose payload is telemetry (`node_id` and `metrics`: `level_dbfs`, `deviation_khz`, `pilot_percent`, `rds_percent`); what cannot be measured is left out. Alarms are raised from these messages by NEXUSWAVE-MONITORING.

The host build makes `monitor_sim [normal|silence|deviation|pilot] [seconds] [start_ms] [--live]`, which prints such messages, one per line, with made up values and the fault in the middle third:

```
build/tests/monitor_sim silence 90 0 --live | python -m nexuswave_monitoring serve --dry-run
```

The firmware does not send these messages yet: there is no converter or demodulator chosen.
