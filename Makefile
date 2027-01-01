# Build and test the educational RC4 example with a POSIX compiler.
# On Windows use scripts/check.ps1 instead (it handles the .exe suffix).

CC ?= cc
PYTHON ?= python3
CFLAGS ?= -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror
CPPFLAGS ?= -Iinclude
OUT ?= out

.PHONY: all demo cli test python-test examples benchmark bias check clean

all: $(OUT)/rc4-demo $(OUT)/rc4-tool

$(OUT):
	mkdir -p $(OUT)

$(OUT)/rc4-demo: Main.c src/rc4.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) Main.c src/rc4.c -o $@

$(OUT)/rc4-test: src/rc4.c tests/test_rc4.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/rc4.c tests/test_rc4.c -o $@

$(OUT)/rc4-tool: src/rc4.c tools/rc4_cli.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/rc4.c tools/rc4_cli.c -o $@

$(OUT)/example-roundtrip: src/rc4.c examples/roundtrip.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/rc4.c examples/roundtrip.c -o $@

$(OUT)/example-chunks: src/rc4.c examples/chunks.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/rc4.c examples/chunks.c -o $@

$(OUT)/rc4-benchmark: src/rc4.c tools/rc4_benchmark.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/rc4.c tools/rc4_benchmark.c -o $@

$(OUT)/rc4-bias: src/rc4.c tools/rc4_bias.c include/rc4.h | $(OUT)
	$(CC) $(CFLAGS) $(CPPFLAGS) src/rc4.c tools/rc4_bias.c -o $@

demo: $(OUT)/rc4-demo
	$(OUT)/rc4-demo

cli: $(OUT)/rc4-tool

test: $(OUT)/rc4-test
	$(OUT)/rc4-test

examples: $(OUT)/example-roundtrip $(OUT)/example-chunks
	$(OUT)/example-roundtrip
	$(OUT)/example-chunks

benchmark: $(OUT)/rc4-benchmark
	$(OUT)/rc4-benchmark

bias: $(OUT)/rc4-bias
	$(OUT)/rc4-bias 200000

python-test: $(OUT)/rc4-tool
	RC4_TOOL=$(OUT)/rc4-tool $(PYTHON) -m unittest discover -s tests -t .

check: test examples python-test

clean:
	rm -rf $(OUT)
