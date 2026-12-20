#!/usr/bin/env python3
"""LUMOS disk imaji uretici: stage1+stage2 | baslik | cekirdek |1.44MiB dolgu."""
import os
import struct
import sys

SECTOR = 512
STAGE2_SECTORS = 16          # stage1 bunu LBA 1..16'dan okur
HEADER_LBA = 17
KERNEL_LBA = 18
IMG_SECTORS = 2880           # 1.44MiB klasik floppy geometrisi
IMG_BYTES = IMG_SECTORS * SECTOR

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")


def die(msg: str) -> None:
    print(f"mkimage: HATA: {msg}", file=sys.stderr)
    sys.exit(1)


def main() -> None:
    boot_path = os.path.join(BUILD, "boot.bin")
    kern_path = os.path.join(BUILD, "kernel.bin")
    if not os.path.exists(boot_path):
        die(f"{boot_path} yok — once 'make' calistir")
    if not os.path.exists(kern_path):
        die(f"{kern_path} yok — once 'make' calistir")

    boot = open(boot_path, "rb").read()
    kernel = open(kern_path, "rb").read()

    if len(boot) < SECTOR:
        die("boot.bin cok kucuk")
    if boot[510:512] != b"\x55\xAA":
        die("stage1 imzasi (0x55AA) yok")
    if len(boot) > (1 + STAGE2_SECTORS) * SECTOR:
        die(f"boot.bin {len(boot)} bayt, sinir {(1 + STAGE2_SECTORS) * SECTOR}")

    ksec = (len(kernel) + SECTOR - 1) // SECTOR
    if ksec == 0:
        die("cekirdek bos")
    LOAD_WINDOW = 0x9E000 - 0x20000       # BIOS EBDA alti gecici yukleme alani
    if len(kernel) > LOAD_WINDOW:
        die(f"cekirdek {len(kernel)} bayt, yukleme penceresi {LOAD_WINDOW} bayti asti "
            "(assets kucultulmeli)")

    head = struct.pack("<4sIII", b"LUMK", ksec, len(kernel), 0x20000)
    header = head + b"\x00" * (SECTOR - len(head))

    img = bytearray()
    img += boot.ljust((1 + STAGE2_SECTORS) * SECTOR, b"\x00")
    img += header
    img += kernel.ljust(ksec * SECTOR, b"\x00")

    if len(img) > IMG_BYTES:
        die(f"icerik {len(img)} bayt, imaj {IMG_BYTES} bayti asti "
            f"(cekirdek {len(kernel)} bayt)")
    img += b"\x00" * (IMG_BYTES - len(img))

    out = os.path.join(BUILD, "lumos.img")
    with open(out, "wb") as f:
        f.write(img)

    print(f"mkimage: {out}")
    print(f"  stage1+stage2 : {(1 + STAGE2_SECTORS) * SECTOR} bayt "
          f"(LBA 0..{STAGE2_SECTORS})")
    print(f"  baslik        : LBA {HEADER_LBA} (LUMK, {ksec} sector)")
    print(f"  cekirdek      : LBA {KERNEL_LBA}, {len(kernel)} bayt / {ksec} sector")
    print(f"  toplam imaj   : {len(img)} bayt ({IMG_SECTORS} sector)")


if __name__ == "__main__":
    main()
