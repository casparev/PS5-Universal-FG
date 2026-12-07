import importlib.util
import pathlib
import tempfile
import unittest

PATH = pathlib.Path(__file__).resolve().parents[1] / "tools/mesa_weak_dispatch.py"
SPEC = importlib.util.spec_from_file_location("mesa_weak_dispatch", PATH)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)

BEFORE = """  1: 0000000000000000 0 FUNC WEAK DEFAULT UND radv_EnumeratePhysicalDevices
  2: 0000000000000000 0 FUNC GLOBAL DEFAULT UND radv_Required
  3: 0000000000000000 0 FUNC WEAK DEFAULT UND sdk_optional
  4: 0000000000000000 0 FUNC GLOBAL DEFAULT UND required
"""
AFTER = "\n".join(BEFORE.splitlines()[1:])


class MesaWeakDispatchTests(unittest.TestCase):
    def test_only_weak_generated_entries(self):
        names = MODULE.optional_symbols(BEFORE, {"radv_EnumeratePhysicalDevices", "radv_Required"})
        self.assertEqual(names, ["radv_EnumeratePhysicalDevices"])
        self.assertIn(".hidden radv_EnumeratePhysicalDevices", MODULE.emit_assembly(names))
        MODULE.verify(BEFORE, AFTER, names)

    def test_reject_required_symbol_change(self):
        with self.assertRaises(ValueError):
            MODULE.verify(BEFORE, AFTER, ["radv_Required"])
        with self.assertRaises(ValueError):
            MODULE.verify(BEFORE, "", ["radv_EnumeratePhysicalDevices"])

    def test_generated_tables_only(self):
        with tempfile.TemporaryDirectory() as directory:
            p = pathlib.Path(directory)
            (p / "radv_entrypoints.c").write_text(
                "/* Weak aliases for all potential implementations */\n"
                "  .EnumeratePhysicalDevices = radv_EnumeratePhysicalDevices,\n"
            )
            (p / "other_entrypoints.c").write_text(" .Optional = sdk_optional,\n")
            self.assertEqual(MODULE.generated_entries(p), {"radv_EnumeratePhysicalDevices"})


if __name__ == "__main__":
    unittest.main()
