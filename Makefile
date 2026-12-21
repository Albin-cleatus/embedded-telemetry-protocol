CC ?= cc
CFLAGS := -std=c11 -Wall -Wextra -Wconversion -Wshadow -Werror -pedantic -O2 -g
CPPFLAGS := -Iinclude

.PHONY: test sanitize oracle capture-test fpga-test fpga-synth clean
test: build/test
	./build/test

sanitize:
	$(MAKE) clean
	$(MAKE) CFLAGS="-std=c11 -Wall -Wextra -Wconversion -Wshadow -Werror -pedantic -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer" test

oracle: build/libtelemetry.so
	python3 tests/reference_oracle.py

capture-test: build/decode_capture
	python3 tests/test_capture.py

build/decode_capture: src/telemetry.c examples/decode_capture.c include/telemetry.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/telemetry.c examples/decode_capture.c -o $@

build/libtelemetry.so: src/telemetry.c include/telemetry.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) -fPIC -shared src/telemetry.c -o $@

build/test: src/telemetry.c tests/test_telemetry.c include/telemetry.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/telemetry.c tests/test_telemetry.c -o $@

clean:
	rm -rf build


# Pin-level UART simulation, independent wire oracle, and actual C capture decoder.
fpga-test: build/decode_capture
	python3 tests/fpga_vectors.py --check
	iverilog -g2012 -Wall -s telemetry_uart_peer_tb -o build/telemetry_uart_peer_tb fpga/basys3/telemetry_rom.v fpga/basys3/telemetry_uart_peer.v tests/telemetry_uart_peer_tb.sv
	vvp build/telemetry_uart_peer_tb +count=$$(python3 tests/fpga_vectors.py --count)
	python3 tests/fpga_vectors.py --verify-capture build/fpga_capture.bin
	python3 tests/fpga_vectors.py --verify-capture build/fpga_repeat.bin

fpga-synth:
	mkdir -p build
	yosys -Q -l build/basys3-synth.log -p 'read_verilog fpga/basys3/telemetry_rom.v fpga/basys3/telemetry_uart_peer.v; synth_xilinx -family xc7 -top telemetry_uart_peer; check -assert; stat'
