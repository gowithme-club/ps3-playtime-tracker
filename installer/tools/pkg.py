#!/usr/bin/env python3
"""A PS3 package (.pkg) without a store signature, the kind installed through
"Install Package Files" on a console with CFW or HEN.

    pkg.py list    FILE.pkg                 — header and file list
    pkg.py extract FILE.pkg DIR             — unpack
    pkg.py build   CONTENT_ID DIR FILE.pkg  — build from a directory
    pkg.py check   FILE.pkg DIR             — rebuild from the directory and compare byte for byte

File layout:

    0x000  header, 0x80 bytes: signature, type, offset and size of the info
                  block, number of entries, file size, offset and size of the data,
                  content id, data digest, encrypted K_licensee
    0x080  header fingerprint and 0x30 bytes encrypted from it
    0x0C0  info block, 0x40 bytes: DRM type, content type, data size
    0x100  info block fingerprint and 0x30 bytes encrypted from it
    0x140  data: a table of entries of 0x20 bytes each, names, file contents —
                  all aligned to 16 bytes and encrypted
    end    0x60 zero bytes

The data cipher is a stream: block number N is XORed with the first
sixteen bytes of SHA-1 over a 64-byte context in which the digest halves
are repeated twice, and the last eight bytes are the block number.
"""

import hashlib
import os
import struct
import sys

MAGIC = 0x7F504B47
HEADER = ">IIIIIIQQQ48s16s16s"
META = ">IIIIIIIIIIIHHIIIHH"
ENTRY = ">IIQQII"

TYPE_NPDRM = 0x80000001   # EBOOT.BIN
TYPE_FILE = 0x80000003
TYPE_DIR = 0x80000004


def context(digest):
    return bytearray(digest[0:8] + digest[0:8] + digest[8:16] + digest[8:16] + bytes(32))


def crypt(digest, data, first_block=0):
    ctx = context(digest)
    out = bytearray(len(data))
    block = first_block
    for off in range(0, len(data), 16):
        struct.pack_into(">Q", ctx, 0x38, block & 0xFFFFFFFFFFFFFFFF)
        stream = hashlib.sha1(ctx).digest()
        chunk = data[off:off + 16]
        for i, byte in enumerate(chunk):
            out[off + i] = byte ^ stream[i]
        block += 1
    return bytes(out)


def fingerprint(data):
    return hashlib.sha1(data).digest()[3:19]


def pad16(data):
    return data + bytes(-len(data) % 16)


def read(path):
    raw = open(path, "rb").read()
    (magic, kind, info_off, info_count, head_size, count, size, data_off, data_size,
     content_id, digest, licensee) = struct.unpack_from(HEADER, raw, 0)
    if magic != MAGIC:
        raise ValueError("not a PS3 package")
    if kind != 1:
        raise ValueError("package with a store signature (type %#x), not handled" % kind)

    data = crypt(digest, raw[data_off:data_off + data_size])
    files = []
    for i in range(count):
        name_off, name_len, file_off, file_size, flags, pad = struct.unpack_from(ENTRY, data, i * 0x20)
        name = data[name_off:name_off + name_len].decode("utf-8")
        files.append((name, flags, data[file_off:file_off + file_size], file_off))

    return {
        "raw": raw,
        "content_id": content_id.rstrip(b"\x00").decode("ascii"),
        "digest": digest,
        "licensee": licensee,
        "header": struct.unpack_from(HEADER, raw, 0),
        "meta": struct.unpack_from(META, raw, info_off),
        "data": data,
        "files": files,
    }


def walk(folder):
    """Entries in walk order: names alphabetical, a directory's contents follow it."""
    out = []

    def visit(rel):
        full = os.path.join(folder, rel) if rel else folder
        for name in sorted(n for n in os.listdir(full) if not n.startswith(".")):
            path = rel + "/" + name if rel else name
            if os.path.isdir(os.path.join(full, name)):
                out.append((path, TYPE_DIR, b""))
                visit(path)
            else:
                body = open(os.path.join(full, name), "rb").read()
                out.append((path, TYPE_NPDRM if path == "USRDIR/EBOOT.BIN" else TYPE_FILE, body))

    visit("")
    return out


