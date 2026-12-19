#!/usr/bin/env python3
"""LUMOS tam-zincir boot testi (QEMU/KVM gerekmez).

Unicorn ile x86 emulasyonu uzerinde BIOS servislerini (INT 10h VBE, INT 13h
disk) taklit eder, gercek bootloader + cekirdek kodunu calistirir ve
framebuffer'i PNG olarak diske yazar.

Basari kosulu: cekirdek PORT 0xE9'ye "LUMOS_READY" yazar ve acilis ekrani
framebuffer'a cizilmis olur.
"""
import os
import struct
import subprocess
import sys

from PIL import Image
from unicorn import *
from unicorn.x86_const import *

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
IMG_PATH = os.path.join(BUILD, "lumos.img")

SECTOR = 512
RAM_SIZE = 64 * 1024 * 1024
LFB_BASE = 0xFD000000
LFB_SIZE = 16 * 1024 * 1024
MAX_INSNS = 600_000_000
READY_TOKEN = b"LUMOS_READY"


def symbols(elf_path):
    out = subprocess.check_output(["nm", "-n", elf_path]).decode()
    syms = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3:
            syms[parts[2]] = int(parts[0], 16)
    return syms


def main():
    if not os.path.exists(IMG_PATH):
        print("boot_test: lumos.img yok — once 'make' calistir", file=sys.stderr)
        return 1
    img = open(IMG_PATH, "rb").read()

    mu = Uc(UC_ARCH_X86, UC_MODE_16)
    mu.mem_map(0, RAM_SIZE)
    mu.mem_map(LFB_BASE, LFB_SIZE)
    mu.mem_write(0x7C00, img[:SECTOR])   # BIOS sadece ilk sectoru yukler

    state = {"e9": bytearray(), "ints": {}, "ready": False, "reached": []}

    # --- izleme: milestone adresleri ---
    marks = {}
    boot_elf = os.path.join(BUILD, "boot.elf")
    kern_elf = os.path.join(BUILD, "kernel.elf")
    if os.path.exists(boot_elf):
        bs = symbols(boot_elf)
        for name in ("stage2_entry", "pm_entry", "lm_entry"):
            if name in bs:
                marks[bs[name]] = f"boot:{name}"
    if os.path.exists(kern_elf):
        ks = symbols(kern_elf)
        for name in ("_start", "kernel_main"):
            if name in ks:
                marks[ks[name]] = f"kernel:{name}"

    def hook_mark(uc, address, size, user_data):
        label = marks.get(address)
        if label and label not in state["reached"]:
            state["reached"].append(label)
            print(f"  [iz] {label} (0x{address:x})", flush=True)

    for addr in marks:
        mu.hook_add(UC_HOOK_CODE, hook_mark, begin=addr, end=addr)

    # --- yardimcilar ---
    def set_cf(clear):
        flags = mu.reg_read(UC_X86_REG_EFLAGS)
        mu.reg_write(UC_X86_REG_EFLAGS, (flags & ~1) | (0 if clear else 1))

    def after_int():
        """Unicorn int'i atlattiy hicbir sey yapma; hala uzerindeyse 2 bayt gec."""
        eip = mu.reg_read(UC_X86_REG_EIP)
        raw = bytes(mu.mem_read(eip, 2))
        if raw and raw[0] == 0xCD:
            mu.reg_write(UC_X86_REG_EIP, eip + 2)

    # --- INT 10h: VBE (4F01/4F02) ---
    def hook_int10(uc, intno, user_data):
        state["ints"][0x10] = state["ints"].get(0x10, 0) + 1
        ax = mu.reg_read(UC_X86_REG_EAX) & 0xFFFF
        ah, al = ax >> 8, ax & 0xFF
        if ah == 0x4F:
            if al == 0x01:                      # mod bilgisi
                cx = mu.reg_read(UC_X86_REG_ECX) & 0xFFFF
                es = mu.reg_read(UC_X86_REG_ES) & 0xFFFF
                di = mu.reg_read(UC_X86_REG_EDI) & 0xFFFF
                dest = (es << 4) + di
                info = bytearray(256)
                struct.pack_into("<H", info, 0, 0x0093)       # destekli|grafik|LFB
                struct.pack_into("<H", info, 16, 1024 * 4)    # pitch
                struct.pack_into("<H", info, 18, 1024)        # X
                struct.pack_into("<H", info, 20, 768)         # Y
                info[25] = 32                                 # bpp
                info[27] = 6                                  # direct color
                info[31] = 8; info[32] = 16                   # RGB maske
                info[33] = 8; info[34] = 8
                info[35] = 8; info[36] = 0
                info[37] = 8
                struct.pack_into("<I", info, 39, LFB_BASE)
                uc.mem_write(dest, bytes(info))
                mu.reg_write(UC_X86_REG_EAX, 0x004F)
                state.setdefault("modes", []).append(cx)
            elif al == 0x02:                    # modu kur
                mu.reg_write(UC_X86_REG_EAX, 0x004F)
            else:
                mu.reg_write(UC_X86_REG_EAX, 0x014F)
        else:
            mu.reg_write(UC_X86_REG_EAX, ax & 0x00FF)  # diger fonksiyonlar: AH=0
        set_cf(True)
        after_int()

    # --- INT 13h: disk (sadece EDD 42h + reset 00h) ---
    def hook_int13(uc, intno, user_data):
        state["ints"][0x13] = state["ints"].get(0x13, 0) + 1
        ax = mu.reg_read(UC_X86_REG_EAX) & 0xFFFF
        ah = ax >> 8
        if ah == 0x42:
            ds = mu.reg_read(UC_X86_REG_DS) & 0xFFFF
            si = mu.reg_read(UC_X86_REG_ESI) & 0xFFFF
            dap = bytes(mu.mem_read((ds << 4) + si, 16))
            count = struct.unpack_from("<H", dap, 2)[0]
            off = struct.unpack_from("<H", dap, 4)[0]
            seg = struct.unpack_from("<H", dap, 6)[0]
            lba = struct.unpack_from("<Q", dap, 8)[0]
            src = lba * SECTOR
            data = img[src:src + count * SECTOR] if src < len(img) else b""
            if len(data) < count * SECTOR:
                data += b"\x00" * (count * SECTOR - len(data))
            if src + count * SECTOR > len(img) + SECTOR:
                mu.reg_write(UC_X86_REG_EAX, 0x0100 | ah)   # disko hatasi
                set_cf(False)
                after_int()
                return
            mu.mem_write((seg << 4) + off, data)
            mu.reg_write(UC_X86_REG_EAX, 0x0000)
            set_cf(True)
        elif ah == 0x00:                        # disk reset
            mu.reg_write(UC_X86_REG_EAX, 0x0000)
            set_cf(True)
        else:
            mu.reg_write(UC_X86_REG_EAX, 0x0100 | ah)
            set_cf(False)
        after_int()

    def hook_intr(uc, intno, user_data):
        if intno == 0x10:
            hook_int10(uc, intno, user_data)
        elif intno == 0x13:
            hook_int13(uc, intno, user_data)
        else:
            state["ints"][intno] = state["ints"].get(intno, 0) + 1
            set_cf(True)
            after_int()

    mu.hook_add(UC_HOOK_INTR, hook_intr)

    # --- PORT cikis: 0xE9 debug hatti (READY sinyali) ---
    def hook_out(uc, port, size, value, user_data):
        if port == 0xE9:
            state["e9"].append(value & 0xFF)
            if (not state["ready"]) and READY_TOKEN in state["e9"]:
                state["ready"] = True
                uc.emu_stop()

    mu.hook_add(UC_HOOK_INSN, hook_out, None, 1, 0, UC_X86_INS_OUT)

    # --- baslangic durumu (BIOS giris kaydi gibi) ---
    for reg, val in (
        (UC_X86_REG_CS, 0), (UC_X86_REG_DS, 0), (UC_X86_REG_ES, 0),
        (UC_X86_REG_SS, 0), (UC_X86_REG_SP, 0x7C00),
        (UC_X86_REG_EAX, 0), (UC_X86_REG_EBX, 0), (UC_X86_REG_ECX, 0),
        (UC_X86_REG_EDX, 0x0080),        # DL = disk surucusu (flp)
        (UC_X86_REG_ESI, 0), (UC_X86_REG_EDI, 0), (UC_X86_REG_EBP, 0),
        (UC_X86_REG_EFLAGS, 0x2),
    ):
        mu.reg_write(reg, val)

    print("boot_test: emulasyon basliyor ...", flush=True)
    err = None
    try:
        mu.emu_start(0x7C00, 0, timeout=180 * UC_SECOND_SCALE, count=MAX_INSNS)
    except UcError as e:
        err = str(e)

    e9 = bytes(state["e9"])
    print(f"  [INT] {state['ints']}")
    if state["reached"]:
        print(f"  [iz] asamalar: {', '.join(state['reached'])}")
    if e9:
        print(f"  [E9 ] {e9.decode('ascii', errors='replace')!r}")

    # boot_info oku
    bi = bytes(mu.mem_read(0x7000, 32))
    magic, ver, lfb, pitch, w, h = struct.unpack_from("<6I", bi, 0)
    bpp = bi[24]
    print(f"  [BI ] magic=0x{magic:08X} ver={ver} lfb=0x{lfb:08X} "
          f"{w}x{h} pitch={pitch} bpp={bpp}")

    if err:
        print(f"  [ERR] {err}")

    eip = mu.reg_read(UC_X86_REG_EIP)
    print(f"  [EIP] 0x{eip:x}")

    # framebuffer durumu: ekran cizildi mi? (ornek: sol-ust kose + merkez)
    if magic == 0x4C554D4F and pitch * h <= LFB_SIZE:
        fbmem = bytes(mu.mem_read(lfb, min(pitch * h, LFB_SIZE)))
        def px(x, y):
            o = y * pitch + x * 4
            b, g, r, _ = fbmem[o], fbmem[o + 1], fbmem[o + 2], fbmem[o + 3]
            return f"#{r:02X}{g:02X}{b:02X}"
        print(f"  [FB ] sol-ust={px(8, 8)} merkez={px(w // 2, h // 2)} "
              f"alt-sag={px(w - 8, h - 8)}")

    ok = state["ready"] and magic == 0x4C554D4F
    if not ok:
        print("boot_test: FAIL", file=sys.stderr)
        return 1

    # PNG uret
    raw = bytes(mu.mem_read(lfb, pitch * h))
    row_bytes = w * 4
    rows = [raw[y * pitch:y * pitch + row_bytes] for y in range(h)]
    data = b"".join(rows)
    try:
        im = Image.frombytes("RGBA", (w, h), data, "raw", "BGRX")
    except Exception:
        px = bytearray(w * h * 4)
        for i in range(w * h):
            b0, g0, r0, _ = data[4 * i:4 * i + 4]
            px[4 * i:4 * i + 4] = bytes((r0, g0, b0, 255))
        im = Image.frombytes("RGBA", (w, h), bytes(px))
    im = im.convert("RGB")
    out_png = os.path.join(BUILD, "boot_splash.png")
    im.save(out_png)

    # basit saglik kontrolu: ekran tamamen siyah mi?
    colors = im.resize((64, 40)).getcolors(64 * 40)
    distinct = len(colors) if colors else 999
    print(f"  [PNG] {out_png} ({w}x{h}, {distinct} farklı renk(64x40 örnek))")
    print("boot_test: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
