import importlib.util
import pathlib
import unittest

PATH = pathlib.Path(__file__).resolve().parents[1] / "tools/native_title_metadata.py"
SPEC = importlib.util.spec_from_file_location("native_title_metadata", PATH)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class NativeTitleMetadataTests(unittest.TestCase):
    def test_isolated_default_budget(self):
        value = MODULE.metadata("PPSA99276")
        self.assertEqual(value["titleId"], "PPSA99276")
        self.assertEqual(value["conceptId"], "99276")
        self.assertRegex(value["contentId"], r"^UP9000-PPSA99276_00-[A-Z0-9]{16}$")
        self.assertEqual(value["attribute3"], 0)
        self.assertNotIn("kernel", value)

    def test_performance_title_is_independent(self):
        value = MODULE.metadata("PPSA99278")
        self.assertEqual(value["contentVersion"], "01.000.010")
        self.assertEqual(value["localizedParameters"]["en-US"]["titleName"], "PS5-UFG Performance")
        self.assertNotIn("kernel", value)
        self.assertEqual(value["attribute3"], 0)

    def test_continuous_title(self):
        value = MODULE.metadata("PPSA99279")
        self.assertEqual(value["contentVersion"], "01.000.011")
        self.assertEqual(value["localizedParameters"]["en-US"]["titleName"], "PS5-UFG Continuous")
        self.assertEqual(value["attribute3"], 0)
        self.assertNotIn("kernel", value)

    def test_compatibility_title(self):
        value = MODULE.metadata("PPSA99280")
        self.assertEqual(value["contentVersion"], "01.000.012")
        self.assertEqual(value["localizedParameters"]["en-US"]["titleName"], "PS5-UFG Compatibility")
        self.assertEqual(value["attribute3"], 0)
        self.assertNotIn("kernel", value)

    def test_reject_known_upstream_titles(self):
        for title in MODULE.RESERVED:
            with self.subTest(title=title), self.assertRaises(ValueError):
                MODULE.metadata(title)

    def test_reject_commercial_and_malformed_ids(self):
        for title in ("PPSA08330", "PPSA04029", "../PPSA99276", "PPSA992760", "PPSA9927X"):
            with self.subTest(title=title), self.assertRaises(ValueError):
                MODULE.metadata(title)


if __name__ == "__main__":
    unittest.main()
