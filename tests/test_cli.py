import os
import subprocess
import tempfile
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CANDIDATES = [
    Path(os.environ["RC4_TOOL"]) if os.environ.get("RC4_TOOL") else None,
    ROOT / "out" / "rc4-tool.exe",
    ROOT / "out" / "rc4-tool",
    ROOT / "rc4-tool.exe",
    ROOT / "rc4-tool",
]
CLI = next((path for path in CANDIDATES if path is not None and path.exists()), None)


def reference_rc4(key: bytes, data: bytes, drop: int = 0) -> bytes:
    state = list(range(256))
    j = 0
    for i in range(256):
        j = (j + state[i] + key[i % len(key)]) % 256
        state[i], state[j] = state[j], state[i]
    i = j = 0

    def next_byte():
        nonlocal i, j
        i = (i + 1) % 256
        j = (j + state[i]) % 256
        state[i], state[j] = state[j], state[i]
        return state[(state[i] + state[j]) % 256]

    for _ in range(drop):
        next_byte()
    return bytes(byte ^ next_byte() for byte in data)


def run_cli(*args, stdin=None):
    kwargs = {"input": stdin} if stdin is not None else {"stdin": subprocess.DEVNULL}
    return subprocess.run(
        [str(CLI), *args],
        capture_output=True,
        check=False,
        **kwargs,
    )


