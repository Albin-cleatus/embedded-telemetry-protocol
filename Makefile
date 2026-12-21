CC ?= cc
CFLAGS := -std=c11 -Wall -Wextra -Wconversion -Wshadow -Werror -pedantic -O2 -g
CPPFLAGS := -Iinclude

.PHONY: test sanitize oracle capture-test clean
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
