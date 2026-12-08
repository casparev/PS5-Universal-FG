import struct
import tempfile
import unittest
from pathlib import Path
from urllib.parse import unquote

from tools import ufg_collect_evidence as collector


TITLE = "PPSA99288"
PREFIX = f"{TITLE}-1796728219-0"
START = b"START session=1 mode=LSFG scene=DUSK next_frame_id=1\n"
STOP = (b"UFG_CONTINUOUS_STOP session=1 real=30 generated=30 total_sub_s=60.000 "
        b"scene=DUSK reason=CIRCLE frame_id_first=1 frame_id_last=60 frame_order=O_L\n")


def results_bmp():
    header = bytearray(54)
    header[:2] = b"BM"
    struct.pack_into("<I4xIIiiHHI", header, 2, collector.BMP_SIZE, 54, 40, 1280, 720, 1, 24, 0)
    return bytes(header) + bytes(collector.BMP_SIZE - len(header))


class ReadOnlyBFpilot:
    def __init__(self):
        self.files = {
            f"{PREFIX}.log": START,
            f"{PREFIX}-results-1.bmp": b"partial",
            "Lossless.dll": b"ignored",
            "PPSA99287-1796728219-0.log": b"other title",
            f"{PREFIX}-results-2.bmp/../../../outside": b"invalid path",
        }
        self.downloads = []

    def request(self, method, uri, **options):
        assert method == "GET"
        if uri.startswith("/api/fs/list?"):
            return {"path": collector.EVIDENCE_DIR, "entries": [
                {"name": name, "size": len(data), "dir": False} for name, data in self.files.items()
            ]}
        name = unquote(uri).removeprefix("/fs" + collector.EVIDENCE_DIR + "/")
        self.downloads.append(name)
        return self.files[name]


class EvidenceTests(unittest.TestCase):
    def test_complete_visual_and_append_only_log(self):
        client = ReadOnlyBFpilot()
        log = f"{PREFIX}.log"
        image = f"{PREFIX}-results-1.bmp"
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            self.assertEqual(collector.collect(client, TITLE, output), (1, 1))
            self.assertEqual(client.downloads, [log])
            report = output / f"{PREFIX}-report.md"
            self.assertIn("Segments without a stop record: 1.", report.read_text(encoding="utf-8"))
            client.files[log] += STOP + b"START sess"
            client.files[image] = results_bmp()
            self.assertEqual(collector.collect(client, TITLE, output), (2, 2))
            self.assertEqual((output / log).read_bytes(), START + STOP)
            self.assertIn("through ID 60 are contiguous", report.read_text(encoding="utf-8"))
            self.assertIn(image, report.read_text(encoding="utf-8"))
            client.downloads.clear()
            self.assertEqual(collector.collect(client, TITLE, output), (2, 0))
            self.assertEqual(client.downloads, [log])

            client.files[log] = START
            with self.assertRaisesRegex(ValueError, "no longer extends"):
                collector.collect(client, TITLE, output)
            self.assertEqual((output / log).read_bytes(), START + STOP)

    def test_rejects_complete_length_image_with_invalid_header(self):
        client = ReadOnlyBFpilot()
        image = f"{PREFIX}-results-1.bmp"
        client.files[image] = bytes(collector.BMP_SIZE)
        with tempfile.TemporaryDirectory() as directory:
            output = Path(directory)
            with self.assertRaisesRegex(ValueError, "Invalid 1280x720"):
                collector.collect(client, TITLE, output)
            self.assertFalse((output / image).exists())
