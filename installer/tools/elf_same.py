#!/usr/bin/env python3
"""Сверяет две программы по тому, что консоль действительно исполняет.

  elf_same.py ПЕРВАЯ.elf ВТОРАЯ.elf

Подпись и снятие отладочных сведений вправе менять секции, которые в память
не грузятся, и сдвигать содержимое в файле. Поэтому сравниваются точка входа
и сегменты: тип, права, адрес, размеры и сами байты.
"""

import struct
import sys


def image(path):
    data = bytearray(open(path, "rb").read())
    # Первый сегмент начинается с начала файла и захватывает заголовок ELF, а в
    # нём — место и число секций; они к исполнению отношения не имеют.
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
    print("   программа та же" if same else "   программа ДРУГАЯ")
    return 0 if same else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv))
