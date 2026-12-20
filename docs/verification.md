# Verification record

Executed on Ubuntu 24.04 (WSL), GCC 13.3.0, using the repository Makefile.

| Requirement | Verification |
| --- | --- |
| CRC check value 0x29b1 for ASCII 123456789 | Independent known-answer test |
| Defined little-endian layout and COBS encoding | Three exact golden wire vectors (independent Python binascii.crc_hqx and zero-split COBS encoder) |
| Version and declared payload length | CRC-valid malformed independent vectors rejected without modifying last valid output |
| Payload sizes 0 through 128 | 10,000 deterministic randomized round trips |
| Overlength, corrupted and malformed frames | All 96 single-bit flips of golden encoded bytes, lost delimiter, invalid COBS and next-frame recovery |
| Bounded memory under arbitrary input | 1,000,000 deterministic random input bytes with AddressSanitizer and UndefinedBehaviorSanitizer |
| Independent implementation comparison | 10,000 Python-generated COBS/CRC frames, 5 malformed CRC-valid packet variants |

The test executable reports:

```text
PASS: independent valid/malformed wire vectors, 96 single-bit corruptions, delimiter loss, 10000 round trips, 1000000 noise bytes, recovery
```

Reproduce with `make test && make sanitize && make oracle` (Linux host with Python 3.9+ for the reference oracle). This record describes host execution, without MCU timing or electrical measurements.
