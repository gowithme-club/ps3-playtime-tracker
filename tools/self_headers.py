#!/usr/bin/env python3
"""SELF/ELF headers, without decryption, to compare our EBOOT with someone else's.

A SELF container keeps a copy of `Elf64_Ehdr` and the segment table in plain
text: lv2 reads them before decrypting the body, so we can too. The keys and
scetool are not needed for such a comparison, so it takes seconds and works on
any machine.

Why: for an application installed from a PKG the process is created but
main() never runs, and the headers are the first place where that shows.
The script prints the entry point, the OS/ABI and all segments, and for
sys_process_param (`PT_PROC_PARAM`, type 0x60000001) it parses the fields:
the stack size and the priority of the main thread. Zeros there would explain
the symptom entirely, but a working PKGi has an empty segment in exactly the
same way, which rules the hypothesis out.

    python3 tools/self_headers.py installer/app/installer.elf pkgi_EBOOT.BIN

Someone else's EBOOT is taken from the console over FTP, which webMAN serves
the disk through:

    curl -o pkgi_EBOOT.BIN ftp://<PS3 IP>/dev_hdd0/game/NP00PKGI3/USRDIR/EBOOT.BIN

A bare .elf (before signing) is parsed too: its segment contents are
available, so the sys_process_param fields are printed as values rather than
marked "encrypted".
"""

import struct
import sys

# Segment types that the PS3 adds to the usual ones: process parameters
# and PRX parameters. Everything else is printed as a number.
PT_NAMES = {
    1: "LOAD",
    6: "PHDR",
    7: "TLS",
    0x60000001: "PROC_PARAM",
    0x60000002: "PRX_PARAM",
}


def read_headers(data):
    """Return (ELF offset, segment table offset, parsed Ehdr).

    For a SELF both offsets are in its own header: the segment table is
    taken out of the ELF and duplicated separately.
    """
    if data[:4] == b"SCE\0":
        key_revision, header_type = struct.unpack(">HH", data[8:12])
        elf_off, phdr_off = struct.unpack(">QQ", data[0x30:0x40])
        kind = f"SELF: key revision {key_revision}, header type {header_type}"
    elif data[:4] == b"\x7fELF":
        elf_off, phdr_off, kind = 0, None, "bare ELF"
    else:
        raise ValueError("neither SELF nor ELF")

    elf = data[elf_off:]
    if elf[:4] != b"\x7fELF":
        raise ValueError("no ELF at the offset from the SELF header")

    e_type, _ = struct.unpack(">HH", elf[16:20])
    e_entry, e_phoff = struct.unpack(">QQ", elf[24:40])
    e_phentsize, e_phnum = struct.unpack(">HH", elf[54:58])
    if phdr_off is None:
        phdr_off = elf_off + e_phoff

    print(f"  {kind}")
    print(f"  type {e_type}, OS/ABI 0x{elf[7]:02x}, entry point 0x{e_entry:x},"
          f" segments {e_phnum}")
    return elf_off, phdr_off, e_phentsize, e_phnum


def segments(data, phdr_off, phentsize, phnum):
    """Print the segment table and return it as a dict by type."""
    found = {}
    for i in range(phnum):
        base = phdr_off + i * phentsize
        p_type, p_flags = struct.unpack(">II", data[base:base + 8])
        p_off, _, _, p_filesz, p_memsz, _ = struct.unpack(
            ">QQQQQQ", data[base + 8:base + 56])
        name = PT_NAMES.get(p_type, f"0x{p_type:08x}")
        print(f"  [{i}] {name:<11} offset 0x{p_off:<9x}"
              f" in file 0x{p_filesz:<9x} in memory 0x{p_memsz:<9x}"
              f" flags 0x{p_flags:x}")
        found[p_type] = (p_off, p_filesz)
    return found


def process_param(data, elf_off, found):
    """Parse sys_process_param if it is present and readable."""
    print("  sys_process_param:", end=" ")
    seg = found.get(0x60000001)
    if seg is None:
        print("no segment")
        return
    off, filesz = seg
    if filesz == 0:
        print("segment present, no contents")
        return
    if elf_off != 0:
        print(f"present, 0x{filesz:x} bytes, encrypted inside the SELF")
        return

    blob = data[off:off + filesz].ljust(32, b"\0")
    size, magic, version, sdk_version, prio, stack, pagesize, _ = \
        struct.unpack(">8I", blob[:32])
    print()
    print(f"    size 0x{size:x}, magic 0x{magic:x}, version {version},"
          f" SDK 0x{sdk_version:x}")
    print(f"    main thread priority {prio}, its stack 0x{stack:x},"
          f" malloc page size 0x{pagesize:x}")


def main(paths):
    for path in paths:
        print(f"=== {path} ===")
        try:
            data = open(path, "rb").read()
            elf_off, phdr_off, phentsize, phnum = read_headers(data)
            found = segments(data, phdr_off, phentsize, phnum)
            process_param(data, elf_off, found)
        except (OSError, ValueError, struct.error) as err:
            print(f"  cannot parse: {err}")
        print()


if __name__ == "__main__":
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    main(sys.argv[1:])
