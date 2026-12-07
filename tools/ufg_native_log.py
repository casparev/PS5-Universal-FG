#!/usr/bin/env python3
"""Read only PS5-UFG messages from an already running local klog service.

No payload upload, launch command, process control, or external log upload.
Connect before manually launching the native app. The service is optional.
"""
import argparse
import datetime
import ipaddress
import re
import socket
import time
from pathlib import Path

PREFIX = "[PS5-UFG] "
BEGIN = "UFG_NATIVE_BEGIN "
MAX_LINE = 16384
RESULT = re.compile(r"\bsize=2560x1440\s+allocation_bytes=(\d+)\s+dispatch_ms=([0-9.]+)\s+mismatch_pixels=(\d+)\s*$")


class Session:
    def __init__(self):
        self.started = False
        self.result = None
        self.compute_ok = False
        self.sequence_ok = False
        self.hud_validated = False
        self.results_ready = False
        self.pairs_seen = 0
        self.metrics = None
        self.present = None
        self.wall = None
        self.failed = False
        self.notification = None
        self.exit_status = None
        self.version = None

    def feed(self, raw):
        if PREFIX not in raw:
            return None
        message = raw.split(PREFIX, 1)[1].strip()
        if message.startswith(BEGIN):
            self.__init__()
            self.started = True
            self.version = message[len(BEGIN):]
        if not self.started:
            return None
        match = RESULT.search(message)
        if match:
            self.result = int(match.group(3))
            self.pairs_seen += 1
            if self.result != 0:
                self.failed = True
        match = re.fullmatch(r"UFG_SEQUENCE_METRICS pairs=(\d+) generated=(\d+) mean_ms=([0-9.]+) p95_ms=([0-9.]+) max_ms=([0-9.]+) over_16_67=(\d+) over_33_33=(\d+)", message)
        if match:
            self.metrics = (int(match[1]), int(match[2]), float(match[3]), float(match[4]), float(match[5]), int(match[6]), int(match[7]))
        match = re.fullmatch(r"UFG_PRESENT_SUBMITTED real=(\d+) generated=(\d+) total=(\d+) refresh_millihz=(\d+)", message)
        if match:
            self.present = tuple(map(int, match.groups()))
        match = re.fullmatch(r"UFG_PRESENT_WALL elapsed_s=([0-9.]+) submitted_per_s=([0-9.]+) \(not measured scanout\)", message)
        if match:
            self.wall = tuple(map(float, match.groups()))
        if message.startswith("UFG_HUD_SUMMARY validated=120 mismatch_pixels=0 real=120 generated=120 total=240 "):
            self.hud_validated = True
        if message == "UFG_RESULTS_READY manual_close_from_ps_menu":
            self.results_ready = True
        if message.startswith("UFG_NATIVE_SEQUENCE_OK"):
            self.sequence_ok = True
        if message.startswith("UFG_NATIVE_COMPUTE_OK"):
            self.compute_ok = True
        if message.startswith("UFG_NATIVE_FAIL"):
            self.failed = True
        if message.startswith("UFG_NOTIFY_RC="):
            self.notification = message.partition("=")[2]
        match = re.match(r"exit status (-?\d+): asking the shell to close the title", message)
        if match:
            self.exit_status = int(match.group(1))
        return message

    def verdict(self):
        if self.failed or self.exit_status not in (None, 0) or self.result not in (None, 0):
            return "FAIL"
        if self.version == "v0.10":
            if (self.hud_validated and self.results_ready and self.sequence_ok
                    and self.metrics and self.metrics[:2] == (120,120)
                    and self.present and self.present[:3] == (120,120,240)
                    and 59000 <= self.present[3] <= 61000
                    and self.wall and self.wall[0] > 0 and self.wall[1] > 0):
                return "RESULTS_READY_MANUAL_CLOSE"
            return "INCOMPLETE"
        if self.version == "v0.9":
            if (self.started and self.pairs_seen == 120 and self.result == 0
                    and self.metrics and self.metrics[:2] == (120, 120)
                    and self.present and self.present[:3] == (120, 120, 240)
                    and 59000 <= self.present[3] <= 61000
                    and self.wall and self.wall[0] > 0 and self.wall[1] > 0
                    and self.sequence_ok and self.exit_status == 0):
                return "SEQUENCE_SUBMITTED_EXIT_REQUESTED"
            return "INCOMPLETE"
        if self.started and self.result == 0 and self.compute_ok and self.exit_status == 0:
            return "COMPUTE_OK_EXIT_REQUESTED"
        return "INCOMPLETE"


