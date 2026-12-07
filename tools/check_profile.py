"""Read-only host-side compatibility profile lookup."""
import argparse
import json
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    for key in ('model', 'firmware', 'environment'):
        parser.add_argument('--' + key, required=True)
    args = vars(parser.parse_args())
    path = Path(__file__).resolve().parents[1] / 'profiles' / 'targets.json'
    data = json.loads(path.read_text(encoding='utf-8'))
    match = next((p for p in data['targets'] if all(
        p.get(k, '').casefold() == v.casefold() for k, v in args.items())), None)
    if match is None:
        print('UNKNOWN: automatic activation disabled')
        return 2
    if match.get('status') != 'verified' or not match.get('backend'):
        print('UNVERIFIED: automatic activation disabled')
        return 2
    print('VERIFIED profile recorded; this tool does not activate anything')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
