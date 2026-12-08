"""Collect a UFG title's console evidence from the PC using read-only BFpilot requests."""
import argparse
import hashlib
import re
import struct
import time
from pathlib import Path
from tempfile import NamedTemporaryFile
from urllib.parse import quote, urlencode

from .ufg_transfer import BFpilot, TITLE


EVIDENCE_DIR = "/data/ufg-lsfg"
EVIDENCE_NAME = re.compile(r"(PPSA99\d{3}-\d{1,20}-\d)(?:\.log|-results-\d{1,20}\.bmp)")
LOG_LIMIT = 4 * 1024 * 1024
BMP_SIZE = 54 + 1280 * 720 * 3


def save(path, data, append_only=False):
    if path.exists():
        existing = path.read_bytes()
        if existing == data:
            return False
        if append_only and not data.startswith(existing):
            raise ValueError(f"Log no longer extends the saved copy: {path.name}")
    staged = NamedTemporaryFile(dir=path.parent, delete=False)
    name = Path(staged.name)
    try:
        with staged:
            staged.write(data)
        name.replace(path)
    finally:
        name.unlink(missing_ok=True)
    return True


def validate_bmp(data):
    if (len(data) != BMP_SIZE or data[:2] != b"BM" or
            struct.unpack_from("<I4xIIiiHHI", data, 2) != (BMP_SIZE, 54, 40, 1280, 720, 1, 24, 0)):
        raise ValueError("Invalid 1280x720 RESULTS BMP")


def report_for(log, images):
    content = log.read_bytes()
    report = [
        f"# {log.stem}", "",
        f"Console log SHA-256 `{hashlib.sha256(content).hexdigest()}`.",
        "Frame IDs and rates refer to app submissions. TV/HDMI output is unmeasured.", "",
        "| Segment | Scene | Frame order | Original | Generated | Submissions/s | ID range | End |",
        "|---:|---|---|---:|---:|---:|---|---|",
    ]
    previous_id = 0
    valid_ranges = True
    starts = set()
    completed = set()
    for line in content.decode("utf-8").splitlines():
        event, _, payload = line.partition(" ")
        if event not in {"START", "UFG_CONTINUOUS_STOP"}:
            continue
        fields = dict(re.findall(r"(\w+)=([^\s]+)", payload))
        segment = int(fields["session"])
        if event == "START":
            starts.add(segment)
            continue
        completed.add(segment)
        originals, generated = int(fields["real"]), int(fields["generated"])
        order = fields.get("frame_order", "N/A")
        first = int(fields.get("frame_id_first", "0"))
        last = int(fields.get("frame_id_last", "0"))
        if first or last:
            frame_range = f"{first}–{last}"
            valid_ranges &= first == previous_id + 1 and last - first + 1 == originals + generated
            valid_ranges &= ((order == "O" and generated == 0) or
                             (order in {"O_L", "O_S"} and generated == originals))
            previous_id = last
        else:
            frame_range = "N/A"
            valid_ranges &= originals + generated == 0
        report.append(
            f"| {segment} | {fields.get('scene', 'N/A')} | {order} | "
            f"{originals} | {generated} | {float(fields['total_sub_s']):.3f} | {frame_range} | "
            f"{fields.get('reason', 'N/A')} |"
        )
    report.extend(["", f"Completed segments: {len(completed)}."])
    if previous_id:
        status = "contiguous and consistent with counts" if valid_ranges else "contain gaps or count mismatches"
        report.append(f"Submission ranges through ID {previous_id} are {status}.")
    pending = starts - completed
    if pending:
        report.append("Segments without a stop record: " + ", ".join(map(str, sorted(pending))) + ".")
    flips = [line for line in content.decode("utf-8").splitlines() if line.startswith("VIDEOOUT ")]
    if flips:
        report.extend(["", "## VideoOut observations", "",
                       "These records count distinct sampled arguments. Unobserved frames include "
                       "sampling gaps and flips pending at the segment boundary.", ""])
        report.extend(f"- `{line}`" for line in flips)
    captures = [line for line in content.decode("utf-8").splitlines() if line.startswith("CAPTURE ")]
    if captures:
        report.extend(["", "## Owned-image capture", ""])
        report.extend(f"- `{line}`" for line in captures)
    stream = [line for line in content.decode("utf-8").splitlines()
              if line.startswith(("STREAM_START ", "STREAM_SAMPLE ", "STREAM "))]
    if stream:
        report.extend(["", "## PC stream", ""])
        report.extend(f"- `{line}`" for line in stream)
    if images:
        report.extend(["", "## RESULTS images from the app buffer", ""])
        report.extend(f"- [{image.name}]({image.name})" for image in images)
    return ("\n".join(report) + "\n").encode("utf-8")


