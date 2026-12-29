CC ?= gcc
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Werror -Iinclude
LDFLAGS ?=

all: test

test:
	$(CC) $(CFLAGS) src/gorilla_delta_ts.c tests/test_gorilla_delta_ts.c -o test_gorilla_delta_ts $(LDFLAGS)
	./test_gorilla_delta_ts

clean:
	rm -f test_gorilla_delta_ts test_gorilla_delta_ts.exe
