#!/usr/bin/env python3
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
LIMITS = {"src": 250, "tests": 400}
SUFFIXES = {".cpp", ".h", ".qml", ".js"}


def main():
    failures = []
    for directory, limit in LIMITS.items():
        for path in sorted((ROOT / directory).rglob("*")):
            if path.suffix not in SUFFIXES or not path.is_file():
                continue
            lines = len(path.read_text(encoding="utf-8").splitlines())
            if lines > limit:
                failures.append(f"{path.relative_to(ROOT)}: {lines} lines (limit {limit})")
    for failure in failures:
        print(failure)
    return 1 if failures else 0


if __name__ == "__main__":
    sys.exit(main())
