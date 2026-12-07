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

    def sequence(self, s, count=120, bad_first=False, total=240):
        self.feed(s, "UFG_NATIVE_BEGIN v0.9")
        for i in range(count):
            self.feed(s, "device=RADV size=2560x1440 allocation_bytes=44236800 dispatch_ms=2.3 mismatch_pixels=" + str(int(bad_first and i == 0)))
        self.feed(s, "UFG_SEQUENCE_METRICS pairs=120 generated=120 mean_ms=2.3 p95_ms=2.5 max_ms=3.0 over_16_67=0 over_33_33=0")
        self.feed(s, f"UFG_PRESENT_SUBMITTED real=120 generated=120 total={total} refresh_millihz=59940")
        self.feed(s, "UFG_PRESENT_WALL elapsed_s=4.2 submitted_per_s=57.143 (not measured scanout)")
        self.feed(s, "UFG_NATIVE_SEQUENCE_OK (present submitted, not measured scanout)")
        self.feed(s, "exit status 0: asking the shell to close the title")

    def test_sequence_full(self):
        s = MODULE.Session()
        self.sequence(s)
        self.assertEqual(s.verdict(), "SEQUENCE_SUBMITTED_EXIT_REQUESTED")

    def test_sequence_missing_pair_or_present(self):
        s = MODULE.Session()
        self.sequence(s, count=119)
        self.assertEqual(s.verdict(), "INCOMPLETE")
        self.sequence(s, total=239)
        self.assertEqual(s.verdict(), "INCOMPLETE")

    def test_sequence_first_pixel_error_not_erased(self):
        s = MODULE.Session()
        self.sequence(s, bad_first=True)
        self.assertEqual(s.verdict(), "FAIL")

    def test_v010_results_without_exit_claim(self):
        s = MODULE.Session()
        self.feed(s, "UFG_NATIVE_BEGIN v0.10")
        self.feed(s, "UFG_SEQUENCE_METRICS pairs=120 generated=120 mean_ms=0.24 p95_ms=0.25 max_ms=0.33 over_16_67=0 over_33_33=0")
        self.feed(s, "UFG_PRESENT_SUBMITTED real=120 generated=120 total=240 refresh_millihz=59940")
        self.feed(s, "UFG_PRESENT_WALL elapsed_s=4.0 submitted_per_s=60.000 (not measured scanout)")
        self.feed(s, "UFG_NATIVE_SEQUENCE_OK")
        self.feed(s, "UFG_HUD_SUMMARY validated=120 mismatch_pixels=0 real=120 generated=120 total=240 elapsed_s=4.0")
        self.assertEqual(s.verdict(), "INCOMPLETE")
        self.feed(s, "UFG_RESULTS_READY manual_close_from_ps_menu")
        self.assertEqual(s.verdict(), "RESULTS_READY_MANUAL_CLOSE")
        self.assertIsNone(s.exit_status)


if __name__ == "__main__":
    unittest.main()
