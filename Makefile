# Build and test the educational RC4 example with a POSIX compiler.
# On Windows use scripts/check.ps1 instead (it handles the .exe suffix).

CC ?= cc
PYTHON ?= python3
CFLAGS ?= -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS ?= -Iinclude
OUT ?= out

.PHONY: all demo cli test python-test check clean

all: $(OUT)/rc4-demo $(OUT)/rc4-tool

$(OUT):
	mkdir -p $(OUT)

$(OUT)/rc4-demo: Main.c src/rc4.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) Main.c src/rc4.c -o $@

$(OUT)/rc4-test: src/rc4.c tests/test_rc4.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/rc4.c tests/test_rc4.c -o $@

$(OUT)/rc4-tool: src/rc4.c tools/rc4_cli.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/rc4.c tools/rc4_cli.c -o $@

demo: $(OUT)/rc4-demo
	$(OUT)/rc4-demo

cli: $(OUT)/rc4-tool

test: $(OUT)/rc4-test
	$(OUT)/rc4-test

python-test: $(OUT)/rc4-tool
	RC4_TOOL=$(OUT)/rc4-tool $(PYTHON) -m unittest discover -s tests -t .

check: test python-test

clean:
	rm -rf $(OUT)
