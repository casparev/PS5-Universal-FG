"""Read-only metadata check for an explicitly selected owner recording folder.
No capture, decode, installation or console write. Run on the LAN PC.
"""
import argparse
import json
from pathlib import PurePosixPath
import time
from urllib.parse import urlencode


def snapshot(client, directory):
    p = PurePosixPath(directory)
    if not p.is_absolute() or str(p) != directory or '..' in p.parts or directory == '/':
        raise ValueError('Specify an exact existing capture folder')
    listing = client.request('GET', '/api/fs/list?' + urlencode({'path': directory}), max_bytes=1024 * 1024)
    if listing.get('path') != directory or listing.get('remote', False) is not False:
        raise ValueError('Unexpected listing location')
    result = {}
    for entry in listing['entries']:
        name = entry['name']
        if entry.get('dir') is not False or PurePosixPath(name).suffix.lower() not in {'.webm', '.mp4'}:
            continue
        size = entry['size']
        if not name or PurePosixPath(name).name != name or '\\' in name or name in result or type(size) is not int or size < 0:
            raise ValueError('Invalid recording entry')
        result[name] = size
    return result


def classify(samples, start, stop):
    """Window is supplied by operator, relative to first sample; no device timestamps."""
    if not 0 <= start < stop:
        raise ValueError('Invalid recording interval')
    if not samples or any(b['elapsed_s'] <= a['elapsed_s'] for a,b in zip(samples,samples[1:])):
        raise ValueError('Missing or unordered samples')
    before = [s for s in samples if s.get('complete_s', s['elapsed_s']) < start]
    active = [s for s in samples if start <= s['elapsed_s'] and s.get('complete_s', s['elapsed_s']) < stop]
    after = [s for s in samples if s['elapsed_s'] >= stop]
    if not before or len(active) < 2 or not after or any('files' not in s for s in samples):
        return {'status': 'INSUFFICIENT_OBSERVATION'}
    baseline = set().union(*(s['files'] for s in before))
    new = set().union(*(s['files'] for s in active + after)) - baseline
    if len(new) != 1:
        return {'status': 'NO_NEW_FILE_OBSERVED' if not new else 'AMBIGUOUS_MULTIPLE_FILES', 'new_files': len(new)}
    name = next(iter(new))
    points = [(s['elapsed_s'], s['files'][name]) for s in active if name in s['files']]
    if any(b[1] < a[1] for a,b in zip(points,points[1:])):
        status = 'UNSTABLE_FILE_IDENTITY'
    elif any(b[1] > a[1] for a,b in zip(points,points[1:])):
        status = 'GROWTH_OBSERVED_DURING_WINDOW'
    elif points:
        status = 'FILE_VISIBLE_NO_GROWTH_OBSERVED'
    else:
        status = 'FILE_FIRST_OBSERVED_AFTER_WINDOW'
    return {'status': status, 'active_observations': len(points), 'first_active_s': points[0][0] if points else None,
            'scope': 'Directory metadata only; not evidence of readable frames, cadence, capture latency or a supported live API.'}


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('directory', nargs='?', help='Exact existing owner-authorized recording folder, no recursive scan')
    parser.add_argument('--port', type=int, default=5905)
    parser.add_argument('--seconds', type=int, default=45)
    parser.add_argument('--interval', type=float, default=1.0)
    parser.add_argument('--analyze', metavar='JSONL', help='Analyze previously recorded stdout; no console connection')
    parser.add_argument('--start', type=float, help='Actual recording start relative to first sample')
    parser.add_argument('--stop', type=float, help='Actual recording stop relative to first sample')
    args = parser.parse_args()
    if args.analyze:
        if args.start is None or args.stop is None:
            parser.error('--analyze requires actual --start and --stop times')
        with open(args.analyze, encoding='utf-8') as src:
            samples = [json.loads(line) for line in src if line.strip()]
        print(json.dumps(classify(samples, args.start, args.stop)))
        return
    if not args.directory or not 1 <= args.port <= 65535 or not 1 <= args.seconds <= 120 or not 0.5 <= args.interval <= 5:
        parser.error('Specify a recording directory, valid port, 1–120 seconds and 0.5–5 second interval')
    from .ufg_transfer import BFpilot
    client = BFpilot(args.port, timeout=3)
    epoch = time.monotonic()
    while True:
        elapsed = time.monotonic() - epoch
        if elapsed > args.seconds:
            break
        try:
            files = snapshot(client, args.directory)
            row = {'elapsed_s': elapsed, 'files': files}
        except (OSError, RuntimeError) as err:
            row = {'elapsed_s': elapsed, 'error': type(err).__name__}
        row['complete_s'] = time.monotonic() - epoch
        print(json.dumps(row), flush=True)
        time.sleep(args.interval)


if __name__ == '__main__':
    main()
