# Testing guide

## One command

```sh
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/check.ps1
# POSIX:
sh scripts/check.sh
```

Both scripts look for a compiler in `CC` or in `PATH` (`zig`, `gcc`, `clang`,
`cc`). If the selected compiler is Zig, the scripts add the `cc` subcommand
automatically. Compiler flags are `-std=c17 -O2 -Wall -Wextra -Wpedantic -Werror`.

What runs:

1. `tests/test_rc4.c` against `src/rc4.c` (98 checks).
2. `Main.c` demo; its output must end with the recovered plaintext.
3. `examples/roundtrip.c` and `examples/chunks.c`.
4. `tools/rc4_cli.c`.
5. `tests/test_cli.py` (15 tests) via Python 3, using the freshly built binary
   through the `RC4_TOOL` environment variable.

If Python is not available, the scripts still run all C checks and warn that
the CLI tests were skipped.

## Make targets

On a POSIX environment with `make`:

| Target | Action |
| --- | --- |
| `make test` | Build and run the C test binary |
| `make examples` | Build and run both examples |
| `make benchmark` | Build and run the throughput benchmark |
| `make bias` | Build and run the 200,000-key bias demo |
| `make python-test` | Build the CLI and run `tests/test_cli.py` |
| `make check` | C tests + examples + Python CLI tests |
| `make clean` | Remove `out/` |

Set `CC=/path/to/zig` when Zig is not in `PATH`; `PYTHON=python` overrides the
interpreter. On Windows use the PowerShell script because the Makefile does not
add the `.exe` suffix.

## Individual commands

```sh
# C tests
zig cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude \
       src/rc4.c tests/test_rc4.c -o out/rc4-test.exe
./out/rc4-test.exe

# CLI tests (after building out/rc4-tool.exe)
RC4_TOOL=out/rc4-tool.exe python -m unittest discover -s tests -t .
```

A successful C run prints `RC4 tests: 98 checks, 0 failures`; the Python run
ends with `OK`.

## Fuzzing

`fuzz/fuzz_rc4.c` requires clang with libFuzzer. It was not executed in the
development environment (clang/libFuzzer were unavailable); see
[fuzz/README.md](../fuzz/README.md). Do not treat it as verified until it has
been run on a suitable host.

## Adding tests

- Known-answer vectors belong in `tests/test_rc4.c` and
  [TEST_VECTORS.md](TEST_VECTORS.md) with their source.
- CLI behaviour is tested through subprocesses in `tests/test_cli.py`; use
  temporary directories for files and never hard-code the binary path (the test
  reads `RC4_TOOL` first).
- Keep tests deterministic: no random sources, network, clocks or absolute
  machine paths.
