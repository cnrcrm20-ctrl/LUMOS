#!/usr/bin/env python3
"""LUMOS.IMG -> lumos.iso (ISO9660 + El Torito, gercek dosya agaci).

Duzen (ISO9660 + El Torito):
  LBA0-15  sistem alani (bos)
  LBA16    ISO9660 Primary Volume Descriptor
  LBA17    El Torito Boot Record ("EL TORITO SPECIFICATION")
  LBA18    Volume Descriptor Set Terminator
  LBA19    Boot Catalog (validation + default entry)
  LBA20    Kok dizin (., .., README.TXT, LUMOS.IMG, DOCS, GORSELLER, SDK)
  LBA21    L-type path table (kok + alt dizinler)
  LBA22    M-type path table
  LBA23    DOCS/ dizini      (KULLANIM.TXT, HARITA.TXT)
  LBA24    GORSELLER/ dizini (OOBE, MASAUSTU, TARAYICI, AYARLAR .PNG)
  LBA25    SDK/ dizini       (SDK.TXT, ORNEK.C, KONSOL.C, LAPP.PY, ...)
  LBA26+   dosya verisi (sira ile), en sonda LUMOS.IMG (El Torito imaji)

BIOS: El Torito floppy emulasyonu (media=2, 1.44MB, 18 spt / 2 head);
default entry LBA dinamik olarak imajin kendisini gosterir.
Dogrulama: SeaBIOS src/cdrom.c + pycdlib eltorito.py ile tutarli.
"""
import os
import struct
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
IMG_PATH = os.path.join(ROOT, "build", "lumos.img")
OUT_PATH = os.path.join(ROOT, "lumos.iso")
ISO_DIR = os.path.join(ROOT, "docs", "iso")
SDK_DIR = os.path.join(ROOT, "sdk")
SHOT_DIR = os.path.join(ROOT, "build")

SEC = 2048
PVD_LBA = 16
BOOTREC_LBA = 17
TERM_LBA = 18
CAT_LBA = 19
ROOT_LBA = 20
LPATH_LBA = 21
MPATH_LBA = 22
FIRST_DIR_LBA = 23          # DOCS, GORSELLER, SDK (3 dizin)
FIRST_FILE_LBA = 26         # dosya verisi buradan baslar


def both32(v):
    return struct.pack("<I", v) + struct.pack(">I", v)


def both16(v):
    return struct.pack("<H", v) + struct.pack(">H", v)


def date7():
    """2026-12-19 12:00:00 GMT (yil-1900, ay, gun, ss, dd, sn, gmt)."""
    return bytes((126, 12, 19, 12, 0, 0, 0))


def dir_record(extent, size, flags, name):
    """ISO9660 dizin kaydi (ECMA-119 §9.1). name bytes."""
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


def stamp17():
    """17 bayt tarih damgasi:7 veri +10 bayt rezerve (ECMA-119 §9.1.5)."""
    return date7() + b"\x00" * 10


def pvd(total_lba, path_size, root_rec):
    """ECMA-119 Primary Volume Descriptor (alan offsetlari birebir)."""
    b = bytearray(SEC)
    b[0] = 1
    b[1:6] = b"CD001"
    b[6] = 1
    b[8:40] = b"LUMOS".ljust(32)            #8  system identifier
    b[40:72] = b"LUMOS".ljust(32)           #40 volume identifier
    b[80:88] = both32(total_lba)            #80 volume space size
    b[120:124] = both16(1)                  #120 volume set size
    b[124:128] = both16(1)                  #124 volume sequence number
    b[128:132] = both16(SEC)                #128 logical block size
    b[132:140] = both32(path_size)          #132 path table size
    struct.pack_into("<I", b, 140, LPATH_LBA)   #140 L-type (LE)
    struct.pack_into(">I", b, 148, MPATH_LBA)   #148 M-type (BE)
    b[156:156 + len(root_rec)] = root_rec       #156 kok dizin kaydi (34B)
    b[798:815] = stamp17()                  #798 olusturma
    b[815:832] = stamp17()                  #815 degistirme
    b[866] = 1                              #866 dosya yapisi surumu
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


