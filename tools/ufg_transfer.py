#!/usr/bin/env python3
"""Upload a verified UFG title and normalize its modes on PS5 using BFpilot.
Only a fresh /data/homebrew/PPSA99xxx folder; never overwrite or delete.
Run from a-Shell on the same LAN, with BFpilot active and games closed.
"""
import argparse
import hashlib
import http.client
import json
import re
import stat
import zipfile
from pathlib import Path, PurePosixPath
from urllib.parse import quote, urlencode

TITLE = re.compile(r"PPSA99[0-9]{3}")
LIMIT = 128 * 1024 * 1024
PARENT = "/data/homebrew"
PS5_HOST = "192.168.1.15"
# Filled by the private bundle builder; the repository copy stays generic.
EXPECTED_TITLE = None
EXPECTED_SHA256 = None


def plan(archive):
    files, dirs = {}, set()
    total = 0
    for member in archive.infolist():
        name = member.filename.rstrip("/")
        p = PurePosixPath(name)
        if not p.parts or not TITLE.fullmatch(p.parts[0]) or name != str(p) or ".." in p.parts or "\\" in name:
            raise ValueError("unexpected archive path: " + name)
        if name in files or (name in dirs and not member.is_dir()):
            raise ValueError("duplicate or conflicting path: " + name)
        mode = member.external_attr >> 16
        if stat.S_IFMT(mode) not in (0, stat.S_IFDIR if member.is_dir() else stat.S_IFREG):
            raise ValueError("nonregular archive member")
        dirs.update(str(parent) for parent in p.parents if str(parent) != ".")
        if member.is_dir():
            dirs.add(name)
            continue
        total += member.file_size
        if total > LIMIT:
            raise ValueError("title archive exceeds 128 MiB")
        files[name] = archive.read(member)
    roots = {p.split("/")[0] for p in set(files) | dirs}
    if len(roots) != 1:
        raise ValueError("expected exactly one title")
    root = roots.pop()
    required = ("eboot.bin", "sce_module/libc.prx", "sce_sys/icon0.png",
                "sce_sys/param.json", "SHA256SUMS")
    if any(root + "/" + p not in files for p in required):
        raise ValueError("missing title files")
    meta = json.loads(files[root + "/sce_sys/param.json"])
    if meta.get("titleId") != root or not meta["localizedParameters"]["en-US"]["titleName"].startswith("PS5-UFG"):
        raise ValueError("not a UFG title")
    manifest = {}
    for line in files[root + "/SHA256SUMS"].decode("utf-8").splitlines():
        digest, rel = line.split(maxsplit=1)
        rel = rel.removeprefix("*").removeprefix("./")
        name = root + "/" + rel
        if not re.fullmatch(r"[a-f0-9]{64}", digest) or name in manifest:
            raise ValueError("bad SHA256SUMS")
        manifest[name] = digest
    if set(manifest) != set(files) - {root + "/SHA256SUMS"}:
        raise ValueError("manifest coverage differs from archive")
    for name, digest in manifest.items():
        if hashlib.sha256(files[name]).hexdigest() != digest:
            raise ValueError("checksum mismatch: " + name)
    # Registration metadata arrives only after all other files are verified.
    order = sorted(files, key=lambda x: (x.endswith("/sce_sys/param.json"), x))
    return root, sorted(dirs, key=lambda x: (x.count("/"), x)), [(p, files[p], 0o755 if p.endswith(("/eboot.bin", ".prx", ".self", ".sprx")) else 0o644) for p in order]


