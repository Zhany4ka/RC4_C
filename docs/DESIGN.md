# Design notes

## Goals and non-goals

The repository is a teaching artifact for RC4. Goals:

- a clear, warning-labelled implementation with no external dependencies;
- a small API that demonstrates initialisation, streaming, discard and cleanup;
- deterministic known-answer tests and runnable examples;
- explicit validation with simple, documented error codes.

Non-goals: authentication, constant-time guarantees, side-channel resistance,
production cryptography and compatibility with the former `Main.c` internal
function names. Callers must not use RC4 for protection, so hardening against
power/timing analysis is not attempted.

## Layering

| Layer | Files | Responsibility |
| --- | --- | --- |
| Library | `include/rc4.h`, `src/rc4.c` | State, KSA/PRGA, validation, one-shot helper |
| Applications | `Main.c`, `examples/*` | Demonstrate the API and keep original sample output |
| Tools | `tools/rc4_cli.c`, `tools/rc4_benchmark.c`, `tools/rc4_bias.c` | CLI, timing and bias experiments |
| Tests | `tests/test_rc4.c`, `tests/test_cli.py`, `fuzz/` | Deterministic checks and libFuzzer harness |
| Data/docs | `docs/*`, README, SECURITY, CHANGELOG | Behaviour, vectors, cautions |

The library never allocates. `rc4_crypt()` keeps the context on the stack and
wipes it before returning. The CLI owns input, key and output buffers and frees
them on every path.

## Error handling

- `rc4_init` rejects NULL contexts (`RC4_ERR_ARG`) and NULL/empty/oversized keys
  (`RC4_ERR_KEY`) before touching the permutation.
- `rc4_discard` and `rc4_process` reject NULL contexts; `rc4_process` rejects
  NULL input/output only for non-zero lengths.
- `rc4_crypt` propagates the first error and always wipes the temporary context.
- The CLI maps usage/argument problems to exit code 2, runtime/I/O/key problems
  to exit code 1, and success (including help/version/self-test) to 0.

## Byte handling choices

- Keys and plaintext are byte arrays; text helpers treat argument bytes as raw
  bytes and do not perform Unicode normalisation.
- All lengths use `size_t`; the API accepts keys of 1–256 bytes, matching the
  common RC4 definition (the key-scheduling loop only uses `key[i % key_len]`).
- `rc4_process` supports `input == output`. Other overlapping buffers are not
  supported and are not checked.

## Testing approach

- Public vectors (classic and RFC 6229) pin the exact byte stream.
- Property-style checks pin streaming equals one-shot, discard equivalence,
  in-place equals out-of-place, round-trips and all key lengths.
- CLI tests run the compiled binary as a subprocess and compare against an
  independent Python reference implementation in the test file.
- `fuzz/fuzz_rc4.c` is a small libFuzzer harness for round-trip checking; see
  its README for the limitation that it was not executed in development.