def catalog(img_lba, img_sectors):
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
    de = struct.pack("<BBHBBHI", 0x88, 2, 0x07C0, 0, 0, 4, img_lba)
    b[32:48] = de
    assert img_sectors > 0
    return bytes(b)


def path_table(endian, entries):
    """entries: [(name_bytes, lba, parent_num), ...] — kok ilk, sirali.
    Yapi: len(1) extattr(1) extent(4) parent(2) name(n) [pad]."""
    fmt = "<I" if endian == "le" else ">I"
    pfmt = "<H" if endian == "le" else ">H"
    b = bytearray()
    for name, lba, parent in entries:
        e = bytearray(8 + len(name))
        e[0] = len(name)
        e[1] = 0
        struct.pack_into(fmt, e, 2, lba)
        struct.pack_into(pfmt, e, 6, parent)
        e[8:8 + len(name)] = name
        if len(e) % 2:
            e += b"\x00"
        b += e
    # PVD'deki path table size ALANIGEN boyuttur (dolgu hariç)
    return bytes(b)


def iso_name(filename):
    """Dosya adini ISO9660 seviye-1'e cevir (buyuk harf, ;1 surumu)."""
    base = os.path.splitext(filename)[0]
    ext = os.path.splitext(filename)[1]
    clean = "".join(c for c in (base + ext).upper()
                    if c.isalnum() or c in "._-")
    return clean.encode("ascii") + b";1"


def clean_dirname(name):
    return name.upper().encode("ascii")


def pad_sector(data):
    if len(data) % SEC:
        data += b"\x00" * (SEC - len(data) % SEC)
    return data


def collect_tree():
    """Kok ve alt dizinlerin icerigi: [(dirpath, [dosya adlari])] + icerik."""
    def read(path):
        with open(path, "rb") as f:
            return f.read()

    # --- kaynak dosyalar ---
    sdk_files = {
        "SDK.TXT": read(os.path.join(SDK_DIR, "README.md")),
        "ORNEK.C": read(os.path.join(SDK_DIR, "android", "ornek.c")),
        "KONSOL.C": read(os.path.join(SDK_DIR, "console",
                                      "ornek_pong.c")),
        "LAPP.PY": read(os.path.join(ROOT, "tools", "lapp.py")),
        "SDK.H": read(os.path.join(SDK_DIR, "android", "lumos_sdk.h")),
        "OYUN.H": read(os.path.join(SDK_DIR, "console", "lumos_game.h")),
    }
    docs_files = {
        "KULLANIM.TXT": read(os.path.join(ISO_DIR, "KULLANIM.TXT")),
        "HARITA.TXT": read(os.path.join(ISO_DIR, "HARITA.TXT")),
    }

    # --- ekran goruntuleri (varsa; yoksa 1x1 PNG damgasi) ---
    tiny_png = bytes.fromhex(
        "89504e470d0a1a0a0000000d494844520000000100000001080600000"
        "01f15c4890000000d49444154789c6360000000020001e221bc3300000"
        "00049454e44ae426082")
    shots = {
        "OOBE.PNG": "shot_oobe_modes.png",
        "MASAUSTU.PNG": "shot_shell_desktop.png",
        "TARAYICI.PNG": "shot_app_browser.png",
        "AYARLAR.PNG": "shot_app_settings.png",
    }
    gallery = {}
    for out_name, src in shots.items():
        p = os.path.join(SHOT_DIR, src)
        gallery[out_name] = read(p) if os.path.exists(p) else tiny_png

    root_files = {
        "README.TXT": read(os.path.join(ISO_DIR, "README.TXT")),
    }
    return root_files, docs_files, gallery, sdk_files


