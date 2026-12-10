# Initial System Configuration

This record summarizes configuration details visible in the transmitter code provided for the project.

## Radio configuration

| Parameter | Configured value |
|---|---|
| Module | LoRa-02 (as identified for the project) |
| Frequency | 433 MHz |
| Transmit power | 20 dBm (100 mW) |
| Spreading factor | SF7 |
| Signal bandwidth | 500 kHz |
| Coding rate | 4/5 |
| CRC | Enabled |
| Interface | SPI |

## Packet and encryption details

- Encryption algorithm: AES-128.
- The control and telemetry structures in the supplied code are each 16 bytes.
- The code encrypts/decrypts one 16-byte AES block.
- The packet counter is included in both structures.

## Notes

This file describes settings visible in the supplied transmitter code. Confirm that the receiver firmware uses matching radio settings and the same encryption key. No measured range, current consumption, or link-quality results are recorded here.
