#!/usr/bin/env python3
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
REQUIREMENT = re.compile(r"^### Requirement:\s*(.+?)\s*$", re.MULTILINE)
MARKER = re.compile(r"spec:\s*([a-z0-9-]+)/(.+?)\s*(?:\*/|$)", re.MULTILINE)
TEST_SUFFIXES = {".cpp", ".h", ".qml", ".js", ".py"}


def declared_requirements():
    spec_files = sorted((ROOT / "openspec" / "specs").glob("*/spec.md"))
    spec_files += sorted((ROOT / "openspec" / "changes").glob("*/specs/*/spec.md"))
    for spec in spec_files:
        capability = spec.parent.name
        for name in REQUIREMENT.findall(spec.read_text(encoding="utf-8")):
            yield capability, name


def covered_requirements():
    covered = set()
    for path in (ROOT / "tests").rglob("*"):
        if path.suffix in TEST_SUFFIXES and path.is_file():
            text = path.read_text(encoding="utf-8")
            covered.update((c, n) for c, n in MARKER.findall(text))
    return covered


def main():
    declared = set(declared_requirements())
    covered = covered_requirements()
    missing = sorted(declared - covered)
    unknown = sorted(covered - declared)
    for capability, name in missing:
        print(f"no test: {capability}/{name}")
    for capability, name in unknown:
        print(f"test marker without requirement: {capability}/{name}")
    if missing or unknown:
        return 1
    print(f"traceability ok ({len(declared)} requirements)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
