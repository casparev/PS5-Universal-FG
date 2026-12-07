import hashlib
import importlib.util
import io
import json
import pathlib
import tempfile
import unittest
import zipfile
from urllib.parse import parse_qs, urlsplit, unquote

spec = importlib.util.spec_from_file_location("transfer", pathlib.Path(__file__).resolve().parents[1] / "tools/ufg_transfer.py")
m = importlib.util.module_from_spec(spec)
spec.loader.exec_module(m)


def sample(corrupt=False):
    root = "PPSA99276/"
    files = {"eboot.bin": b"test", "sce_module/libc.prx": b"lib",
             "sce_sys/icon0.png": b"icon", "sce_sys/param.json": json.dumps(
                 {"titleId": "PPSA99276", "localizedParameters": {"en-US": {"titleName": "PS5-UFG Compute"}}}).encode()}
    manifest = "".join(hashlib.sha256(v).hexdigest() + "  ./" + k + "\n" for k,v in files.items())
    buf = io.BytesIO()
    with zipfile.ZipFile(buf, "w") as z:
        for k,v in files.items():
            z.writestr(root+k, b"wrong" if corrupt and k=="eboot.bin" else v)
        z.writestr(root+"SHA256SUMS", manifest)
    return zipfile.ZipFile(buf)


class Mock(m.BFpilot):
    def __init__(self):
        self.items = {m.PARENT: (True, 0o755, b"")}
        self.uploads = []
        self.ignore_chmod = False
        self.legacy = False

    def request(self, method, path, body=None, ctype=None, missing=False, raw=False):
        url = urlsplit(path)
        q = parse_qs(url.query)
        if url.path == "/api/fs/stat":
            p = q["path"][0]
            if p not in self.items and missing:
                return None
            directory, mode, data = self.items[p]
            info = {"ok": True, "path": p, "dir": directory, "mode": mode, "size": len(data)}
            if not self.legacy:
                info["remote"] = False
            return info
        if url.path == "/api/fs/list":
            p = q["path"][0]
            return {"ok": True, "path": p, "entries": [k for k in self.items if k.startswith(p + "/")]}
        if url.path == "/api/fs/mkdir":
            self.items[q["path"][0]] = (True, 0o777, b"")
        elif url.path == "/api/fs/upload":
            p = q["path"][0] + "/" + q["filename"][0]
            self.items[p] = (False, 0o666, body)
            self.uploads.append(p)
        elif url.path == "/api/fs/chmod":
            if method != "GET":
                raise AssertionError("legacy chmod requires GET")
            p = q["path"][0]
            d, mode, data = self.items[p]
            if not self.ignore_chmod:
                self.items[p] = (d, int(q["mode"][0], 8), data)
        elif url.path.startswith("/fs/"):
            return self.items[unquote(url.path[3:])][2]
        else:
            raise AssertionError(path)
        return {"ok": True}


class TransferTests(unittest.TestCase):
    def test_auto_modes_and_metadata_last(self):
        client = Mock()
        with sample() as z:
            m.deploy(client, *m.plan(z))
        root = m.PARENT + "/PPSA99276"
        self.assertEqual(client.items[root+"/eboot.bin"][1], 0o755)
        self.assertEqual(client.items[root+"/sce_module/libc.prx"][1], 0o755)
        self.assertEqual(client.items[root+"/sce_sys/icon0.png"][1], 0o644)
        self.assertTrue(client.uploads[-1].endswith("/param.json"))

    def test_no_overwrite(self):
        client = Mock()
        client.items[m.PARENT+"/PPSA99276"] = (True, 0o755, b"")
        with sample() as z, self.assertRaises(RuntimeError):
            m.deploy(client, *m.plan(z))
        self.assertEqual(client.uploads, [])

    def test_chmod_failure_stops(self):
        client = Mock()
        client.ignore_chmod = True
        with sample() as z, self.assertRaises(RuntimeError):
            m.deploy(client, *m.plan(z))
        self.assertEqual(client.uploads, [])

    def test_legacy_empty_root_resume(self):
        client = Mock()
        client.legacy = True
        root = m.PARENT+"/PPSA99276"
        client.items[root] = (True, 0o777, b"")
        with sample() as z:
            m.deploy(client, *m.plan(z), resume_empty=True)
        self.assertEqual(client.items[root+"/eboot.bin"][1], 0o755)
        self.assertEqual(client.items[root][1], 0o755)

    def test_resume_nonempty_refused(self):
        client = Mock()
        root = m.PARENT+"/PPSA99276"
        client.items[root] = (True, 0o755, b"")
        client.items[root+"/unrelated"] = (False, 0o644, b"keep")
        with sample() as z, self.assertRaises(RuntimeError):
            m.deploy(client, *m.plan(z), resume_empty=True)
        self.assertEqual(client.items[root+"/unrelated"][2], b"keep")
        self.assertEqual(client.uploads, [])

    def test_release_default_archive(self):
        directory = pathlib.Path("/example")
        self.assertEqual(m.archive_path(None, "PPSA99280", directory),
                         directory / "PS5-UFG-PPSA99280.zip")
        with self.assertRaises(ValueError):
            m.archive_path(None, None, directory)

    def test_release_binding(self):
        with tempfile.TemporaryDirectory() as d:
            path = pathlib.Path(d) / "sample.zip"
            with sample() as z:
                path.write_bytes(z.fp.getvalue())
            digest = hashlib.sha256(path.read_bytes()).hexdigest()
            self.assertEqual(m.verified_plan(path, "PPSA99276", digest)[0], "PPSA99276")
            with self.assertRaises(ValueError):
                m.verified_plan(path, "PPSA99280", digest)
            with self.assertRaises(ValueError):
                m.verified_plan(path, "PPSA99276", "0"*64)

    def test_bad_checksum_rejected(self):
        with sample(corrupt=True) as z, self.assertRaises(ValueError):
            m.plan(z)


if __name__ == "__main__":
    unittest.main()