def main():
    if not os.path.exists(IMG_PATH):
        print("build/lumos.img yok — once 'make'", file=sys.stderr)
        return 1
    img = pad_sector(open(IMG_PATH, "rb").read())
    img_sectors = len(img) // SEC

    root_files, docs_files, gallery_files, sdk_files = collect_tree()

    # --- dizinler (isim sirasi: DOCS < GORSELLER < SDK) ---
    dirs = [
        ("DOCS", docs_files),
        ("GORSELLER", gallery_files),
        ("SDK", sdk_files),
    ]

    # --- dosya verisi LBA'larini ata ---
    lba = FIRST_FILE_LBA
    file_lba = {}      # (dir_adi, dosya_adi) -> (lba, size)
    for dname, files in dirs:
        for fname in sorted(files):
            size = len(files[fname])
            file_lba[(dname, fname)] = (lba, size)
            lba += max(1, (size + SEC - 1) // SEC)
    for fname in sorted(root_files):
        size = len(root_files[fname])
        file_lba[("", fname)] = (lba, size)
        lba += max(1, (size + SEC - 1) // SEC)

    img_lba = lba
    lba += img_sectors
    total = lba

    dir_lba = {d[0]: FIRST_DIR_LBA + i for i, d in enumerate(dirs)}

    # --- dizin kayitlari ---
    def name_rec(dname, fname):
        return iso_name(fname)

    def build_dir(dname, files, parent_lba, is_root=False):
        b = bytearray()
        self_lba = ROOT_LBA if is_root else dir_lba[dname]
        dot = dir_record(self_lba, SEC, 2, b"\x00")
        dotdot = dir_record(parent_lba, SEC, 2, b"\x01")
        b += dot + dotdot
        entries = []
        if is_root:
            for d2, _f in dirs:
                # alt dizin kaydi: size = bir tam ISO sectoru (2048)
                entries.append((clean_dirname(d2), dir_lba[d2], SEC, True))
            for fname in sorted(root_files):
                flba, fsize = file_lba[("", fname)]
                entries.append((iso_name(fname), flba, fsize, False))
            # LUMOS.IMG de bir dosya kaydi (El Torito imaji ile ayni extent)
            entries.append((iso_name("LUMOS.IMG"), img_lba,
                            len(open(IMG_PATH, "rb").read()), False))
        else:
            for fname in sorted(files):
                flba, fsize = file_lba[(dname, fname)]
                entries.append((iso_name(fname), flba, fsize, False))
        entries.sort(key=lambda e: e[0])
        for nm, ext, size, isdir in entries:
            b += dir_record(ext, size, 2 if isdir else 0, nm)
        return pad_sector(bytes(b))

    root_rec_entries = []
    # PVD icin kok kaydi (extent=kok, size=SEC, isim \x00)
    root_rec = dir_record(ROOT_LBA, SEC, 2, b"\x00")

    # --- path tablolari: kok + alt dizinler (isim sirasi) ---
    pt_entries = [(b"\x00", ROOT_LBA, 1)]
    for dname, _f in sorted(dirs, key=lambda d: d[0]):
        pt_entries.append((clean_dirname(dname), dir_lba[dname], 1))
    lpath = path_table("le", pt_entries)
    mpath = path_table("be", pt_entries)
    path_size = len(lpath)          # gercek boyut (dolgu hariç)
    lpath = pad_sector(lpath)
    mpath = pad_sector(mpath)

    # --- yaz ---
    out = bytearray(total * SEC)

    def put(lba_, data):
        out[lba_ * SEC:lba_ * SEC + len(data)] = data

    put(PVD_LBA, pvd(total, path_size, root_rec))
    put(BOOTREC_LBA, boot_record())
    put(TERM_LBA, terminator())
    put(CAT_LBA, catalog(img_lba, img_sectors))
    put(ROOT_LBA, build_dir("", root_files, ROOT_LBA, is_root=True))
    put(LPATH_LBA, lpath)
    put(MPATH_LBA, mpath)
    for dname, files in dirs:
        put(dir_lba[dname], build_dir(dname, files, ROOT_LBA))
        for fname in sorted(files):
            flba, _size = file_lba[(dname, fname)]
            put(flba, pad_sector(files[fname]))
    for fname in sorted(root_files):
        flba, _size = file_lba[("", fname)]
        put(flba, pad_sector(root_files[fname]))
    put(img_lba, img)

    with open(OUT_PATH, "wb") as f:
        f.write(out)

    nfiles = sum(len(d[1]) for d in dirs) + len(root_files)
    print(f"lumos.iso: {len(out)} bayt ({total} sector), "
          f"{nfiles} dosya + 3 dizin, imaj LBA{img_lba} + {img_sectors}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
