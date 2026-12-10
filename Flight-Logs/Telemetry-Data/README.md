# Telemetry Data

This folder is intended for raw telemetry captures and analysis.

## Fields confirmed in the supplied firmware

| Field | Meaning | Data type in code |
|---|---|---|
| `rssi` | Received Signal Strength Indicator | `int16_t` |
| `snr` | Signal-to-Noise Ratio | `int8_t` |
| `voltage` | Battery voltage value | `uint16_t` |
| `counter` | Packet counter | `uint32_t` |

The exact voltage unit and scaling must be confirmed from the receiver firmware before interpreting the raw value.

## Suggested file naming

Use names such as:

`YYYY-MM-DD_Ground-Test_LoRa-Range.csv`

Keep original raw captures separate from processed charts or summaries.