def collect(client, title, output):
    listing = client.request("GET", "/api/fs/list?" + urlencode({"path": EVIDENCE_DIR}),
                             max_bytes=1024 * 1024)
    if listing.get("path") != EVIDENCE_DIR or listing.get("remote", False) is not False:
        raise ValueError("Unexpected BFpilot evidence directory")
    output.mkdir(parents=True, exist_ok=True)
    launches = {}
    updated = 0
    for entry in sorted(listing["entries"], key=lambda item: item["name"]):
        name = entry["name"]
        match = EVIDENCE_NAME.fullmatch(name)
        if not match or not name.startswith(title + "-") or entry.get("dir") is not False:
            continue
        size = entry["size"]
        path = output / name
        bmp = path.suffix == ".bmp"
        if bmp and size != BMP_SIZE:
            # The native app creates the file before writing all of its rows.
            continue
        if not bmp and not 0 < size <= LOG_LIMIT:
            continue
        if not bmp or not path.exists():
            uri = "/fs" + quote(f"{EVIDENCE_DIR}/{name}", safe="/")
            data = client.request("GET", uri, raw=True, max_bytes=BMP_SIZE if bmp else LOG_LIMIT)
            if bmp:
                validate_bmp(data)
            else:
                # Defer any partial record observed while the homebrew is appending.
                data = data[:data.rfind(b"\n") + 1]
                if not data:
                    continue
                data.decode("utf-8")
            updated += save(path, data, append_only=not bmp)
        launches.setdefault(match[1], []).append(path)
    for prefix, files in launches.items():
        log = output / f"{prefix}.log"
        if log in files:
            save(output / f"{prefix}-report.md", report_for(log, [p for p in files if p.suffix == ".bmp"]))
    return sum(map(len, launches.values())), updated


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("title")
    parser.add_argument("--out", type=Path)
    parser.add_argument("--port", type=int, default=5905)
    parser.add_argument("--watch-seconds", type=int, default=0,
                        help="poll every five seconds until the time limit, or collect once with zero")
    args = parser.parse_args()
    if not TITLE.fullmatch(args.title) or not 1 <= args.port <= 65535 or args.watch_seconds < 0:
        parser.error("use a PPSA99xxx test ID, a valid port and a nonnegative watch limit")
    output = args.out or Path("build/ps5-evidence") / args.title
    client = BFpilot(args.port, timeout=6)
    deadline = time.monotonic() + args.watch_seconds
    collected = False
    while True:
        try:
            count, updated = collect(client, args.title, output)
            print(f"{args.title}: {count} evidence files, {updated} updated. {output}", flush=True)
            collected = True
        except (OSError, RuntimeError) as error:
            if not args.watch_seconds:
                parser.exit(1, f"BFpilot: {error}\n")
            print(f"BFpilot: {error}", flush=True)
        except ValueError as error:
            parser.exit(1, f"Invalid evidence: {error}\n")
        remaining = deadline - time.monotonic()
        if remaining <= 0:
            break
        time.sleep(min(5, remaining))
    return 0 if collected else 1


if __name__ == "__main__":
    raise SystemExit(main())
