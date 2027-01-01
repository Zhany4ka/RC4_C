# RC4_C

A small, dependency-free C17 implementation of the historical RC4 stream
cipher, built for study and known-answer testing.

> **RC4 is cryptographically broken.** Never use it to protect passwords,
> files, network traffic or any real data. [RFC 7465](https://www.rfc-editor.org/rfc/rfc7465.html)
> prohibits RC4 cipher suites in TLS. See [SECURITY.md](SECURITY.md) and
> [docs/ALGORITHM.md](docs/ALGORITHM.md).

## What is in the repository

| Path | Contents |
| --- | --- |
| `include/rc4.h`, `src/rc4.c` | Streaming RC4 API, input validation and one-shot helper |
| `Main.c` | Original demo, now built on the library (same output as before) |
| `tools/rc4_cli.c` | `rc4-tool` command-line utility |
| `tools/rc4_benchmark.c` | Approximate throughput measurement |
| `tools/rc4_bias.c` | Second-byte keystream bias demonstration |
| `examples/` | Round-trip and streaming examples |
| `tests/test_rc4.c` | Known-answer, streaming, key-length, wipe and error tests (98 checks) |
| `tests/test_cli.py` | CLI modes, round-trips, binary output and exit codes (15 tests) |
| `fuzz/` | libFuzzer round-trip harness (not run in development) |
| `docs/` | Algorithm, API, test vectors |
| `scripts/`, `Makefile` | Build and check entry points |

## Build and run the demo

Requires a C17 compiler. With any POSIX compiler or MinGW:

```sh
cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude Main.c src/rc4.c -o rc4-demo
./rc4-demo
```

With Zig (works the same way on Windows):

```sh
zig cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude Main.c src/rc4.c -o rc4-demo.exe
./rc4-demo.exe
```

The demo prints the plaintext, its ciphertext and the recovered text:

```
Plaintext: This is a plaintext message.
Ciphertext: BFF71EF2975DB952C6393A4406DF2CE1682538063F7208ED1BE570C2
Decryptedtext: This is a plaintext message.
```

## Command-line tool

```sh
zig cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude src/rc4.c tools/rc4_cli.c -o rc4-tool.exe
rc4-tool.exe --key-text Key --input-text Plaintext
# bbf316e8d940af0ad3

rc4-tool.exe --key-hex 0102030405 \
             --input-hex 00000000000000000000000000000000 --drop 16
# 6982944f18fc82d589c403a47a0d0919
```

Input comes from `--input-hex`, `--input-text`, `--input-file` or raw stdin
when no input option is given. Output is lowercase hex, raw bytes with
`--output-raw`, or a raw file with `--output-file`. `--help` lists every
option and `--version` prints the tool version. Encryption and decryption are
the same XOR operation. `--upper` prints uppercase hex and `--self-test` runs
the built-in known-answer vector.

Keys on the command line are visible to other processes; use only synthetic
test keys with this tool.

## Library API

```c
#include "rc4.h"

rc4_ctx ctx;
rc4_init(&ctx, key, key_length);          /* KSA */
rc4_discard(&ctx, 16);                    /* optional drop */
rc4_process(&ctx, input, output, length); /* in-place allowed */
rc4_wipe(&ctx);
```

`rc4_crypt(key, key_length, input, output, length, discard)` does the same as
a one-shot call and wipes its temporary context. See [docs/API.md](docs/API.md)
for error codes and argument rules.

The old ad-hoc `rc4()` and `rc4_decrypt()` functions from `Main.c` were
replaced by this documented API; update callers to `rc4_crypt()` or the
context functions.

## Tests and checks

The C tests use classic RC4 vectors and RFC 6229 keystreams; details are in
[docs/TEST_VECTORS.md](docs/TEST_VECTORS.md).

```sh
# Windows PowerShell (set CC if your compiler is not in PATH)
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/check.ps1

# POSIX shell
sh scripts/check.sh

# POSIX make
make check
```

Each script builds and runs the C tests, the demo, the CLI and the Python CLI
tests. If Zig is used as `CC`, the scripts automatically add the `cc`
subcommand. Python 3 is needed only for the CLI tests. When Python is missing
the scripts still run the C checks and report the skipped part.

The fuzz harness needs clang/libFuzzer and was not executed during development;
see [fuzz/README.md](fuzz/README.md).

## Documentation

- [docs/ALGORITHM.md](docs/ALGORITHM.md) — KSA/PRGA, cost and known weaknesses
- [docs/API.md](docs/API.md) — C API reference
- [docs/TEST_VECTORS.md](docs/TEST_VECTORS.md) — vectors used by the tests
- [docs/CLI.md](docs/CLI.md) — command-line examples and exit codes
- [docs/BENCHMARK.md](docs/BENCHMARK.md) — benchmark method and sample output
- [docs/BIAS.md](docs/BIAS.md) — keystream bias demonstration and sample output
- [docs/MIGRATION.md](docs/MIGRATION.md) — upgrading from the original `Main.c`
- [docs/DESIGN.md](docs/DESIGN.md) — layering, error handling and testing approach
- [docs/TESTING.md](docs/TESTING.md) — check scripts, Make targets and fuzzing
- [SECURITY.md](SECURITY.md) — scope and cautions
- [CHANGELOG.md](CHANGELOG.md) — changes in this fork

No network access or external libraries are required. No personal data is
collected, stored or transmitted by the code or tests.
