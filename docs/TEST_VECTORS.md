# Known-answer test vectors

The C test suite (`tests/test_rc4.c`) and the CLI tests in `tests/test_cli.py`
use the following public RC4 vectors. They are deterministic and can be
reproduced without network access.

## Classic test vectors

| Key (text) | Plaintext (text) | Ciphertext (hex) |
| --- | --- | --- |
| `Key` | `Plaintext` | `bbf316e8d940af0ad3` |
| `Wiki` | `pedia` | `1021bf0420` |
| `Secret` | `Attack at dawn` | `45a01f645fc35b383552544b9bf5` |

Key and plaintext in text form are treated as ASCII/UTF-8 bytes.

## RFC 6229 keystreams

For a zero plaintext the ciphertext equals the keystream. The implementation
is checked against the first vectors of [RFC 6229](https://www.rfc-editor.org/rfc/rfc6229)
("Test Vectors for the RC4 Cipher"):

| Key (hex) | Drop (bytes) | First output bytes (hex) |
| --- | ---: | --- |
| `0102030405` | 0 | `b2396305f03dc027ccc3524a0a1118a8` |
| `0102030405` | 16 | `6982944f18fc82d589c403a47a0d0919` |
| `01020304050607` | 0 | `293f02d47f37c9b633f2af5285feb46b` |
| `0102030405060708` | 0 | `97ab8a1bf0afb96132f2f67258da15a8` |
| `0102030405060708090a0b0c0d0e0f10` | 0 | `9ac7cc9a609d1ef7b2932899cde41b97` |

The tests also verify that discarding 16 bytes in one call, streaming the
first 16 bytes and then the next 16 bytes, and one-shot encryption with
`discard = 16` all produce the expected keystream.

## Reproduce with the CLI

```sh
rc4-tool --key-text Key --input-text Plaintext
# bbf316e8d940af0ad3

rc4-tool --key-hex 0102030405 \
         --input-hex 00000000000000000000000000000000 \
         --drop 16
# 6982944f18fc82d589c403a47a0d0919
```

## Demo message

The original `Main.c` demo encrypts `This is a plaintext message.` with key
`Key` (no drop). The expected ciphertext is:

```
BFF71EF2975DB952C6393A4406DF2CE1682538063F7208ED1BE570C2
```

It is checked by running the demo in `scripts/check.ps1` / `scripts/check.sh`
and by the first vector in the table above (same implementation).
