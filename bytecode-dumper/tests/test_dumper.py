import os
import subprocess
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
        self.assertIn("/dev/null: truncated bytecode header", result.stderr)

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
