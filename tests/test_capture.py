"""Exercise complete capture files using independently encoded packets."""
from pathlib import Path
import struct
import subprocess
import tempfile
import unittest

from reference_oracle import reference_wire

DECODER = Path(__file__).resolve().parents[1] / "build" / "decode_capture"


def packet(kind, sequence, payload):
    return reference_wire(struct.pack("<BBHH", 1, kind, sequence, len(payload)) + payload)


class CaptureTests(unittest.TestCase):
    def decode(self, wire):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "capture.bin"
            path.write_bytes(wire)
            return subprocess.run([str(DECODER), str(path)], capture_output=True, text=True)

    def test_frames_and_empty_delimiters(self):
        result = self.decode(b"\x00" + packet(7, 65535, b"\x00\xff") +
                             packet(9, 0, b"") + packet(8, 1, bytes(range(128))))
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.splitlines(), [
            "type,sequence,length,payload_hex",
            "7,65535,2,00ff", "9,0,0,", "8,1,128," + bytes(range(128)).hex(),
        ])
        self.assertIn("accepted=3 rejected=0", result.stderr)

    def test_bad_packet_oversize_recovery_and_truncated_eof(self):
        malformed = reference_wire(struct.pack("<BBHH", 2, 1, 23, 0))
        oversized = b"\x01" * 138 + b"\x00"
        result = self.decode(malformed + oversized + packet(3, 8, b"ok") + b"\x02")
        self.assertEqual(result.returncode, 2, result.stderr)
        self.assertEqual(result.stdout.splitlines(), [
            "type,sequence,length,payload_hex", "3,8,2,6f6b",
        ])
        self.assertIn("Incomplete frame", result.stderr)
        self.assertIn("accepted=1 rejected=3", result.stderr)

    def test_empty_capture(self):
        result = self.decode(b"")
        self.assertEqual(result.returncode, 0)
        self.assertEqual(result.stdout.splitlines(), ["type,sequence,length,payload_hex"])


if __name__ == "__main__":
    unittest.main()
