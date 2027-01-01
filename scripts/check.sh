#!/usr/bin/env sh
# Compile and run the C tests, the demo, the CLI and the Python CLI tests.
set -eu

root=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
out="$root/out"
mkdir -p "$out"

if [ -n "${CC:-}" ]; then
    compiler="$CC"
else
    compiler=""
    for candidate in cc gcc clang zig; do
        if command -v "$candidate" >/dev/null 2>&1; then
            compiler="$candidate"
            break
        fi
    done
fi
if [ -z "$compiler" ]; then
    echo "No C compiler found. Set CC (for example CC=/path/to/zig) and retry." >&2
    exit 1
fi

if [ "$(basename "$compiler")" = "zig" ]; then
    set -- "$compiler" cc
else
    set -- "$compiler"
fi

common="-std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -I$root/include"

# shellcheck disable=SC2086
"$@" $common "$root/src/rc4.c" "$root/tests/test_rc4.c" -o "$out/rc4-test"
"$out/rc4-test"

# shellcheck disable=SC2086
"$@" $common "$root/Main.c" "$root/src/rc4.c" -o "$out/rc4-demo"
"$out/rc4-demo"

# shellcheck disable=SC2086
"$@" $common "$root/src/rc4.c" "$root/examples/roundtrip.c" -o "$out/example-roundtrip"
"$out/example-roundtrip" "check script"

# shellcheck disable=SC2086
"$@" $common "$root/src/rc4.c" "$root/examples/chunks.c" -o "$out/example-chunks"
"$out/example-chunks"

# shellcheck disable=SC2086
"$@" $common "$root/src/rc4.c" "$root/tools/rc4_cli.c" -o "$out/rc4-tool"

if command -v python3 >/dev/null 2>&1; then
    cd "$root"
    RC4_TOOL="$out/rc4-tool" python3 -m unittest discover -s tests -t .
elif command -v python >/dev/null 2>&1; then
    cd "$root"
    RC4_TOOL="$out/rc4-tool" python -m unittest discover -s tests -t .
else
    echo "Python was not found; C tests and the demo passed, CLI Python tests skipped." >&2
fi

echo "All checks passed."
