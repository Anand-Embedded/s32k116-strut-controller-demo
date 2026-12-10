CC     ?= gcc
CFLAGS  = -std=c99 -Wall -Wextra -Wconversion -Werror -O2 -Isrc -Itests
SRC     = $(wildcard src/*.c) tests/fake_hal.c
TESTS   = hbridge params link activation

.PHONY: test clean

test:
	@mkdir -p build
	@for t in $(TESTS); do \
		$(CC) $(CFLAGS) -o build/test_$$t tests/test_$$t.c $(SRC) || exit 1; \
		./build/test_$$t || exit 1; \
	done

clean:
	rm -rf build
