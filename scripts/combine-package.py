"""Combine architecture-specific Geode packages without changing common files."""

import json
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile

BINARY_SUFFIXES = (".dll", ".so")


def read_package(path):
    with ZipFile(path) as archive:
        # .geode_cache is the CLI's build cache; it differs per build and the
        # loader does not read it
        return {
            entry.filename: archive.read(entry)
            for entry in archive.infolist()
            if not entry.is_dir() and entry.filename != ".geode_cache"
        }


def combine(output, windows, android32, android64):
    packages = [read_package(path) for path in (windows, android32, android64)]

    # The Windows runner checks out text files with CRLF line endings and its
    # sprite sheet PNG compresses differently, so the common files come from
    # the Android packages. Both are built on Linux and must match exactly
    common = {name: data for name, data in packages[1].items() if not name.endswith(BINARY_SUFFIXES)}
    other = {name: data for name, data in packages[2].items() if not name.endswith(BINARY_SUFFIXES)}
    if common != other:
        differing = sorted(name for name in common.keys() | other.keys() if common.get(name) != other.get(name))
        raise ValueError(f"Android package entries differ: {', '.join(differing)}")
    windows_names = {name for name in packages[0] if not name.endswith(BINARY_SUFFIXES)}
    if windows_names != common.keys():
        raise ValueError("The Windows package has a different set of files")

    files = dict(common)
    for package in packages:
        for name, data in package.items():
            if name.endswith(BINARY_SUFFIXES):
                files[name] = data

    mod_id = json.loads(files["mod.json"])["id"]
    expected = {mod_id + suffix for suffix in (".dll", ".android32.so", ".android64.so")}
    missing = expected.difference(files)
    if missing:
        raise ValueError(f"Missing architecture binaries: {', '.join(sorted(missing))}")

    root = Path(__file__).resolve().parents[1]
    for notice in ("LICENSE", "COPYING", "NOTICE.md", "MODIFICATIONS.md"):
        files[notice] = (root / notice).read_bytes()

    with ZipFile(output, "w", compression=ZIP_DEFLATED) as archive:
        for name, data in sorted(files.items()):
            archive.writestr(name, data)


if __name__ == "__main__":
    if len(sys.argv) != 5:
        raise SystemExit("Usage: combine-package.py OUTPUT WINDOWS ANDROID32 ANDROID64")
    combine(Path(sys.argv[1]), *(Path(path) for path in sys.argv[2:]))
