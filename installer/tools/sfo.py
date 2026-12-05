#!/usr/bin/env python3
"""PARAM.SFO: parsing and building.

    sfo.py dump  PARAM.SFO                  — what is inside
    sfo.py check PARAM.SFO                  — parse, rebuild, compare byte for byte
    sfo.py make  PARAM.SFO KEY=VALUE ...    — build from the default set and the edits

Format: a header (signature, version, start of the key table, start of the data,
number of entries), entries of 16 bytes, keys separated by a zero byte, alphabetical,
data: each value in a field of its maximum length. Numbers are little-endian.
The build was checked against PARAM.SFO from the Cell SDK hddgame sample: `check` on it gives
a byte-for-byte match.
"""

import struct
import sys

MAGIC = b"\x00PSF"
VERSION = 0x101
FMT_TEXT = 0x0204   # UTF-8 string with a terminating zero
FMT_INT = 0x0404    # 32-bit integer

# Fields of a program installed on disk. CATEGORY "CB" is a network application: the XMB
# lists it in the Network column instead of among the games.
# The set and lengths are as in the hddgame sample; each field is (type, maximum, value).
DEFAULTS = {
    "APP_VER":        (FMT_TEXT, 8, "01.00"),
    "BOOTABLE":       (FMT_INT, 4, 1),
    "CATEGORY":       (FMT_TEXT, 4, "CB"),
    "LICENSE":        (FMT_TEXT, 512, "gowithme.club. Not affiliated with Sony Interactive Entertainment."),
    "PARENTAL_LEVEL": (FMT_INT, 4, 1),
    "PS3_SYSTEM_VER": (FMT_TEXT, 8, "01.9000"),
    "RESOLUTION":     (FMT_INT, 4, 63),
    "SOUND_FORMAT":   (FMT_INT, 4, 1),
    "TITLE":          (FMT_TEXT, 128, "gowithme.club"),
    "TITLE_ID":       (FMT_TEXT, 16, "GOWITHME0"),
    "VERSION":        (FMT_TEXT, 8, "01.00"),
}


def parse(data):
    """A list of entries (key, type, length, maximum, raw bytes of the field)."""
    magic, version, key_start, data_start, count = struct.unpack_from("<4sIIII", data, 0)
    if magic != MAGIC:
        raise ValueError("not a PARAM.SFO")
    entries = []
    for i in range(count):
        key_off, fmt, length, maximum, data_off = struct.unpack_from("<HHIII", data, 20 + i * 16)
        end = data.index(b"\x00", key_start + key_off)
        key = data[key_start + key_off:end].decode("ascii")
        raw = data[data_start + data_off:data_start + data_off + maximum]
        entries.append((key, fmt, length, maximum, raw))
    return version, entries


def build(entries, version=VERSION):
    """entries: (key, type, length, maximum, raw bytes of the field), alphabetical."""
    keys = b""
    key_offsets = []
    for key, *_ in entries:
        key_offsets.append(len(keys))
        keys += key.encode("ascii") + b"\x00"
    keys += b"\x00" * (-len(keys) % 4)

    key_start = 20 + 16 * len(entries)
    data_start = key_start + len(keys)

    index = b""
    body = b""
    for (key, fmt, length, maximum, raw), key_off in zip(entries, key_offsets):
        index += struct.pack("<HHIII", key_off, fmt, length, maximum, len(body))
        body += raw + b"\x00" * (maximum - len(raw))

    header = struct.pack("<4sIIII", MAGIC, version, key_start, data_start, len(entries))
    return header + index + keys + body


def entry(key, fmt, maximum, value):
    if fmt == FMT_INT:
        return (key, fmt, 4, 4, struct.pack("<I", int(value)))
    raw = str(value).encode("utf-8") + b"\x00"
    if len(raw) > maximum:
        raise ValueError("%s: %d bytes with a maximum of %d" % (key, len(raw), maximum))
    return (key, fmt, len(raw), maximum, raw)


def make(overrides):
    fields = dict(DEFAULTS)
    for key, value in overrides.items():
        if key not in fields:
            raise ValueError("unknown field %s" % key)
        fmt, maximum, _ = fields[key]
        fields[key] = (fmt, maximum, value)
    return build([entry(k, *fields[k]) for k in sorted(fields)])


def show(raw_entries):
    for key, fmt, length, maximum, raw in raw_entries:
        if fmt == FMT_INT:
            value = struct.unpack("<I", raw[:4])[0]
        else:
            value = raw[:length].rstrip(b"\x00").decode("utf-8", "replace")
        print("%-15s fmt %04x  len %3d  max %3d  %r" % (key, fmt, length, maximum, value))


def main(argv):
    if len(argv) >= 3 and argv[1] == "dump":
        show(parse(open(argv[2], "rb").read())[1])
        return 0
    if len(argv) >= 3 and argv[1] == "check":
        data = open(argv[2], "rb").read()
        version, entries = parse(data)
        # The field is written as is: the tail after the value length is zero in the sample,
        # but the check must not rely on that.
        same = build(entries, version) == data
        print("matches" if same else "differs")
        return 0 if same else 1
    if len(argv) >= 3 and argv[1] == "make":
        overrides = dict(arg.split("=", 1) for arg in argv[3:])
        open(argv[2], "wb").write(make(overrides))
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
