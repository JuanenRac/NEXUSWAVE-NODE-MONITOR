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