def drain(sock, seconds=3.0):
    """Discard replayed backlog for a bounded interval before arming capture."""
    end = time.monotonic() + seconds
    while time.monotonic() < end:
        try:
            if not sock.recv(65536):
                raise ConnectionError("klog service closed")
        except socket.timeout:
            return


def read_session(sock, log, timeout):
    session = Session()
    pending = b""
    deadline = time.monotonic() + timeout
    while time.monotonic() < deadline:
        try:
            data = sock.recv(8192)
        except socket.timeout:
            continue
        if not data:
            break
        pending += data
        lines = pending.split(b"\n")
        pending = lines.pop()
        if len(pending) > MAX_LINE:
            raise ValueError("unexpected oversized klog record")
        for raw in lines:
            if len(raw) > MAX_LINE:
                continue
            message = session.feed(raw.decode("utf-8", "replace"))
            if message is not None:
                print(message, flush=True)
                log.write(message + "\n")
                log.flush()
            if session.exit_status is not None or session.results_ready:
                return session
    return session


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="192.168.1.15")
    parser.add_argument("--port", type=int, default=3232)
    parser.add_argument("--timeout", type=int, default=180)
    parser.add_argument("--output", type=Path)
    parser.add_argument("--input", type=Path, help="analyze an existing kernel log locally; no connection")
    args = parser.parse_args()
    if args.input:
        session = Session()
        with args.input.open(encoding="utf-8", errors="replace") as log:
            for line in log:
                message = session.feed(line)
                if message is not None:
                    print(message)
        print(f"verdict={session.verdict()}")
        print("Submission is not measured scanout, sustained 60 FPS or LSFG.")
        return 0 if session.verdict() in ("COMPUTE_OK_EXIT_REQUESTED", "SEQUENCE_SUBMITTED_EXIT_REQUESTED", "RESULTS_READY_MANUAL_CLOSE") else 2
    try:
        address = ipaddress.ip_address(args.host)
        if address.version != 4 or not address.is_private or address.is_loopback or address.is_unspecified:
            raise ValueError("use the PS5 local LAN IPv4 address")
        if not 1 <= args.port <= 65535 or not 1 <= args.timeout <= 600:
            raise ValueError("invalid port or timeout")
    except ValueError as exc:
        parser.error(str(exc))
    path = args.output or Path("ufg_native_" + datetime.datetime.now().strftime("%Y%m%d_%H%M%S") + ".log")
    try:
        with socket.create_connection((str(address), args.port), timeout=5) as sock:
            sock.settimeout(0.3)
            drain(sock)
            with path.open("x", encoding="utf-8") as log:
                print("LOG PRONTO — avvia manualmente PS5-UFG Sequence dalla console.", flush=True)
                session = read_session(sock, log, args.timeout)
                verdict = session.verdict()
                summary = f"verdict={verdict} notification={session.notification or 'not_observed'}"
                log.write(summary + "\n")
                print(summary)
                print(f"Log salvato: {path}")
                print("Non prova presentazione a 60 FPS, chiusura effettiva o LSFG.")
                return 0 if verdict in ("COMPUTE_OK_EXIT_REQUESTED", "SEQUENCE_SUBMITTED_EXIT_REQUESTED", "RESULTS_READY_MANUAL_CLOSE") else 2
    except (OSError, ValueError) as exc:
        print(f"Log non disponibile: {exc}")
        print("Verifica che il servizio klog sia gia attivo; nessuna payload inviata.")
        return 2
    except KeyboardInterrupt:
        print("Acquisizione interrotta; nessun comando inviato alla console.")
        return 130


if __name__ == "__main__":
    raise SystemExit(main())
