import os
import struct
import subprocess
import tempfile
import unittest
from pathlib import Path


VALID = Path(os.environ["BYTECODE_DIR"])


def dump(path):
    return subprocess.run([os.environ["DUMPER"], path], capture_output=True, text=True, check=False)


class DumperTest(unittest.TestCase):
    def listing(self, path):
        result = dump(path)
        self.assertEqual(result.returncode, 0, result.stderr)
        self.assertEqual(result.stderr, "")
        return result.stdout

    def test_dumps_every_valid_module(self):
        modules = sorted(VALID.rglob("*.bc"))
        self.assertTrue(modules, f"Empty bytecode corpus: {VALID}")
        for path in modules:
            with self.subTest(module=path.relative_to(VALID)):
                self.assertTrue(self.listing(path).endswith("\tEOF\n"), "Incomplete code listing")

    def test_reports_invalid_file_on_stderr(self):
        result = dump(Path("/dev/null"))
        self.assertEqual(result.returncode, 1)
        self.assertEqual(result.stdout, "")
        self.assertEqual("At /dev/null file offset 0x00000000\nBytecode error: truncated bytecode header\n", result.stderr)

    def test_delayed_target_reports_jump_before_later_line(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "Bad.bc"
            header = struct.pack("<4s5i", b"LaMa", 1, 0, 0, 0, 0)
            code = (struct.pack("<Bii", 0x52, 0, 0) + struct.pack("<Bi", 0x5b, 3)
                    + struct.pack("<Bi", 0x15, 1) + struct.pack("<Bi", 0x5b, 9) + bytes([0x16, 0xff]))
            path.write_bytes(header + code)
            path.with_suffix(".lama").write_text("one\ntwo\nthree\n")
            reason = "Bytecode error: target 0x00000001 is not an instruction boundary\n"
            result = dump(path)
            self.assertEqual((result.returncode, result.stdout), (1, ""))
            self.assertEqual(result.stderr, "At Bad.lama:3, in Bad.__entry_point\n" + reason)
            debug = subprocess.run([os.environ["DUMPER"], "--debug", path], capture_output=True, text=True)
            self.assertEqual((debug.returncode, debug.stdout), (1, ""))
            self.assertEqual(debug.stderr, f"At {path.with_suffix('.lama')}:3, in Bad.__entry_point\n"
                                          "At distribution-bytecode offset 0x0000000e\n" + reason)

    def test_missing_eof_preserves_function_without_reusing_last_line(self):
        with tempfile.TemporaryDirectory() as directory:
            path = Path(directory) / "Eof.bc"
            header = struct.pack("<4s5i", b"LaMa", 1, 0, 0, 0, 0)
            # BEGIN, LINE 3, CONST -1 (the final 0xff belongs to the operand).
            path.write_bytes(header + struct.pack("<BiiBiBi", 0x52, 0, 0, 0x5b, 3, 0x10, -1))
            path.with_suffix(".lama").write_text("one\ntwo\nthree\n")
            result = dump(path)
            self.assertEqual((result.returncode, result.stdout), (1, ""))
            self.assertEqual(result.stderr, "At Eof.bc 0x00000013, in Eof.__entry_point\n"
                                            "Bytecode error: missing EOF instruction\n")

    def test_decodes_arithmetic_in_expression_order(self):
        listing = self.listing(VALID / "examples/02-arithmetic/Arithmetic.bc")
        operations = [line.split("\t")[1:] for line in listing.splitlines() if line.startswith("0x")]
        arithmetic = [op for op in operations if op[0] in {"CONST", "ADD", "SUB", "MUL"}]
        self.assertEqual(arithmetic, [
            ["CONST", "2"], ["CONST", "3"], ["ADD"],
            ["CONST", "10"], ["CONST", "4"], ["SUB"], ["MUL"],
        ])

    def test_nested_closures_resolve_to_entries_with_matching_captures(self):
        lines = self.listing(VALID / "lama/cases/nested-captures/NestedCaptures.bc").splitlines()
        closures = [line.split() for line in lines if "\tCLOSURE\t" in line]
        self.assertCountEqual([line[3:] for line in closures], [["1", "LOC", "0"], ["2", "CLO", "0", "ARG", "0"]])
        for _, _, target, count, *_ in closures:
            with self.subTest(target=target):
                self.assertIn(f"{target}:\tBEGIN_CLOSURE\t1 0 {count}", lines)

    def test_resolves_string_suffix(self):
        listing = self.listing(VALID / "bytecode/string-table-suffix.bc")
        self.assertIn('\tSTRING\t"lama"\n', listing)

    def test_external_global_lookup_and_escaped_string_literal(self):
        listing = self.listing(VALID / "bytecode/external-global.bc")
        self.assertIn('\tSTRING\t"\\n"\n', listing)
        self.assertIn('\tLD_GLO\textern "sysargs"\n', listing)


if __name__ == "__main__":
    unittest.main()