class BFpilot:
    def __init__(self, port, timeout=90):
        self.port = port
        self.timeout = timeout

    def request(self, method, path, body=None, ctype=None, missing=False, raw=False, max_bytes=None):
        conn = http.client.HTTPConnection(PS5_HOST, self.port, timeout=self.timeout)
        try:
            headers = {"Content-Type": ctype} if ctype else {}
            conn.request(method, path, body=body, headers=headers)
            response = conn.getresponse()
            read_limit = LIMIT + 1 if raw else 65537
            data = response.read(read_limit if max_bytes is None else max_bytes + 1)
            if missing and response.status == 404:
                return None
            if response.status != 200:
                raise RuntimeError(f"HTTP {response.status}: {path}: {data[:200]!r}")
            if max_bytes is not None and len(data) > max_bytes:
                raise ValueError(f"BFpilot response exceeds {max_bytes} bytes: {path}")
            if raw:
                return data
            result = json.loads(data)
            if result.get("ok") is not True:
                raise RuntimeError(f"BFpilot: {result}")
            return result
        finally:
            conn.close()

    def info(self, path, missing=False):
        return self.request("GET", "/api/fs/stat?" + urlencode({"path": path}), missing=missing)

    def verify_mode(self, path, directory, mode, size=None):
        info = self.info(path)
        if info.get("path") != path or info.get("remote", False) is not False or info.get("dir") is not directory:
            raise RuntimeError("unexpected stat: " + path + " " + repr(info))
        if size is not None and info.get("size") != size:
            raise RuntimeError("wrong file size: " + path)
        if info.get("mode") != mode:
            query = urlencode({"path": path, "mode": format(mode, "o"), "recursive": "0"})
            self.request("GET", "/api/fs/chmod?" + query)
            info = self.info(path)
            if info.get("path") != path or info.get("remote", False) is not False or info.get("mode") != mode or info.get("dir") is not directory or (size is not None and info.get("size") != size):
                raise RuntimeError("permission verification failed: " + path)

    def mkdir(self, path, resume_empty=False):
        existing = self.info(path, missing=True)
        if existing is not None:
            if not resume_empty or existing.get("path") != path or existing.get("remote", False) is not False or existing.get("dir") is not True:
                raise RuntimeError("directory already exists: " + path)
            listing = self.request("GET", "/api/fs/list?" + urlencode({"path": path}))
            if listing.get("path") != path or listing.get("entries") != []:
                raise RuntimeError("resume requires a confirmed empty directory: " + path)
            print("Ripresa cartella vuota:", path)
        else:
            self.request("GET", "/api/fs/mkdir?" + urlencode({"path": path}))
        self.verify_mode(path, True, 0o755)

    def upload(self, path, data, mode):
        if self.info(path, missing=True) is not None:
            raise RuntimeError("file already exists: " + path)
        parent, name = path.rsplit("/", 1)
        self.request("POST", "/api/fs/upload?" + urlencode({"path": parent, "filename": name}),
                     data, "application/octet-stream")
        self.verify_mode(path, False, mode, len(data))
        actual = self.request("GET", "/fs" + quote(path, safe="/"), raw=True)
        if hashlib.sha256(actual).digest() != hashlib.sha256(data).digest():
            raise RuntimeError("remote checksum mismatch: " + path)
        print(f"OK {mode:04o} {path}", flush=True)


def deploy(client, root, dirs, files, resume_empty=False):
    if not client.info(PARENT).get("dir"):
        raise RuntimeError("homebrew folder unavailable")
    for path in dirs:
        client.mkdir(PARENT + "/" + path, resume_empty=resume_empty and path == root)
    for path, data, mode in files:
        client.upload(PARENT + "/" + path, data, mode)


def archive_path(argument, expected_title=EXPECTED_TITLE, script_dir=None):
    if argument:
        return Path(argument)
    if not expected_title:
        raise ValueError("specify the title ZIP when using the generic repository helper")
    return (script_dir or Path(__file__).resolve().parent) / ("PS5-UFG-" + expected_title + ".zip")


def verified_plan(path, expected_title=EXPECTED_TITLE, expected_sha=EXPECTED_SHA256):
    if expected_sha:
        digest = hashlib.sha256()
        with path.open("rb") as f:
            for chunk in iter(lambda: f.read(1024 * 1024), b""):
                digest.update(chunk)
        if digest.hexdigest() != expected_sha:
            raise ValueError("ZIP checksum differs from this release")
    with zipfile.ZipFile(path) as z:
        result = plan(z)
    if expected_title and result[0] != expected_title:
        raise ValueError("ZIP title differs from this release")
    return result


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("archive", nargs="?")
    parser.add_argument("--port", type=int, default=5905)
    parser.add_argument("--resume-empty", action="store_true", help="reuse only the verified empty title root left by a failed attempt")
    args = parser.parse_args()
    if not 1 <= args.port <= 65535:
        parser.error("invalid port")
    path = archive_path(args.archive)
    root, dirs, files = verified_plan(path)
    print("Archivio e checksum OK. Destinazione:", PARENT + "/" + root)
    print("Chiudi i giochi. Per aggiornamenti, rimuovi prima la precedente sorgente UFG dal gestore, senza toccare altri titoli.")
    if input("Confermi che non esistono altre sorgenti di questo Title ID? Scrivi SI: ").strip().upper() != "SI":
        return 0
    deploy(BFpilot(args.port), root, dirs, files, resume_empty=args.resume_empty)
    print("UFG_TRANSFER_OK: file, SHA-256 e permessi verificati sulla console.")
    print("Avvia la scansione ShadowMountPlus. Nessun avvio automatico.")
    return 0


if __name__ == "__main__":
    try:
        raise SystemExit(main())
    except (Exception, KeyboardInterrupt) as exc:
        print("STOP:", exc)
        print("Non avviare il titolo: il trasferimento potrebbe essere incompleto. Nessun file esistente viene cancellato automaticamente.")
        raise SystemExit(2)
