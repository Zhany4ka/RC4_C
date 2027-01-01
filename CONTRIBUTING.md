# Contributing

This is a small educational repository; focused changes are welcome.

## Rules

- Keep the code C17 and dependency-free (only the C standard library).
- Every behaviour change needs a test in `tests/test_rc4.c` or
  `tests/test_cli.py`.
- Compile with `-std=c17 -Wall -Wextra -Wpedantic -Werror`. The check scripts
  do this for you.
- Do not add network code, key storage, telemetry or personal data.
- Do not reintroduce insecure usage: RC4 is broken and must stay clearly
  labelled as historical.
- Keep the wire/API compatibility notes in [CHANGELOG.md](CHANGELOG.md) and
  [docs/MIGRATION.md](docs/MIGRATION.md) accurate.

## Before sending a change

```sh
powershell -NoProfile -ExecutionPolicy Bypass -File scripts/check.ps1
# or
sh scripts/check.sh
```

Both build the C tests, the demo, the examples, the CLI and run the Python CLI
tests. If you use Zig, set `CC` to the Zig executable; the scripts add the
`cc` subcommand automatically.

## Tests and vectors

- Prefer public vectors (classic RC4 or RFC 6229) for known-answer tests.
- For behaviour that has no public vector, test round-trips, streaming versus
  one-shot, and error paths explicitly.
- CLI tests use subprocesses and temporary files; never hard-code a path to a
  compiler or binary in the repository.

## Privacy

Use only synthetic keys and messages in examples, tests and commit messages.
Never paste real secrets, tokens or personal data. Command-line keys are
visible to other processes, so do not use real keys with `rc4-tool`.

## Commit style

One coherent change per commit, imperative summary, test results in the
commit message when useful. Conventional prefixes such as `feat:`, `fix:`,
`test:`, `docs:`, `build:` are preferred.