@unittest.skipIf(CLI is None, "rc4-tool is not built (run scripts/check.ps1 or follow README)")
class Rc4CliTests(unittest.TestCase):
    def test_classic_vector_with_hex_options(self):
        result = run_cli("--key-hex", "4b6579", "--input-hex", "506c61696e74657874")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.decode().strip(), "bbf316e8d940af0ad3")

    def test_classic_vector_with_text_options(self):
        result = run_cli("--key-text", "Key", "--input-text", "Plaintext")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.decode().strip(), "bbf316e8d940af0ad3")

    def test_drop_matches_rfc6229_vector(self):
        result = run_cli(
            "--key-hex=0102030405",
            "--input-hex=00000000000000000000000000000000",
            "--drop=16",
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.decode().strip(), "6982944f18fc82d589c403a47a0d0919")

    def test_empty_input_outputs_empty_hex_line(self):
        result = run_cli("--key-hex", "00", "--input-hex", "")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.decode().strip(), "")

    def test_stdin_is_read_raw_and_hex_is_printed(self):
        plaintext = b"stdin payload"
        key = b"Key"
        result = run_cli("--key-hex", key.hex(), stdin=plaintext)
        self.assertEqual(result.returncode, 0, result.stderr)
        expected = reference_rc4(key, plaintext).hex()
        self.assertEqual(result.stdout.decode().strip(), expected)

    def test_file_input_and_raw_file_output(self):
        key = bytes(range(1, 18))
        payload = bytes((index * 37) & 0xFF for index in range(300))
        with tempfile.TemporaryDirectory() as directory:
            source = Path(directory) / "input.bin"
            target = Path(directory) / "output.bin"
            source.write_bytes(payload)
            result = run_cli(
                "--key-hex",
                key.hex(),
                "--input-file",
                str(source),
                "--output-file",
                str(target),
            )
            self.assertEqual(result.returncode, 0, result.stderr)
            self.assertEqual(result.stdout, b"")
            self.assertEqual(target.read_bytes(), reference_rc4(key, payload))

    def test_output_raw_writes_binary_to_stdout(self):
        key = b"\x10\x20"
        payload = b"\x00\x01\xfe\xff"
        result = run_cli(
            "--key-hex", key.hex(), "--input-hex", payload.hex(), "--output-raw"
        )
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout, reference_rc4(key, payload))

    def test_unwritable_output_file_exits_with_code_one(self):
        with tempfile.TemporaryDirectory() as directory:
            missing_parent = Path(directory) / "missing" / "output.bin"
            result = run_cli(
                "--key-hex", "00",
                "--input-hex", "00",
                "--output-file", str(missing_parent),
            )
        self.assertEqual(result.returncode, 1)
        self.assertIn(b"Could not open output file", result.stderr)

    def test_encrypt_then_decrypt_round_trip(self):
        key = b"round trip key"
        payload = b"hello, rc4" * 10
        encrypted = run_cli(
            "--key-hex", key.hex(), "--input-text", payload.decode(), "--output-raw"
        )
        self.assertEqual(encrypted.returncode, 0, encrypted.stderr)
        decrypted = run_cli("--key-hex", key.hex(), "--output-raw", stdin=encrypted.stdout)
        self.assertEqual(decrypted.returncode, 0, decrypted.stderr)
        self.assertEqual(decrypted.stdout, payload)

    def test_help_and_version_succeed(self):
        help_result = run_cli("--help")
        self.assertEqual(help_result.returncode, 0)
        self.assertIn(b"WARNING: RC4 is cryptographically broken", help_result.stdout)
        self.assertIn(b"--self-test", help_result.stdout)
        version_result = run_cli("--version")
        self.assertEqual(version_result.returncode, 0)
        self.assertIn(b"rc4-tool", version_result.stdout)

    def test_self_test_succeeds(self):
        result = run_cli("--self-test")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertIn(b"self-test: OK", result.stdout)
        self.assertIn(b"2 vectors", result.stdout)

    def test_upper_flag_prints_uppercase_hex(self):
        result = run_cli("--key-text", "Key", "--input-text", "Plaintext", "--upper")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.decode().strip(), "BBF316E8D940AF0AD3")

    def test_key_can_be_read_from_a_binary_file(self):
        with tempfile.TemporaryDirectory() as directory:
            key_path = Path(directory) / "key.bin"
            key_path.write_bytes(b"Key")
            result = run_cli("--key-file", str(key_path), "--input-hex", "506c61696e74657874")
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stdout.decode().strip(), "bbf316e8d940af0ad3")

    def test_usage_errors_exit_with_code_two(self):
        cases = [
            [],
            ["--key-hex", "0"],
            ["--key-hex", "zz"],
            ["--key-hex", "00", "--input-hex", "0"],
            ["--key-hex", "00", "--input-hex", "zz"],
            ["--key-hex", "00", "--input-hex", "", "--drop", "-1"],
            ["--key-hex", "00", "--input-hex", "", "--drop", "abc"],
            ["--key-hex", "00", "--input-hex", "", "--drop", "99999999999999999999999999999999"],
            ["--key-hex", "00", "--input-hex", "", "--bogus"],
            ["--key-hex"],
            ["--key-hex", "00", "--key-text", "x", "--input-hex", ""],
            ["--key-hex", "00", "--key-file", "x", "--input-hex", ""],
            ["--key-hex", "00", "--input-hex", "", "--input-text", "x"],
            ["--key-hex", "00", "--input-hex", "", "--drop", "1", "--drop", "2"],
        ]
        for args in cases:
            with self.subTest(args=args):
                result = run_cli(*args)
                self.assertEqual(result.returncode, 2, result.stderr)

    def test_invalid_key_and_missing_file_exit_with_code_one(self):
        empty_key = run_cli("--key-text", "", "--input-hex", "")
        self.assertEqual(empty_key.returncode, 1)
        self.assertIn(b"key length", empty_key.stderr)

        long_key = run_cli("--key-text", "k" * 257, "--input-hex", "")
        self.assertEqual(long_key.returncode, 1)

        missing = run_cli("--key-hex", "00", "--input-file", "does-not-exist.bin")
        self.assertEqual(missing.returncode, 1)
        self.assertIn(b"Could not open input file", missing.stderr)

        missing_key = run_cli("--key-file", "missing-key.bin", "--input-hex", "")
        self.assertEqual(missing_key.returncode, 1)
        self.assertIn(b"Could not open key file", missing_key.stderr)


if __name__ == "__main__":
    unittest.main()
