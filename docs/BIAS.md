# Keystream bias demonstration

`tools/rc4_bias.c` illustrates why RC4 should not be trusted even before
considering protocol-level attacks. It generates deterministic pseudo-random
16-byte keys with xorshift64* and counts how often the first and second
keystream bytes are zero.

```sh
zig cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude \
     src/rc4.c tools/rc4_bias.c -o rc4-bias.exe
./rc4-bias.exe 200000
```

Sample output on the development machine:

```
keys: 200000
first keystream byte == 0:  739 (0.3695%)
second keystream byte == 0: 1576 (0.7880%)
uniform expectation:        0.3906%
known second-byte bias:     about 0.7812% (2/256)
```

The second output byte is zero with probability about `2/256` instead of the
uniform `1/256` (Mantin–Shamir, 2001); the first byte is close to uniform in
this sample. Other correlations and long-term biases exist as well.

The key count can be passed as an argument (1 to 10,000,000). The output is
statistical and depends on the generated key stream; it is a demonstration,
not a statistical test suite. The tool is deterministic for a fixed count.

This is educational output, not a security assessment tool. RC4 remains
prohibited for TLS by RFC 7465.
