# Fuzz harness

`fuzz_rc4.c` is a libFuzzer entry point that feeds arbitrary key/input/drop
combinations through the one-shot API and checks that encryption round-trips.
It is not part of the normal test run because it needs a compiler with
libFuzzer support (clang) and a POSIX-ish environment.

On a machine with clang:

```sh
clang -std=c17 -g -O1 -fsanitize=fuzzer,address -Iinclude src/rc4.c fuzz/fuzz_rc4.c -o fuzz_rc4
./fuzz_rc4 -max_len=4096 -runs=100000
```

The harness caps payloads at 64 KiB and derives the key length from the first
byte, so it stays inside the library limits. A round-trip mismatch calls
`abort()` so libFuzzer reports it as a crash.

Locally the project was verified with the deterministic C and Python tests
instead; the fuzz target was not executed because libFuzzer/clang is not
installed in the development environment.
