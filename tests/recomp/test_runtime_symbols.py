"""Test the actual export scanner without loading the Capstone translator."""
import ast
from pathlib import Path
import re
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
SOURCE = ROOT / "tools/recomp/recomp.py"
tree = ast.parse(SOURCE.read_text())
function = next(n for n in tree.body if isinstance(n, ast.FunctionDef) and n.name == "runtime_symbols")
namespace = {"re": re}
exec(compile(ast.Module(body=[function], type_ignores=[]), str(SOURCE), "exec"), namespace)
runtime_symbols = namespace["runtime_symbols"]


class RuntimeSymbolsTests(unittest.TestCase):
    def scan(self, *contents):
        with tempfile.TemporaryDirectory() as folder:
            paths = []
            for i, content in enumerate(contents):
                path = Path(folder) / ("source%d.c" % i)
                path.write_text(content)
                paths.append(path)
            return runtime_symbols(paths)

    def test_distinct_exports_preserve_return_contract(self):
        self.assertEqual(self.scan("RT_WRAP(006db500, first)\n", "RT_REPLACE(00500000, second)\nRT_IMPORT(OpenFile)\n"),
                         ({0x500000: "second"}, {"OpenFile"}, {0x6db500: "first"}))

    def test_duplicate_wrap_reports_both_sources_and_lines(self):
        with self.assertRaises(SystemExit) as caught:
            self.scan("\nRT_WRAP(006db500, team_pick_log)\n", "\n\nRT_WRAP(006db500, youth_match_team_init)\n")
        message = str(caught.exception)
        self.assertIn("Duplicate runtime symbol f_006db500", message)
        self.assertIn("source0.c:2 (RT_WRAP)", message)
        self.assertIn("source1.c:3 (RT_WRAP)", message)

    def test_wrapper_cannot_also_replace_the_original(self):
        with self.assertRaisesRegex(SystemExit, "Duplicate runtime symbol f_006db500"):
            self.scan("RT_WRAP(006db500, first)\nRT_REPLACE(006db500, second)\n")

    def test_duplicate_import_and_direct_export_rejected(self):
        with self.assertRaisesRegex(SystemExit, "Duplicate runtime symbol imp_OpenFile"):
            self.scan("RT_IMPORT(OpenFile)\n", "RT_IMPORT(OpenFile)\n")
        with self.assertRaisesRegex(SystemExit, "Duplicate runtime symbol f_006db500"):
            self.scan("RT_WRAP(006db500, first)\n", "void f_006db500(void)\n{ return; }\n")

    def test_comments_and_declarations_do_not_define_exports(self):
        self.assertEqual(self.scan("/*\nRT_WRAP(006db500, example)\n*/\n// RT_IMPORT(OpenFile)\nvoid f_006db500(void);\n  RT_WRAP(006db500, actual)\n"),
                         ({}, set(), {0x6db500: "actual"}))

    def test_comment_markers_inside_strings_do_not_hide_exports(self):
        self.assertEqual(self.scan('const char *example = "/*";\nRT_WRAP(006db500, actual)\n/* closes */\n'),
                         ({}, set(), {0x6db500: "actual"}))

    def test_all_runtime_sources_have_unique_exports(self):
        runtime = ROOT / "src/recomp_rt"
        for platform in ("posix.c", "win32.c"):
            with self.subTest(platform=platform):
                paths = sorted(runtime.glob("*.c")) + [runtime / "host" / platform] + sorted((runtime / "win").glob("*.c"))
                replaced, imports, wrapped = runtime_symbols(paths)
                self.assertGreater(len(replaced) + len(wrapped), 500)
                self.assertGreater(len(imports), 50)


if __name__ == "__main__":
    unittest.main()
