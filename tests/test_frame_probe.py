import unittest
from tools.frame_probe import analyze


class ProbeTests(unittest.TestCase):
    def setUp(self):
        self.frames = [i*1000/30 for i in range(121)]

    def test_stable_30_to_60(self):
        r = analyze(self.frames, 3840, 2160)
        self.assertEqual(r['native_fps'], 30)
        self.assertEqual(r['target_fps'], 60)
        self.assertTrue(r['timing_candidate'])
        self.assertFalse(r['activation_allowed'])
        self.assertEqual(r['three_rgba8_images_bytes'], 99532800)

    def test_120hz_x2(self):
        self.assertTrue(analyze(self.frames, 1920, 1080, refresh=120)['timing_candidate'])

    def test_90fps_on_120hz_fixed(self):
        self.assertFalse(analyze(self.frames, 1920, 1080, refresh=120, multiplier=3)['refresh_compatible'])

    def test_insufficient_refresh(self):
        self.assertFalse(analyze(self.frames, 1920, 1080, refresh=30)['timing_candidate'])

    def test_stutter(self):
        frames = [i*50 for i in range(121)]
        self.assertFalse(analyze(frames, 1920, 1080)['timing_candidate'])

    def test_invalid_trace(self):
        for frames in ([0, 1, 1], [0, 1, float('nan')], [0, 1]):
            with self.assertRaises(ValueError):
                analyze(frames, 1920, 1080)


if __name__ == '__main__':
    unittest.main()
