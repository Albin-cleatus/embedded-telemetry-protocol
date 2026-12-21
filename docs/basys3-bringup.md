# Basys 3 UART stimulus peer — physical trial pending

This target drives the actual USB-UART bridge with independent COBS/CRC wire vectors. It validates the host transport/decoder boundary using hardware stimulus. It is **not** a hardware implementation of the C11 encoder or parser, a microcontroller UART driver, or proof of an MCU's stack/interrupt timing.

## Board and constraints

Digilent Basys 3 (XC7A35T-1CPG236C), 100 MHz clock, 3.3 V I/O. The only physical connections used are onboard: W5 clock, U18 centre button, A18 FPGA TX to FT2232 RXD, U16 LD0 and E19 LD1. No jumper, external circuitry, or external power interface is required. See the official [master constraints](https://github.com/Digilent/digilent-xdc/blob/master/Basys-3-Master.xdc) and [reference manual, USB-UART section](https://digilent.com/reference/programmable-logic/basys-3/reference-manual#usb-uart_bridge_serial_port). A 868-clock UART bit at 100 MHz is approximately 115207 baud, a nominal +0.0064% error from 115200.

## Simulation and implementation

From repository root:

```sh
make test oracle capture-test
make fpga-test fpga-synth
vivado -mode batch -source fpga/basys3/build.tcl
```

The independent Python oracle generates a checked-in combinational ROM of 184 encoded bytes: a leading delimiter, valid short binary payload, CRC-invalid frame, valid maximum-size payload, CRC-valid wrong-version frame, and valid empty-payload recovery frame. The pin-level testbench captures start, eight LSB-first data, and stop bits, verifies a held button does not retrigger, and captures two bursts. Each is independently compared byte-for-byte and decoded by the existing C11 executable. The open-source synthesis result is not a placed/routed timing estimate. Review the new Vivado timing, utilization, and DRC reports under `build/basys3/` before programming; the bitstream is deleted before every build and only emitted after setup and hold checks.

```sh
vivado -mode batch -source fpga/basys3/program.tcl
```

## Physical capture

1. Attach the Basys 3 PROG USB port using a data-capable cable. Identify the actual FTDI UART port on the host (e.g. `/dev/ttyUSB1` on Linux or COM port on Windows); do not assume a particular device number. Use a raw binary serial capture (not a terminal text log), at 115200 baud, 8N1, no flow control.
2. Linux example (substitute the identified serial device; from repository root in a Linux environment with access to the board):

   ```sh
   PORT=/dev/ttyUSB1
   stty -F "$PORT" 115200 cs8 -cstopb -parenb -ixon -ixoff -crtscts raw -echo
   python3 tests/fpga_vectors.py --check
   make build/decode_capture
   timeout 30s dd if="$PORT" of=build/board_capture.bin bs=1 count=184 status=none
   ```

   Start the read, then press/release the centre button once. LD0 should illuminate briefly while sending; LD1 should stay on only after the last stop bit. LD1 is **transmit complete**, not a parser PASS signal. A further press produces the identical burst.
3. Run the capture checker:

   ```sh
   python3 tests/fpga_vectors.py --verify-capture build/board_capture.bin
   ```

   Acceptance requires all 184 bytes, exact CRC/COBS fixture match, three accepted frames with sequences 65535/0/1, two rejected frames, and recovery after corruption. Exit code 2 from `decode_capture` alone is intentional because corrupted frames are in the test. Repeat after a second press. On Windows, use a serial capture tool configured for raw bytes and save exactly one burst to the same filename; the host decoder can be built and run in the college Linux environment.
4. Record FPGA marking, commit, Vivado version, bitstream SHA256, routed setup/hold slack and utilization, serial capture SHA256, checker output and physical photo. Do not claim MCU timing, line-error-rate performance or physical success until measured.

## Status

| Evidence | Result |
|---|---|
| Vivado placement/routing, timing, DRC | Pending |
| Physical board and 184-byte USB-UART captures | Pending |
| MCU ISR/stack timing | Requires target MCU, separate from this FPGA peer |
| Electrical/BER characterization | Requires oscilloscope/logic analyzer and test plan |
