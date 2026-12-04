#!/usr/bin/env python3
"""Compares two programs by what the console actually executes.

    elf_same.py FIRST.elf SECOND.elf

Signing and stripping of debug info may change sections that are not loaded into memory
and shift contents within the file. So what is compared is the entry point
and the segments: type, permissions, address, sizes and the bytes themselves.
"""

import struct
import sys


def image(path):
    data = bytearray(open(path, "rb").read())
    # The first segment starts at the start of the file and covers the ELF header, and in
    # it are the position and number of sections; they have nothing to do with execution.
    data[0x28:0x30] = bytes(8)
    data[0x3C:0x40] = bytes(4)
    data = bytes(data)
    entry, phoff = struct.unpack_from(">QQ", data, 0x18)
    phentsize, phnum = struct.unpack_from(">HH", data, 0x36)
    segments = []
    for i in range(phnum):
        kind, flags, offset, vaddr, paddr, filesz, memsz, align = struct.unpack_from(
            ">IIQQQQQQ", data, phoff + i * phentsize)
        segments.append((kind, flags, vaddr, paddr, filesz, memsz, align, data[offset:offset + filesz]))
    return data[:0x18], entry, segments


def main(argv):
    if len(argv) != 3:
        print(__doc__)
        return 2
    same = image(argv[1]) == image(argv[2])
    print("   same program" if same else "   DIFFERENT program")
    return 0 if same else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
