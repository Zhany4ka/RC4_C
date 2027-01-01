# RC4_C

A C example of the historical RC4 algorithm. It encrypts a fixed sample and prints the recovered text.

```sh
cc -std=c17 -Wall -Wextra Main.c -o rc4-example
./rc4-example
```

The first and last output lines should contain the same message. Keep this example for historical study. [RFC 7465](https://www.rfc-editor.org/rfc/rfc7465.html) prohibits RC4 cipher suites in TLS.
