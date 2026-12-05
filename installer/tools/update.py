#!/usr/bin/env python3
"""The file an installed copy updates itself from: every file of the package,
without the package's wrapping, since the installer writes them over its own.

Usage: update.py build <stage> <out>     the folder the package is built from
       update.py check <out> <stage>     the file yields the same files

Format (installer/app/files.h, update_apply): a line "gowithme.club update 1", then for each file
a line "<size> <path>" and its bytes. The name of the file in a release,
gowithme.club_v<version>.update, is what every installed copy asks the server for."""
import os, sys

MAGIC = b"gowithme.club update 1\n"


def files(stage):
    out = []
    for root, _, names in os.walk(stage):
        for name in names:
            path = os.path.join(root, name)
            out.append((os.path.relpath(path, stage).replace(os.sep, "/"), path))
    return sorted(out)


def build(stage, out):
    with open(out, "wb") as f:
        f.write(MAGIC)
        for rel, path in files(stage):
            data = open(path, "rb").read()
            f.write(f"{len(data)} {rel}\n".encode())
            f.write(data)


def check(out, stage):
    data = open(out, "rb").read()
    assert data.startswith(MAGIC), "no magic"
    at, seen = len(MAGIC), {}
    while at < len(data):
        end = data.index(b"\n", at)
        size, rel = data[at:end].decode().split(" ", 1)
        seen[rel] = data[end + 1:end + 1 + int(size)]
        at = end + 1 + int(size)
    want = {rel: open(path, "rb").read() for rel, path in files(stage)}
    assert seen == want, "the update file and the package folder differ"
    print(f"   {len(seen)} files, same as the package")


if __name__ == "__main__":
    {"build": build, "check": check}[sys.argv[1]](sys.argv[2], sys.argv[3])
