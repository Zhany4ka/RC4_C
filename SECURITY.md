# Security notes

## RC4 must not be used to protect data

This repository implements and tests RC4 for historical and educational
purposes. RC4 has practical attacks against its keystream and has been
prohibited in TLS by [RFC 7465](https://www.rfc-editor.org/rfc/rfc7465.html).
It provides no authentication and must not be used for passwords, files,
network traffic, tokens or any real secret.

Use a modern authenticated cipher (for example AES-GCM or ChaCha20-Poly1305)
through a maintained library when you need protection.

## Scope of this project

- Only the standard C library is used; there is no networking code.
- The library never allocates memory; the one-shot helper uses a stack
  context and wipes it after use.
- `rc4_wipe()` is best-effort zeroing with a `volatile` pointer. Compilers may
  still copy keys in registers, stack frames, allocator metadata or temporary
  buffers; callers should not rely on perfect memory erasure.
- `rc4_crypt()` accepts NULL input/output only when the length is zero and
  rejects NULL, empty or longer-than-256-byte keys.

## Command-line tool cautions

- Keys passed with `--key-hex`/`--key-text` are visible in the process list and
  shell history. Use only synthetic test keys with this tool.
- Output is a raw keystream XOR; there is no integrity check. A modified
  ciphertext silently produces modified plaintext.
- Do not paste real tokens, keys or personal data into issues, test fixtures
  or command lines.

## Tests and fuzzing

- `tests/test_rc4.c` verifies known-answer vectors, streaming/discard
  equivalence, round-trips, all key lengths and error paths.
- `tests/test_cli.py` exercises the command-line tool through subprocesses.
- `fuzz/fuzz_rc4.c` is a libFuzzer harness for round-trip checking; it was not
  executed in the development environment because clang/libFuzzer was not
  installed there.

## Reporting

Report bugs or accidentally committed secrets privately to the repository
owner rather than in a public issue. Do not include real keys or personal data
in reports.
