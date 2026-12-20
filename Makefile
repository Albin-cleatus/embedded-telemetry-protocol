CC ?= cc
CFLAGS := -std=c11 -Wall -Wextra -Wconversion -Wshadow -Werror -pedantic -O2 -g
CPPFLAGS := -Iinclude

.PHONY: test sanitize clean
test: build/test
	./build/test

sanitize:
	$(MAKE) clean
	$(MAKE) CFLAGS="-std=c11 -Wall -Wextra -Wconversion -Wshadow -Werror -pedantic -g -O1 -fsanitize=address,undefined -fno-omit-frame-pointer" test

build/test: src/telemetry.c tests/test_telemetry.c include/telemetry.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) src/telemetry.c tests/test_telemetry.c -o $@

clean:
	rm -rf build
