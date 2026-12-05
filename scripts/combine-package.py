"""Combine architecture-specific Geode packages without changing common files."""

import json
import sys
from pathlib import Path
from zipfile import ZIP_DEFLATED, ZipFile


def combine(output, inputs):
    packages = {}
    for path in inputs:
        with ZipFile(path) as archive:
            for entry in archive.infolist():
                # .geode_cache is the CLI's build cache; it differs per build 
                # and the loader does not read it
                if entry.is_dir() or entry.filename == ".geode_cache":
                    continue
                data = archive.read(entry)
                # The Windows runner checks text files out with CRLF line 
                # endings, so compare and store them with LF like the repo
                if entry.filename.endswith((".md", ".json")):
                    data = data.replace(b"\r\n", b"\n")
                previous = packages.setdefault(entry.filename, data)
                if data != previous:
                    raise ValueError(f"Package entries differ: {entry.filename}")

    metadata = json.loads(packages["mod.json"])
    mod_id = metadata["id"]
    expected = {mod_id + suffix for suffix in (".dll", ".android32.so", ".android64.so")}
    missing = expected.difference(packages)
    if missing:
        raise ValueError(f"Missing architecture binaries: {', '.join(sorted(missing))}")

    root = Path(__file__).resolve().parents[1]
    for notice in ("LICENSE", "COPYING", "NOTICE.md", "MODIFICATIONS.md"):
        packages[notice] = (root / notice).read_bytes()

    with ZipFile(output, "w", compression=ZIP_DEFLATED) as archive:
        for name, data in sorted(packages.items()):
            archive.writestr(name, data)


if __name__ == "__main__":
    if len(sys.argv) != 5:
        raise SystemExit("Usage: combine-package.py OUTPUT WINDOWS ANDROID32 ANDROID64")
    combine(Path(sys.argv[1]), [Path(path) for path in sys.argv[2:]])
