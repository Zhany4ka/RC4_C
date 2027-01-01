# Benchmark notes

`tools/rc4_benchmark.c` measures one-shot `rc4_crypt()` throughput for several
buffer sizes using `timespec_get` for wall-clock timing. It reports:

```
size_bytes  iterations  seconds  throughput_MB_per_s
```

Build and run with the same flags as the tests:

```sh
cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude \
   src/rc4.c tools/rc4_benchmark.c -o rc4-benchmark
./rc4-benchmark
```

With Zig:

```sh
zig cc -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Iinclude \
     src/rc4.c tools/rc4_benchmark.c -o rc4-benchmark.exe
./rc4-benchmark.exe
```

## Sample run

On the development machine (Windows, Zig 0.15.2, `-O2`):

```
size_bytes  iterations  seconds  throughput_MB_per_s
64          200000      0.3630   33.6
1024        20000       0.1156   168.9
65536       500         0.0861   362.8
1048576     20          0.0528   378.8
checksum: df (kept so the compiler cannot remove the work)
```

Small buffers are dominated by the 256-step key schedule in `rc4_init()`.
Numbers depend on CPU, compiler and load; use the tool on your own machine
before quoting performance. The benchmark is for curiosity, not a contract.

The benchmark prints a checksum so the compiler cannot drop the work; it does
not verify correctness (the test suite does that). It uses the default `-O2`
build, not platform-specific intrinsics.
