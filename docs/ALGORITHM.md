# How RC4 works (and why it is unsafe)

RC4 is a byte-oriented stream cipher designed by Ron Rivest in 1987. It was a
trade secret until a description leaked in 1994; it is included in this
repository only for historical study. **Do not use RC4 to protect anything.**
RFC 7465 prohibits RC4 cipher suites in TLS, and attacks such as the 2013
"RC4 is broken" results recover plaintext from common uses.

## State

The cipher keeps a 256-byte permutation `S` of `0..255` and two indices `i`,
`j` (both bytes). The implementation stores them in `rc4_ctx` (`include/rc4.h`).

## Key-scheduling algorithm (KSA)

For a key of length `key_len` between 1 and 256 bytes:

```
for i = 0..255: S[i] = i
j = 0
for i = 0..255:
    j = (j + S[i] + key[i mod key_len]) mod 256
    swap(S[i], S[j])
```

`rc4_init()` performs this phase. A context must be initialised before it is
used; `rc4_wipe()` clears it with `volatile` writes when finished.

## Pseudo-random generation algorithm (PRGA)

For each output byte:

```
i = (i + 1) mod 256
j = (j + S[i]) mod 256
swap(S[i], S[j])
keystream_byte = S[(S[i] + S[j]) mod 256]
```

`rc4_process()` XORs each input byte with one keystream byte, so encryption
and decryption are the same operation. `rc4_discard(n)` advances the generator
by `n` bytes without producing output; this models the "drop" used to avoid
the most obvious initial-keystream biases.

## Complexity and behaviour

- Initialisation: 256 iterations, independent of key length (up to 256 bytes).
- Processing: one PRGA step per byte, linear in the message length.
- The state is 258 bytes and the same context must be used for a continuous
  keystream; sharing a context between threads without synchronisation is a
  data race.
- `rc4_process()` supports `input == output`. Any other overlap is unsupported.
- `rc4_crypt()` is the one-shot convenience wrapper: init → discard → process
  → wipe. It returns `RC4_ERR_KEY` for an empty, NULL or longer-than-256-byte
  key and `RC4_ERR_ARG` for invalid pointers.

## Known weaknesses

- The second output byte is biased toward zero: it is zero with probability
  about 2/256 instead of 1/256 (Mantin–Shamir). `tools/rc4_bias.c` measures
  this on pseudo-random keys; the first byte is close to uniform.
- The first output bytes of related keys are correlated (Fluhrer–McGrew).
- Many long-term keystream biases exist; statistical recovery attacks exploit
  them.
- Key reuse across related protocols has produced practical attacks on WEP,
  WPA/TKIP and older TLS deployments.
- There is no authentication: modifying ciphertext flips predictable
  plaintext bits. RC4 is a stream cipher, not an AEAD scheme.

This repository documents the algorithm and known answer tests so the
behaviour can be verified; it is not a general-purpose security library.
