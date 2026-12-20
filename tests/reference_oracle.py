"""Independent Python wire-format oracle for the compiled C11 implementation."""

import binascii
import ctypes as c
from pathlib import Path
import random
import struct


class Frame(c.Structure):
    _fields_ = [
        ("type", c.c_uint8),
        ("sequence", c.c_uint16),
        ("length", c.c_uint16),
        ("payload", c.c_uint8 * 128),
    ]


class Parser(c.Structure):
    _fields_ = [
        ("encoded", c.c_uint8 * 137),
        ("used", c.c_size_t),
        ("discarding", c.c_int),
    ]


def reference_wire(body: bytes) -> bytes:
    raw = body + struct.pack("<H", binascii.crc_hqx(body, 0xffff))
    # Raw packets are all shorter than 254 bytes: the zero-separated blocks
    # directly map to one COBS code byte each.
    return b"".join(bytes([len(block) + 1]) + block for block in raw.split(b"\x00")) + b"\x00"


def main() -> None:
    library = c.CDLL(str(Path(__file__).resolve().parents[1] / "build/libtelemetry.so"))
    library.telemetry_parser_init.argtypes = [c.POINTER(Parser)]
    library.telemetry_parser_init.restype = None
    library.telemetry_feed.argtypes = [c.POINTER(Parser), c.c_uint8, c.POINTER(Frame)]
    library.telemetry_feed.restype = c.c_int
    library.telemetry_encode.argtypes = [c.POINTER(Frame), c.POINTER(c.c_uint8), c.c_size_t]
    library.telemetry_encode.restype = c.c_size_t
    parser = Parser()
    output = Frame()
    library.telemetry_parser_init(c.byref(parser))

    def feed(wire: bytes) -> int:
        results = [library.telemetry_feed(c.byref(parser), byte, c.byref(output)) for byte in wire]
        assert all(result == 0 for result in results[:-1])
        return results[-1]

    rng = random.Random(20261221)
    for index in range(10000):
        length = index % 129
        msg_type = rng.randrange(256)
        sequence = rng.randrange(65536)
        payload = rng.randbytes(length)
        wire = reference_wire(struct.pack("<BBHH", 1, msg_type, sequence, length) + payload)
        assert feed(wire) == 1
        assert (output.type, output.sequence, output.length, bytes(output.payload[:length])) == (
            msg_type, sequence, length, payload
        )
        encoded = (c.c_uint8 * 138)()
        count = library.telemetry_encode(c.byref(output), encoded, len(encoded))
        assert bytes(encoded[:count]) == wire

    previous = bytes(output)
    malformed = (
        struct.pack("<BBHH", 2, 1, 1, 1) + b"A",  # wrong version
        struct.pack("<BBHH", 1, 1, 1, 2) + b"A",  # shorter than declared
        struct.pack("<BBHH", 1, 1, 1, 0) + b"A",  # longer than declared
        struct.pack("<BBHH", 1, 1, 1, 129) + b"A",  # invalid length
        bytes([1, 1, 1, 1, 1]),  # truncated header
    )
    for body in malformed:
        assert feed(reference_wire(body)) == 2
        assert bytes(output) == previous
    assert feed(reference_wire(struct.pack("<BBHH", 1, 3, 65535, 0))) == 1
    assert output.length == 0 and output.sequence == 65535
    print("PASS: 10000 independent canonical frames, 5 CRC-valid malformed frames, output preservation and recovery")


if __name__ == "__main__":
    main()
