# Verification record

Executed on Ubuntu 24.04 (WSL), GCC 13.3.0, using the repository Makefile.

| Requirement | Verification |
| --- | --- |
| CRC check value 0x29b1 for ASCII 123456789 | Independent known-answer test |
| Defined little-endian layout and COBS encoding | Exact golden wire bytes (CRC independently cross-checked with Python binascii.crc_hqx) |
| Payload sizes 0 through 128 | 10,000 deterministic randomized round trips |
| Overlength, corrupted and malformed frames | All 96 single-bit flips of golden encoded bytes, lost delimiter, invalid COBS and next-frame recovery |
| Bounded memory under arbitrary input | 1,000,000 deterministic random input bytes with AddressSanitizer and UndefinedBehaviorSanitizer |

The test executable reports:

```text
PASS: CRC/wire vectors, 96 single-bit corruptions, delimiter loss, 10000 round trips, 1000000 noise bytes, recovery
```

Reproduce with `make test && make sanitize`. This record describes host execution, without MCU timing or electrical measurements.
