#!/usr/bin/env python3
"""PARAM.SFO: разбор и сборка.

  sfo.py dump  PARAM.SFO                  — что внутри
  sfo.py check PARAM.SFO                  — разобрать, собрать заново, сравнить побайтно
  sfo.py make  PARAM.SFO KEY=VALUE ...    — собрать из набора по умолчанию и правок

Формат: заголовок (сигнатура, версия, начало таблицы ключей, начало данных,
число записей), записи по 16 байт, ключи через нулевой байт по алфавиту,
данные — каждое значение в поле своей максимальной длины. Числа little-endian.
Сборка сверена с PARAM.SFO из примера hddgame в Cell SDK: `check` на нём даёт
совпадение байт в байт.
"""

import struct
import sys

MAGIC = b"\x00PSF"
VERSION = 0x101
FMT_TEXT = 0x0204   # строка UTF-8 с нулём на конце
FMT_INT = 0x0404    # 32-битное целое

# Поля программы, которая ставится на диск и запускается из колонки «Игра».
# Набор и длины — как в примере hddgame; у каждого поля (тип, максимум, значение).
DEFAULTS = {
    "APP_VER":        (FMT_TEXT, 8, "01.00"),
    "BOOTABLE":       (FMT_INT, 4, 1),
    "CATEGORY":       (FMT_TEXT, 4, "HG"),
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
    """Список записей (ключ, тип, длина, максимум, сырые байты поля)."""
    magic, version, key_start, data_start, count = struct.unpack_from("<4sIIII", data, 0)
    if magic != MAGIC:
        raise ValueError("не PARAM.SFO")
    entries = []
    for i in range(count):
        key_off, fmt, length, maximum, data_off = struct.unpack_from("<HHIII", data, 20 + i * 16)
        end = data.index(b"\x00", key_start + key_off)
        key = data[key_start + key_off:end].decode("ascii")
        raw = data[data_start + data_off:data_start + data_off + maximum]
        entries.append((key, fmt, length, maximum, raw))
    return version, entries


def build(entries, version=VERSION):
    """entries — (ключ, тип, длина, максимум, сырые байты поля), по алфавиту."""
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
        raise ValueError("%s: %d байт при максимуме %d" % (key, len(raw), maximum))
    return (key, fmt, len(raw), maximum, raw)


def make(overrides):
    fields = dict(DEFAULTS)
    for key, value in overrides.items():
        if key not in fields:
            raise ValueError("неизвестное поле %s" % key)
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
        # Поле пишется как есть: хвост за длиной значения в примере нулевой,
        # но проверка не должна на это полагаться.
        same = build(entries, version) == data
        print("совпадает" if same else "расходится")
        return 0 if same else 1
    if len(argv) >= 3 and argv[1] == "make":
        overrides = dict(arg.split("=", 1) for arg in argv[3:])
        open(argv[2], "wb").write(make(overrides))
        return 0
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv))
