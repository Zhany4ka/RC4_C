# Changelog

## Unreleased

### Added

- Public `include/rc4.h` API with `rc4_init`, `rc4_discard`, `rc4_process`,
  `rc4_crypt` and `rc4_wipe`, error codes and input validation.
- Streaming implementation in `src/rc4.c` supporting in-place processing.
- `tools/rc4_cli.c`: hex/text/stdin/file input, raw or hex output, output
  files, configurable discard, `--help` and `--version`.
- `tools/rc4_benchmark.c`: approximate one-shot throughput measurements.
- `tools/rc4_bias.c`: deterministic second-byte bias demonstration.
- `examples/roundtrip.c` and `examples/chunks.c` runnable examples.
- `fuzz/fuzz_rc4.c` libFuzzer round-trip harness (not run in the development
  environment).
- C test suite (`tests/test_rc4.c`) with classic vectors, RFC 6229 keystreams,
  streaming/discard equivalence, key lengths 1–256, a 100 KB stream, wipe and
  error-path checks.
- Python CLI tests (`tests/test_cli.py`) covering modes, round-trips, binary
  output and exit codes.
- `Makefile`, `scripts/check.ps1` and `scripts/check.sh`.
- Documentation: `docs/ALGORITHM.md`, `docs/API.md`,
  `docs/TEST_VECTORS.md`, `docs/CLI.md`, `docs/BENCHMARK.md`, `docs/BIAS.md`,
  `docs/MIGRATION.md`, `CONTRIBUTING.md`, `SECURITY.md`, this changelog and a
  rewritten README.
- `rc4-tool --self-test`, `--upper` and `--key-file`; examples are built and
  run by the check scripts and Makefile.

### Changed

- `Main.c` now uses the library for the original demo and keeps its output
  and sample ciphertext.
- The old ad-hoc `rc4()`/`rc4_decrypt()` functions from `Main.c` were replaced
  by the documented API. Use `rc4_crypt()` for one-shot processing or
  `rc4_init`/`rc4_process`/`rc4_wipe` for streaming.
- The original example remains a CMake-free, dependency-free C17 project.

### Fixed

- The demo no longer duplicates the cipher implementation.
- Key and output lengths are bounded; empty/oversized keys and NULL arguments
  return explicit error codes instead of undefined behaviour.
- The CLI rejects malformed hex, non-numeric drop values (including negative
  values) and duplicate or conflicting options.
