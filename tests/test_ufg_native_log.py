import importlib.util
import pathlib
import unittest

PATH = pathlib.Path(__file__).resolve().parents[1] / "tools/ufg_native_log.py"
SPEC = importlib.util.spec_from_file_location("ufg_native_log", PATH)
MODULE = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(MODULE)


class NativeLogTests(unittest.TestCase):
    def feed(self, session, line):
        return session.feed("[PS5-UFG] " + line)

    def test_complete_run(self):
        s = MODULE.Session()
        self.assertIsNone(self.feed(s, "UFG_NATIVE_COMPUTE_OK"))
        self.feed(s, "UFG_NATIVE_BEGIN v0.7")
        self.feed(s, "device=RADV size=2560x1440 allocation_bytes=44236800 dispatch_ms=2.3 mismatch_pixels=0")
        self.feed(s, "UFG_NATIVE_COMPUTE_OK (offscreen, not presentation)")
        self.feed(s, "UFG_NOTIFY_RC=0x00000000")
        self.assertEqual(s.verdict(), "INCOMPLETE")
        self.feed(s, "exit status 0: asking the shell to close the title")
        self.assertEqual(s.verdict(), "COMPUTE_OK_EXIT_REQUESTED")

    def test_failure_and_missing_metrics(self):
        s = MODULE.Session()
        self.feed(s, "UFG_NATIVE_BEGIN v0.7")
        self.feed(s, "UFG_NATIVE_COMPUTE_OK")
        self.feed(s, "exit status 0: asking the shell to close the title")
        self.assertEqual(s.verdict(), "INCOMPLETE")
        self.feed(s, "UFG_NATIVE_BEGIN v0.7")
        self.feed(s, "device=RADV size=2560x1440 allocation_bytes=44236800 dispatch_ms=2.3 mismatch_pixels=1")
        self.assertEqual(s.verdict(), "FAIL")

    def test_ignore_unrelated_and_reset(self):
        s = MODULE.Session()
        self.assertIsNone(s.feed("other title private data"))
        self.feed(s, "UFG_NATIVE_BEGIN v0.7")
        self.feed(s, "UFG_NATIVE_FAIL compute_probe")
        self.assertEqual(s.verdict(), "FAIL")
        self.feed(s, "UFG_NATIVE_BEGIN v0.7")
        self.assertEqual(s.verdict(), "INCOMPLETE")


if __name__ == "__main__":
    unittest.main()
