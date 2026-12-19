#!/usr/bin/env python3
"""LUMOS.IMG -> lumos.iso (El Torito, 1.44MB floppy emulasyonu).

Duzen (ISO9660 + El Torito):
  LBA0-15  sistem alani (bosluk)
  LBA16    ISO9660 Primary Volume Descriptor
  LBA17    El Torito Boot Record ("EL TORITO SPECIFICATION")
  LBA18    Volume Descriptor Set Terminator
  LBA19    Boot Catalog (validation + default entry)
  LBA20    Kok dizin (., ..)
  LBA21    L-type path table (little-endian)
  LBA22    M-type path table (big-endian)
  LBA32+   LUMOS.IMG (720 x 2048B)

BIOS: El Torito floppy emulasyonu (media=2, 1.44MB, 18 spt / 2 head)
saglar; stage1 CHS fallback'imiz bu geometriyle birebir eslesir.
Dogrulama: SeaBIOS src/cdrom.c + pycdlib eltorito.py ile tutarli.
"""
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG_PATH = os.path.join(ROOT, "build", "lumos.img")
OUT_PATH = os.path.join(ROOT, "lumos.iso")

SEC = 2048
PVD_LBA = 16
BOOTREC_LBA = 17
TERM_LBA = 18
CAT_LBA = 19
ROOT_LBA = 20
LPATH_LBA = 21
MPATH_LBA = 22
IMG_LBA = 32


def both32(v):
    return struct.pack("<I", v) + struct.pack(">I", v)


def both16(v):
    return struct.pack("<H", v) + struct.pack(">H", v)


def date7():
    """2026-12-19 12:00:00 GMT (yil-1900, ay, gun, ss, dd, sn, gmt)."""
    return bytes((126, 12, 19, 12, 0, 0, 0))


def dir_record(extent, size, flags, name):
    """ISO9660 dizin kaydi (ECMA-119 §9.1)."""
    n = len(name)
    ln = 33 + n + (0 if n % 2 else 1)   # cift sinirla hizala
    r = bytearray(ln)
    r[0] = ln
    r[1] = 0                            # extended attribute length
    struct.pack_into("<I", r, 2, extent)
    struct.pack_into(">I", r, 6, extent)
    struct.pack_into("<I", r, 10, size)
    struct.pack_into(">I", r, 14, size)
    r[18:25] = date7()                  # recording date
    r[25] = flags                       # bit1 = dizin
    r[26] = 1                           # unit size
    r[27] = 0                           # gap size
    struct.pack_into("<H", r, 28, 1)    # volume sequence (LE)
    struct.pack_into(">H", r, 30, 1)    # volume sequence (BE)
    r[32] = n
    r[33:33 + n] = name
    return bytes(r)


def pvd(total_lba):
    b = bytearray(SEC)
    b[0] = 1
    b[1:6] = b"CD001"
    b[6] = 1
    b[8:40] = b"LUMOS".ljust(32)            # system identifier
    b[40:72] = b"LUMOS".ljust(32)           # volume identifier
    b[72:80] = b"\x00" * 8                 # volume space size (dolu asagida)
    b[80:88] = both32(total_lba)
    b[120:124] = both16(SEC)                # logical block size
    b[124:132] = both32(10)                 # path table size
    struct.pack_into("<I", b, 132, LPATH_LBA)   # L-type (LE)
    struct.pack_into(">I", b, 140, MPATH_LBA)   # M-type (BE)
    rec = dir_record(ROOT_LBA, SEC, 2, b"\x00")
    b[156:156 + len(rec)] = rec             # kok dizin kaydi
    b[813:820] = date7()                    # olusturma
    b[820:827] = date7()                    # degistirme
    b[841] = 1                              # dosya yapisi surumu
    return bytes(b)


def boot_record():
    b = bytearray(SEC)
    b[0] = 0
    b[1:6] = b"CD001"
    b[6] = 1
    b[7:30] = b"EL TORITO SPECIFICATION"    # [30] = 0 (null sonlandirici)
    struct.pack_into("<I", b, 71, CAT_LBA)
    struct.pack_into(">I", b, 75, CAT_LBA)
    return bytes(b)


def terminator():
    b = bytearray(SEC)
    b[0] = 0xFF
    b[1:6] = b"CD001"
    b[6] = 1
    return bytes(b)


def le_sum(data):
    s = 0
    for i in range(0, len(data), 2):
        s += data[i] | (data[i + 1] << 8)
    return s & 0xFFFF


def catalog():
    b = bytearray(SEC)

    # --- validation entry (32 bayt) ---
    ve = struct.pack("<BBH24sHBB", 1, 0x00, 0,
                     b"LUMOS EL TORITO BOOT".ljust(24), 0, 0x55, 0xAA)
    # checksum: LE kelimelerin negasyonu; tam kayit toplami 0 -> pycdlib uyumu
    cks = (-le_sum(ve)) & 0xFFFF
    ve = struct.pack("<BBH24sHBB", 1, 0x00, 0,
                     b"LUMOS EL TORITO BOOT".ljust(24), cks, 0x55, 0xAA)
    assert le_sum(ve) == 0, "validation checksum"
    b[0:32] = ve

    # --- default entry (32 bayt) ---
    # 0x88 bootable, media=2 (1.44MB floppy), load=0x07C0, tip=0,
    # sector count=4 (ilk 4x512B = 1 CD sector), LBA=boot imaji
    de = struct.pack("<BBHBBHI", 0x88, 2, 0x07C0, 0, 0, 4, IMG_LBA)
    b[32:48] = de
    return bytes(b)


def path_table(endian, root_lba):
    fmt = "<I" if endian == "le" else ">I"
    b = bytearray(10)
    b[0] = 1                               # name length
    b[1] = 0                               # extended attr
    struct.pack_into(fmt, b, 2, root_lba)  # extent
    struct.pack_into(fmt, b, 6, 1)         # parent = kok
    b[8] = 0                               # isim: 0x00 = kok
    b[9] = 0                               # dolgu
    return bytes(b)


def root_dir():
    b = bytearray(SEC)
    dot = dir_record(ROOT_LBA, SEC, 2, b"\x00")     # .
    dotdot = dir_record(ROOT_LBA, SEC, 2, b"\x01")   # ..
    b[0:len(dot)] = dot
    b[len(dot):len(dot) + len(dotdot)] = dotdot
    return bytes(b)


def main():
    if not os.path.exists(IMG_PATH):
        print("build/lumos.img yok — once 'make'", file=sys.stderr)
        return 1
    img = open(IMG_PATH, "rb").read()
    if len(img) % SEC:
        img += b"\x00" * (SEC - len(img) % SEC)
    img_sectors = len(img) // SEC
    total = IMG_LBA + img_sectors

    out = bytearray(total * SEC)

    def put(lba, data):
        out[lba * SEC:lba * SEC + len(data)] = data

    put(PVD_LBA, pvd(total))
    put(BOOTREC_LBA, boot_record())
    put(TERM_LBA, terminator())
    put(CAT_LBA, catalog())
    put(ROOT_LBA, root_dir())
    put(LPATH_LBA, path_table("le", ROOT_LBA))
    put(MPATH_LBA, path_table("be", ROOT_LBA))
    put(IMG_LBA, img)

    with open(OUT_PATH, "wb") as f:
        f.write(out)

    print(f"lumos.iso: {len(out)} bayt ({total} sector), "
          f"imaj LBA{IMG_LBA} + {img_sectors} sector")
    return 0


if __name__ == "__main__":
    sys.exit(main())
