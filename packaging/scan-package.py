#!/usr/bin/env python3
"""Usage: scan-package.py <unpacked package dir>

Fails on a game file, told by its extension, and on an id with our ticket prefix in the strings of any file.
Prints 'path:line: [term] text' per hit and 'RESULT: PASS' or 'RESULT: FAIL'. Symlinks are not followed.
"""
import mmap
import os
import re
import sys

GAME_EXTENSIONS = (".lod", ".vid", ".snd", ".smk", ".bik", ".dod", ".mm7", ".blv", ".odm")
TICKET = re.compile(rb"(?i)jaj-?[0-9]{3,6}")
TICKET_UTF16 = re.compile(rb"(?i)j\x00a\x00j\x00(?:-\x00)?(?:[0-9]\x00){3,6}")


def ticket_hits(data):
    """Yields (line number, id) for each id with our ticket prefix in the bytes."""
    for rx, codec in ((TICKET, "ascii"), (TICKET_UTF16, "utf-16-le")):
        line, at = 1, 0
        for m in rx.finditer(data):
            while (nl := data.find(b"\n", at, m.start())) != -1:
                line, at = line + 1, nl + 1
            yield line, m.group().decode(codec)


def scan_file(path, name):
    """Returns the hits of the file at path, reported under name."""
    hits = [f"{name}:1: [game file] {os.path.basename(name)}"] if name.lower().endswith(GAME_EXTENSIONS) else []
    with open(path, "rb") as f:
        if os.fstat(f.fileno()).st_size:
            with mmap.mmap(f.fileno(), 0, access=mmap.ACCESS_READ) as data:
                hits += [f"{name}:{line}: [ticket id] {word}" for line, word in ticket_hits(data)]
    return hits


def scan_tree(root):
    """Returns (number of files, hits) for every file under root."""
    count, hits = 0, []
    for folder, _dirs, files in os.walk(root):
        for file in sorted(files):
            path = os.path.join(folder, file)
            if not os.path.islink(path):
                count += 1
                hits += scan_file(path, os.path.relpath(path, root).replace(os.sep, "/"))
    return count, hits


def main():
    if len(sys.argv) != 2 or not os.path.isdir(sys.argv[1]):
        sys.exit(__doc__)
    count, hits = scan_tree(sys.argv[1])
    print("\n".join(hits + [f"scanned {count} files"]))
    ok = count and not hits
    print("RESULT: PASS" if ok else "RESULT: FAIL")
    return 0 if ok else 1


if __name__ == "__main__":
    sys.exit(main())
