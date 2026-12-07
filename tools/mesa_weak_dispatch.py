#!/usr/bin/env python3
"""Identify only unresolved weak Mesa-generated dispatch entries.

Mesa's static dispatch tables use null for absent implementations. Give these
already-weak references hidden visibility so ELF linking resolves them locally.
Do not define dummy functions or change any required import.
"""
import argparse
import re
from pathlib import Path

SYMBOL = re.compile(r"^[A-Za-z_][A-Za-z0-9_]*$")
ENTRY = re.compile(r"^\s*\.[A-Z][A-Za-z0-9_]*\s*=\s*([A-Za-z_][A-Za-z0-9_]*)\s*,\s*$", re.M)


def undefined_symbols(table: str):
    """Return name -> (binding, visibility) for named undefined dynsym entries."""
    result = {}
    for line in table.splitlines():
        fields = line.split()
        if len(fields) >= 8 and fields[0].endswith(":") and fields[6] == "UND":
            name = fields[7]
            result[name] = (fields[4], fields[5])
    return result


def generated_entries(build: Path):
    result = set()
    for path in sorted(build.rglob("*_entrypoints.c")):
        source = path.read_text(encoding="utf-8")
        if "Weak aliases for all potential implementations" in source:
            result.update(ENTRY.findall(source))
    return result


def optional_symbols(table: str, entries: set):
    return sorted(name for name, binding in undefined_symbols(table).items()
                  if binding == ("WEAK", "DEFAULT") and name in entries
                  and SYMBOL.fullmatch(name))


def emit_assembly(names):
    return "".join(f".weak {name}\n.hidden {name}\n" for name in names) + '.section .note.GNU-stack,"",@progbits\n'


def verify(before: str, after: str, names):
    expected = undefined_symbols(before)
    for name in names:
        if expected.pop(name, None) != ("WEAK", "DEFAULT"):
            raise ValueError(f"not an unresolved weak symbol: {name}")
    if undefined_symbols(after) != expected:
        raise ValueError("unexpected change to dynamic imports")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("before", type=Path)
    parser.add_argument("mesa_build", type=Path)
    parser.add_argument("assembly", type=Path)
    parser.add_argument("manifest", type=Path)
    parser.add_argument("--after", type=Path)
    args = parser.parse_args()
    before = args.before.read_text()
    if args.after:
        verify(before, args.after.read_text(), args.manifest.read_text().splitlines())
        print("UFG_WEAK_IMPORTS_VERIFIED")
        return
    entries = generated_entries(args.mesa_build)
    if not entries:
        raise SystemExit("Mesa-generated dispatch table sources not found")
    names = optional_symbols(before, entries)
    args.assembly.write_text(emit_assembly(names))
    args.manifest.write_text("".join(name + "\n" for name in names))
    print(f"UFG_OPTIONAL_DISPATCH_COUNT={len(names)}")


if __name__ == "__main__":
    main()
