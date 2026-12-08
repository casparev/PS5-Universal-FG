import unittest
from tools.ufg_native_clip_watch import classify, snapshot


def s(t, **files):
    return {'elapsed_s': t, 'files': files}


class ClipWatch(unittest.TestCase):
    def test_growth(self):
        self.assertEqual(classify([s(0), s(2, clip=10), s(3, clip=20), s(5, clip=30)], 1, 4)['status'], 'GROWTH_OBSERVED_DURING_WINDOW')

    def test_post_stop(self):
        self.assertEqual(classify([s(0), s(2), s(3), s(5, clip=30)], 1, 4)['status'], 'FILE_FIRST_OBSERVED_AFTER_WINDOW')

    def test_existing_ignored(self):
        self.assertEqual(classify([s(0, old=1), s(2, old=10), s(3, old=20), s(5, old=30)], 1, 4)['status'], 'NO_NEW_FILE_OBSERVED')

    def test_ambiguity(self):
        self.assertEqual(classify([s(0), s(2, a=10), s(3, b=20), s(5, a=30)], 1, 4)['status'], 'AMBIGUOUS_MULTIPLE_FILES')

    def test_shrink(self):
        self.assertEqual(classify([s(0), s(2, clip=10), s(3, clip=2), s(5, clip=30)], 1, 4)['status'], 'UNSTABLE_FILE_IDENTITY')

    def test_missing_and_error(self):
        self.assertEqual(classify([s(0), s(2), {'elapsed_s': 3, 'error': 'OSError'}, s(5)], 1, 4)['status'], 'INSUFFICIENT_OBSERVATION')
        self.assertEqual(classify([s(2), s(3), s(5)], 1, 4)['status'], 'INSUFFICIENT_OBSERVATION')

    def test_boundary(self):
        crossed = {**s(3, clip=20), "complete_s": 4.1}
        self.assertEqual(classify([s(0), s(2, clip=10), crossed, s(5, clip=30)], 1, 4)['status'], 'INSUFFICIENT_OBSERVATION')

    def test_static(self):
        self.assertEqual(classify([s(0), s(2, clip=10), s(3, clip=10), s(5, clip=30)], 1, 4)['status'], 'FILE_VISIBLE_NO_GROWTH_OBSERVED')

    def test_read_only_snapshot(self):
        class Client:
            def request(self, method, uri, **kwargs):
                assert method == 'GET' and uri.startswith('/api/fs/list?')
                return {'path': '/owner/captures', 'entries': [{'name': 'x.webm', 'dir': False, 'size': 25}, {'name': 'x.dat', 'dir': False, 'size': 2}]}
        self.assertEqual(snapshot(Client(), '/owner/captures'), {'x.webm': 25})
        with self.assertRaises(ValueError):
            snapshot(Client(), '/owner/../captures')


if __name__ == '__main__':
    unittest.main()
