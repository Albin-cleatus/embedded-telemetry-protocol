# Embedded telemetry framing

[![C11 protocol verification](https://github.com/Albin-cleatus/embedded-telemetry-protocol/actions/workflows/ci.yml/badge.svg)](https://github.com/Albin-cleatus/embedded-telemetry-protocol/actions/workflows/ci.yml)

A portable C11 binary transport for microcontroller-to-host telemetry over a byte stream such as UART. The library uses a fixed memory budget, CRC-16 error detection and delimiter-based framing with Consistent Overhead Byte Stuffing (COBS). There are no heap allocations, platform drivers or hidden global parser state.

## Protocol

All multi-byte values are little-endian. The raw body is transformed by COBS and a zero delimiter is appended.

| Field | Bytes | Meaning |
| --- | ---: | --- |
| Version | 1 | Always 1 |
| Type | 1 | Application-defined message type |
| Sequence | 2 | Caller-managed counter (wraps at 65535) |
| Length | 2 | Payload length, 0–128 |
| Payload | 0–128 | Opaque application data |
| CRC | 2 | CRC-16/CCITT-FALSE of preceding fields (poly 0x1021, initial 0xffff, no reflection or final XOR) |

Wire length is exactly 10 + payload length bytes, maximum 138. At 115200 baud with 8N1, a maximum-size packet occupies approximately 12 ms of line time. A zero in a payload cannot terminate a frame. Sequence policy, acknowledgements, authentication and retransmission are left to the application.

## Integration

1. Compile `src/telemetry.c` and include `include/telemetry.h`.
2. Initialize one `telemetry_parser` per stream.
3. Call `telemetry_encode` with a frame, a separate output buffer and its capacity. Transmit the returned number of bytes if nonzero.
4. Feed bytes into `telemetry_feed` from a single consumer (e.g. a task draining an ISR-owned UART ring). Use output only on `TELEMETRY_FRAME`; rejected input leaves it intact.

The parser bounds every copy. An overlong packet is discarded through the next zero delimiter. A truncated or malformed packet is rejected at its delimiter; a following intact packet is independently decoded. CRC detects accidental corruption and is not a security primitive. The API requires valid parser/output pointers and a valid input buffer for nonzero CRC lengths.

## Reproduce

```sh
make test
make sanitize
make oracle
make capture-test
```

The deterministic test bench exercises the published CRC check value, exact wire bytes, every payload length, randomized data, all 96 single-bit flips of the golden encoded frame body, lost delimiters, invalid lengths, overflow recovery and one million arbitrary input bytes. CI compiles with strict diagnostics, AddressSanitizer and UndefinedBehaviorSanitizer. The Linux-host oracle independently generates 10,000 reference frames with Python's CRC and a zero-split COBS encoder, then compares exact bytes and verifies five CRC-valid malformed headers, output preservation and recovery.

## Inspect binary UART captures

Build the host-side C11 decoder and supply the raw bytes saved by a serial capture tool:

```sh
make build/decode_capture
./build/decode_capture capture.bin > frames.csv
```

The CSV contains `type,sequence,length,payload_hex` for every verified frame. Hexadecimal payloads preserve arbitrary binary bytes. The decoder reports accepted and rejected counts on standard error, resumes at delimiters after malformed frames, and reports a truncated final frame. Exit status is 0 for a clean capture, 1 for usage or I/O failure, and 2 for a capture containing rejected frames. Verified rows remain available when the capture contains corruption. The example reads a file rather than opening a UART, so no serial driver or board is required.

## Basys 3 UART stimulus peer

The Digilent Basys 3 (Artix-7 XC7A35T-1CPG236C) is an independent wire test source, not a port of the C11 parser or MCU firmware. A centre-button press sends a deterministic valid/corrupted/malformed COBS frame sequence through the onboard USB-UART at 115200 baud (8N1). Decode the binary capture with the same host tool. Run `make fpga-test fpga-synth` for pin-level simulation, C decoder integration, and open-source Artix-7 technology mapping. See [board bring-up](docs/basys3-bringup.md). Vivado routed timing and the physical capture remain pending.

## Engineering evidence and limits

See [verification](docs/verification.md) for the executed checks. This is a host-verified protocol implementation. MCU stack usage, ISR timing, UART line error rates and electrical validation require a designated target board and bench equipment.

Released under the [MIT License](LICENSE).
