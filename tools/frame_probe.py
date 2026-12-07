"""Offline frame-timing probe. Never connects to a console or enables FG."""
import argparse
import json
import math
from pathlib import Path
from statistics import median


def analyze(frames, width, height, native=30, refresh=60, multiplier=2):
    if width <= 0 or height <= 0 or native <= 0 or refresh <= 0 or multiplier < 2:
        raise ValueError('invalid dimensions or rates')
    if len(frames) < 3 or any(not math.isfinite(t) for t in frames):
        raise ValueError('at least three finite timestamps required')
    intervals = [b-a for a, b in zip(frames, frames[1:])]
    if min(intervals) <= 0:
        raise ValueError('timestamps must increase strictly')
    expected = 1000 / native
    ordered = sorted(intervals)
    p95 = ordered[math.ceil(.95 * len(ordered))-1]
    measured = 1000 * len(intervals) / sum(intervals)
    target = native * multiplier
    stable = abs(measured-native) <= native*.03 and p95 <= expected*1.10
    refresh_ok = refresh >= target*.995 and abs(refresh/target-round(refresh/target)) < .02
    # Illustrative minimum for two RGBA8 inputs and one output; excludes all
    # driver, optical-flow, swapchain, alignment and scratch allocations.
    return dict(native_fps=round(measured, 3), median_ms=round(median(intervals), 3),
                p95_ms=round(p95, 3), long_intervals=sum(t > expected*1.5 for t in intervals),
                target_fps=target, refresh_compatible=refresh_ok, timing_stable=stable,
                three_rgba8_images_bytes=width*height*4*3,
                timing_candidate=stable and refresh_ok, hardware_verified=False,
                activation_allowed=False)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--trace', type=Path, help='JSON array of real-frame timestamps in ms')
    p.add_argument('--synthetic', action='store_true', help='generate ideal 30 FPS timestamps')
    p.add_argument('--width', type=int, default=3840)
    p.add_argument('--height', type=int, default=2160)
    p.add_argument('--native', type=int, default=30)
    p.add_argument('--refresh', type=int, default=60)
    p.add_argument('--multiplier', type=int, default=2)
    a = p.parse_args()
    if bool(a.trace) == a.synthetic:
        p.error('choose exactly one of --trace or --synthetic')
    try:
        frames = [i*1000/a.native for i in range(121)] if a.synthetic else json.loads(a.trace.read_text())
        result = analyze(frames, a.width, a.height, a.native, a.refresh, a.multiplier)
    except (ValueError, TypeError, OSError, ZeroDivisionError) as exc:
        p.error(str(exc))
    result['source'] = 'synthetic' if a.synthetic else 'external_trace_unverified'
    print(json.dumps(result, indent=2))
    return 0 if result['timing_candidate'] else 2


if __name__ == '__main__':
    raise SystemExit(main())