def stored_size(flags, body):
    """The size with which the file is written in the table. For EBOOT.BIN it is padded
    so that without the first 0x30 bytes it is divisible by 64; the others are as is."""
    if flags == TYPE_NPDRM:
        return ((len(body) - 0x30 + 63) & ~63) + 0x30
    return len(body)


def build(content_id, entries):
    """entries: (name, flags, content) in the order they will lie in the package."""
    table_size = 0x20 * len(entries)
    names = b""
    name_offsets = []
    for name, _, _ in entries:
        name_offsets.append(table_size + len(names))
        names += pad16(name.encode("utf-8"))

    bodies = b""
    table = b""
    body_start = table_size + len(names)
    for (name, flags, body), name_off in zip(entries, name_offsets):
        size = stored_size(flags, body)
        table += struct.pack(ENTRY, name_off, len(name.encode("utf-8")),
                             body_start + len(bodies), size, flags, 0)
        bodies += pad16(body + bytes(size - len(body)))

    data = table + names + bodies
    data_off = 0x140

    def header(cid, digest, licensee):
        return struct.pack(HEADER, MAGIC, 1, 0xC0, 5, 0x80, len(entries),
                           data_off + len(data) + 0x60, data_off, len(data),
                           cid, digest, licensee)

    # Digest: file contents without padding, then the header in which
    # the id, digest and key are still zero, then the table with names.
    digest = hashlib.sha1(b"".join(body for _, _, body in entries) +
                          header(b"", bytes(16), bytes(16)) + table + names).digest()[:16]

    licensee = crypt(digest, bytes(16), 0xFFFFFFFFFFFFFFFF)
    head = header(content_id.encode("ascii"), digest, licensee)
    meta = struct.pack(META, 1, 4, 3, 2, 4, 5, 3, 4, 0xE, 4, 8, 0, 0, len(data), 5, 4, 0x1061, 0)

    head_print = fingerprint(head)
    meta_print = fingerprint(meta)
    meta_pad = crypt(meta_print, bytes(0x30))
    head_pad = crypt(head_print, meta_pad)

    return (head + head_print + head_pad + meta + meta_print + meta_pad +
            crypt(digest, data) + bytes(0x60))


def main(argv):
    if len(argv) == 3 and argv[1] == "list":
        pkg = read(argv[2])
        print("content id:", pkg["content_id"])
        print("header:", [hex(v) if isinstance(v, int) else v.hex() for v in pkg["header"]][:9])
        print("info:  ", [hex(v) for v in pkg["meta"]])
        for name, flags, body, off in pkg["files"]:
            print("  %08x  %8d  @%06x  %s" % (flags, len(body), off, name))
        return 0

    if len(argv) == 4 and argv[1] == "extract":
        pkg = read(argv[2])
        for name, flags, body, _ in pkg["files"]:
            path = os.path.join(argv[3], name)
            if flags & 0xFF == 4:
                os.makedirs(path, exist_ok=True)
                continue
            os.makedirs(os.path.dirname(path), exist_ok=True)
            open(path, "wb").write(body)
        return 0

    if len(argv) == 5 and argv[1] == "build":
        entries = walk(argv[3])
        open(argv[4], "wb").write(build(argv[2], entries))
        for name, flags, body in entries:
            print("  %08x  %8d  %s" % (flags, len(body), name))
        return 0

    if len(argv) == 4 and argv[1] == "check":
        pkg = read(argv[2])
        again = build(pkg["content_id"], walk(argv[3]))
        same = again == pkg["raw"]
        if not same:
            n = min(len(again), len(pkg["raw"]))
            first = next((i for i in range(n) if again[i] != pkg["raw"][i]), n)
            print("differs: size %d vs %d, first difference at %#x" % (len(again), len(pkg["raw"]), first))
        else:
            print("matches byte for byte (%d)" % len(again))
        return 0 if same else 1

    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
