# `rc4-tool` command-line reference

`rc4-tool` is a small front end for the educational RC4 library. Encryption
and decryption are the same XOR operation.

## Usage

```
rc4-tool --key-hex HEX [input option] [options]
```

| Option | Meaning |
| --- | --- |
| `--key-hex HEX` | Key bytes as even-length hexadecimal |
| `--key-text TEXT` | Key bytes as text (UTF-8/ASCII) |
| `--key-file PATH` | Key bytes read from a file in binary mode |
| `--input-hex HEX` | Input bytes as even-length hexadecimal |
| `--input-text TEXT` | Input bytes as text |
| `--input-file PATH` | Input bytes read from a file in binary mode |
| *(no input option)* | Raw bytes read from stdin until EOF |
| `--drop N` | Discard `N` keystream bytes first (non-negative decimal) |
| `--output-raw` | Write raw bytes to stdout instead of lowercase hex |
| `--upper` | Print hex digits in uppercase (ignored with `--output-raw`) |
| `--output-file PATH` | Write raw bytes to a file |
| `--self-test` | Run the built-in Key/Plaintext vector and print the result |
| `--version` | Print `rc4-tool <version>` |
| `-h`, `--help` | Print usage and the security warning |

Tokens of the form `--name=value` are accepted for value options. Specify
exactly one key option (`--key-hex`, `--key-text` or `--key-file`), at most one
input option and at most one occurrence of
each other option.

## Examples

Known-answer vector (text):

```sh
rc4-tool --key-text Key --input-text Plaintext
# bbf316e8d940af0ad3
```

RFC 6229 vector with a discard:

```sh
rc4-tool --key-hex 0102030405 \
         --input-hex 00000000000000000000000000000000 --drop 16
# 6982944f18fc82d589c403a47a0d0919
```

Round-trip through a file:

```sh
rc4-tool --key-hex 0001020304 --input-file plain.bin --output-file cipher.bin
rc4-tool --key-hex 0001020304 --input-file cipher.bin --output-file plain.bin
```

Raw stdin/stdout (suitable for pipes):

```sh
printf 'hello' | rc4-tool --key-text demo --output-raw > cipher.bin
rc4-tool --key-text demo --output-raw < cipher.bin
```

## Exit codes

| Code | Meaning |
| ---: | --- |
| `0` | Success (including `--help` and `--version`) |
| `1` | Runtime failure: invalid key length, allocation failure, I/O error |
| `2` | Usage error: unknown option, missing/duplicate option, malformed hex or drop value |

Errors are written to stderr; normal output (hex or raw bytes) goes to stdout
unless `--output-file` is used.

## Cautions

- Keys on the command line are visible in the process list and shell history;
  use synthetic test keys only.
- Output has no integrity protection; any change to ciphertext changes
  plaintext predictably.
- `--drop` is linear in `N`: very large values take a long time.
- Passing control characters in `--key-text`/`--input-text` depends on the
  shell; prefer hex or files for arbitrary bytes.
