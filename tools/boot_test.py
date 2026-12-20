#!/usr/bin/env python3
"""LUMOS tam-zincir boot testi (QEMU/KVM gerekmez).

Senaryolar:
  varsayilan     OOBE akisi: kart sec -> onay -> Bitir -> masaustu shell
  --mode X       OOBE'de X modunu sec (touch|tv|console)
  --scenario noinput   Klavye yok ekranini tetikler, sonra akis devam eder
  --chs          INT13 EDD'yi bastirir: her sey CHS ile yuklenir (ISO boot yolu)
  + her calistirmada kalıcılık testi: ikinci boot'ta OOBE atlanir

Cikti: build/shot_*.png + PASS/FAIL.
"""
import argparse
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
MAX_INSNS = 2_000_000_000
READY_TOKEN = b"LUMOS_READY"

SPC = 18          # sektör/iz (floppy)
HEADS = 2


def symbols(elf_path):
    out = subprocess.check_output(["nm", "-n", elf_path]).decode()
    syms = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3:
            syms[parts[2]] = int(parts[0], 16)
    return syms


def default_cmos():
    """RTC kayitlari: 12:34 (BCD) — saat gosterimi testi icin."""
    return {0x00: 0x00, 0x02: 0x34, 0x04: 0x12, 0x06: 0x01,
            0x07: 0x19, 0x08: 0x12, 0x09: 0x26}


class Machine:
    def __init__(self, img, cmos, target_mode=0, scenario="default",
                 chs=False, inject=True):
        self.img = img
        self.cmos = cmos               # paylasilir (kalıcılık testi icin)
        self.target_mode = target_mode
        self.scenario = scenario
        self.chs = chs                 # True => AH=42 hep basarisiz
        self.inject = inject

        self.e9 = bytearray()
        self.log = bytearray()
        self.events = []
        self.shots = []
        self.stopped = False
        self.kbd_queue = []
        self.kbd_resp = None           # kontrolcu/komut cevabi
        self.fail_kbd = (scenario == "noinput")
        self.cmos_idx = 0
        self.tour = 0
        self.marks = {}
        self.err = None

        self.mu = Uc(UC_ARCH_X86, UC_MODE_16)
        self.mu.mem_map(0, RAM_SIZE)
        self.mu.mem_map(LFB_BASE, LFB_SIZE)
        self.mu.mem_write(0x7C00, img[:SECTOR])

        self._install_hooks()

    # ---------------------------------------------------------- hook'lar
    def _install_hooks(self):
        mu = self.mu

        boot_elf = os.path.join(BUILD, "boot.elf")
        kern_elf = os.path.join(BUILD, "kernel.elf")
        if os.path.exists(boot_elf):
            bs = symbols(boot_elf)
            for name in ("stage2_entry", "pm_entry", "lm_entry"):
                if name in bs:
                    self.marks[bs[name]] = f"boot:{name}"
        if os.path.exists(kern_elf):
            ks = symbols(kern_elf)
            for name in ("_start", "kernel_main"):
                if name in ks:
                    self.marks[ks[name]] = f"kernel:{name}"

        def hook_mark(uc, address, size, ud):
            label = self.marks.get(address)
            if label and label not in self.events:
                print(f"  [iz] {label}", flush=True)

        for addr in self.marks:
            mu.hook_add(UC_HOOK_CODE, hook_mark, begin=addr, end=addr)

        bf = bs.get("boot_fail") if os.path.exists(boot_elf) else None
        if bf:
            def hook_fail(uc, address, size, ud):
                print(f"  [FAIL] boot_fail @0x{address:x}", flush=True)
                uc.emu_stop()
            mu.hook_add(UC_HOOK_CODE, hook_fail, begin=bf, end=bf)

        mu.hook_add(UC_HOOK_INTR, self._on_intr)
        mu.hook_add(UC_HOOK_INSN, self._on_in, None, 1, 0, UC_X86_INS_IN)
        mu.hook_add(UC_HOOK_INSN, self._on_out, None, 1, 0, UC_X86_INS_OUT)

    def _set_cf(self, clear):
        flags = self.mu.reg_read(UC_X86_REG_EFLAGS)
        self.mu.reg_write(UC_X86_REG_EFLAGS,
                          (flags & ~1) | (0 if clear else 1))

    def _after_int(self):
        eip = self.mu.reg_read(UC_X86_REG_EIP)
        raw = bytes(self.mu.mem_read(eip, 2))
        if raw and raw[0] == 0xCD:
            self.mu.reg_write(UC_X86_REG_EIP, eip + 2)

    # ------------------------------------------------------- INT 10h/13h
    def _on_intr(self, uc, intno, ud):
        if intno == 0x10:
            self._int10()
        elif intno == 0x13:
            self._int13()
        else:
            self._set_cf(True)
            self._after_int()

    def _int10(self):
        mu = self.mu
        ax = mu.reg_read(UC_X86_REG_EAX) & 0xFFFF
        ah, al = ax >> 8, ax & 0xFF
        if ah == 0x4F:
            if al == 0x01:
                es = mu.reg_read(UC_X86_REG_ES) & 0xFFFF
                di = mu.reg_read(UC_X86_REG_EDI) & 0xFFFF
                dest = (es << 4) + di
                info = bytearray(256)
                struct.pack_into("<H", info, 0, 0x0093)
                struct.pack_into("<H", info, 16, 1024 * 4)
                struct.pack_into("<H", info, 18, 1024)
                struct.pack_into("<H", info, 20, 768)
                info[25] = 32
                info[27] = 6
                info[31] = 8; info[32] = 16
                info[33] = 8; info[34] = 8
                info[35] = 8; info[36] = 0
                info[37] = 8
                struct.pack_into("<I", info, 39, LFB_BASE)
                uc_mem = self.mu
                uc_mem.mem_write(dest, bytes(info))
                mu.reg_write(UC_X86_REG_EAX, 0x004F)
            elif al == 0x02:
                mu.reg_write(UC_X86_REG_EAX, 0x004F)
            else:
                mu.reg_write(UC_X86_REG_EAX, 0x014F)
        else:
            mu.reg_write(UC_X86_REG_EAX, ax & 0x00FF)
        self._set_cf(True)
        self._after_int()

    def _disk_read(self, lba, count, dest):
        src = lba * SECTOR
        data = self.img[src:src + count * SECTOR] if src < len(self.img) else b""
        if len(data) < count * SECTOR:
            data += b"\x00" * (count * SECTOR - len(data))
        if src >= len(self.img):
            return False
        self.mu.mem_write(dest, data)
        return True

    def _int13(self):
        mu = self.mu
        ax = mu.reg_read(UC_X86_REG_EAX) & 0xFFFF
        ah = ax >> 8
        if os.environ.get("CHSG"):
            cx = mu.reg_read(UC_X86_REG_ECX) & 0xFFFF
            dx = mu.reg_read(UC_X86_REG_EDX) & 0xFFFF
            bx = mu.reg_read(UC_X86_REG_EBX) & 0xFFFF
            print(f"  [13] ah=0x{ah:02x} cx=0x{cx:04x} dx=0x{dx:04x} "
                  f"bx=0x{bx:04x} chs={self.chs}", flush=True)
        if ah == 0x42:
            if self.chs:               # senaryo: EDD'yi bastir
                mu.reg_write(UC_X86_REG_EAX, 0x0100 | ah)
                self._set_cf(False)
                self._after_int()
                return
            ds = mu.reg_read(UC_X86_REG_DS) & 0xFFFF
            si = mu.reg_read(UC_X86_REG_ESI) & 0xFFFF
            dap = bytes(mu.mem_read((ds << 4) + si, 16))
            count = struct.unpack_from("<H", dap, 2)[0]
            off = struct.unpack_from("<H", dap, 4)[0]
            seg = struct.unpack_from("<H", dap, 6)[0]
            lba = struct.unpack_from("<Q", dap, 8)[0]
            ok = self._disk_read(lba, count, (seg << 4) + off)
            if ok:
                mu.reg_write(UC_X86_REG_EAX, 0x0000)
                self._set_cf(True)
            else:
                mu.reg_write(UC_X86_REG_EAX, 0x0100 | ah)
                self._set_cf(False)
        elif ah == 0x02:               # CHS okuma (18 spt, 2 head)
            cx = mu.reg_read(UC_X86_REG_ECX) & 0xFFFF
            dx = mu.reg_read(UC_X86_REG_EDX) & 0xFFFF
            bx = mu.reg_read(UC_X86_REG_EBX) & 0xFFFF
            es = mu.reg_read(UC_X86_REG_ES) & 0xFFFF
            cyl = ((cx >> 8) & 0xFF) | (((cx >> 14) & 0x3) << 8)
            sec = cx & 0x3F
            head = (dx >> 8) & 0xFF
            count = ax & 0xFF
            if sec < 1 or sec > SPC or head >= HEADS or count == 0:
                mu.reg_write(UC_X86_REG_EAX, 0x0400 | ah)
                self._set_cf(False)
            else:
                lba = (cyl * HEADS + head) * SPC + (sec - 1)
                ok = self._disk_read(lba, count, (es << 4) + bx)
                if ok:
                    mu.reg_write(UC_X86_REG_EAX, 0x0000)
                    self._set_cf(True)
                else:
                    mu.reg_write(UC_X86_REG_EAX, 0x0400 | ah)
                    self._set_cf(False)
        elif ah == 0x00:
            mu.reg_write(UC_X86_REG_EAX, 0x0000)
            self._set_cf(True)
        else:
            mu.reg_write(UC_X86_REG_EAX, 0x0100 | ah)
            self._set_cf(False)
        self._after_int()

    # ------------------------------------------------------- port erisimi
    def _on_in(self, uc, port, size, ud):
        if port == 0x64:
            st = 0x00
            if self.kbd_resp is not None or self.kbd_queue:
                st |= 0x01                # cikti hazir
            return st
        if port == 0x60:
            if self.kbd_resp is not None:
                v = self.kbd_resp
                self.kbd_resp = None
                if os.environ.get("KBG"):
                    print(f"  [IN:60] resp=0x{v:02x}", flush=True)
                return v
            if self.kbd_queue:
                v = self.kbd_queue.pop(0)
                if os.environ.get("KBG"):
                    print(f"  [IN:60] pop=0x{v:02x}", flush=True)
                return v
            return 0x00
        if port == 0x71:
            return self.cmos.get(self.cmos_idx, 0x00)
        if port == 0x70:
            return self.cmos_idx
        return 0xFF

    def _on_out(self, uc, port, size, value, ud):
        value &= 0xFF
        if port == 0xE9:
            self.e9.append(value)
            self.log.append(value)
            self._handle_e9()
        elif port == 0x64:
            if value == 0xAA:             # kontrolcu self-test
                self.kbd_resp = 0xFC if self.fail_kbd else 0x55
            elif value in (0xAE, 0xAD, 0xA7, 0xA8):
                self.kbd_resp = None
            else:
                self.kbd_resp = None
        elif port == 0x60:
            self.kbd_resp = 0xFA          # klavye ACK
        elif port == 0x70:
            self.cmos_idx = value & 0x7F
        elif port == 0x71:
            self.cmos[self.cmos_idx] = value

    # ------------------------------------------------------- olay senaryosu
    def _plan(self, evt):
        """Olay -> yapilacak islemler (ekran goruntusu / tus enjeksiyonu)."""
        if self.scenario == "apptour":
            return self._plan_tour(evt)
        m = self.target_mode
        rights = [0xE0, 0x4D, 0xE0, 0xCD] * m      # sag ok x m
        enter = [0x1C, 0x9C]
        right_ok = [0xE0, 0x4D, 0xE0, 0xCD]         # onayda Bitir'e gec

        if not self.inject:
            if evt.startswith(b"LUMOS_EVT:SHELL:"):
                return [("shot", "reboot_shell"), ("stop", None)]
            return []

        if evt == b"LUMOS_EVT:SPLASH_DONE\n":
            return [("shot", "splash")]
        if evt == b"LUMOS_EVT:NOINPUT\n":
            return [("shot", "noinput"), ("inject", enter)]
        if evt == b"LUMOS_EVT:MODES\n":
            return [("shot", "oobe_modes"), ("inject", rights + enter)]
        if evt == b"LUMOS_EVT:CONFIRM\n":
            return [("shot", "oobe_confirm"), ("inject", right_ok + enter)]
        if evt == b"LUMOS_EVT:SAVED\n":
            return [("shot", "settings_saved")]
        if evt.startswith(b"LUMOS_EVT:SHELL:"):
            name = evt.split(b":")[-1].strip().decode()
            return [("shot", f"shell_{name.lower()}"), ("stop", None)]
        return []

    def _plan_tour(self, evt):
        """Uygulama turu: Ayarlar -> Dosyalar -> txt -> Tarayici.
        Cekimler FRAME olaylarinda yapilir (ekran o an cizilmis olur)."""
        enter = [0x1C, 0x9C]
        esc = [0x01, 0x81]
        right = [0xE0, 0x4D, 0xE0, 0xCD]
        s = self.tour
        if s == 0 and evt.startswith(b"LUMOS_EVT:SHELL:"):
            self.tour = 1
            return [("inject", enter)]
        if s == 1 and evt == b"LUMOS_EVT:APP:FRAME:SETTINGS\n":
            self.tour = 2
            return [("shot", "app_settings"), ("inject", esc)]
        if s == 2 and evt == b"LUMOS_EVT:APP_BACK\n":
            self.tour = 3
            return [("inject", right)]
        if s == 3 and evt.startswith(b"LUMOS_EVT:SHELL:"):
            self.tour = 4
            return [("inject", enter)]
        if s == 4 and evt == b"LUMOS_EVT:APP:FILES\n":
            self.tour = 5
            return []
        if s == 5 and evt == b"LUMOS_EVT:APP:FRAME:FILES\n":
            self.tour = 6
            return [("shot", "app_files"), ("inject", enter)]
        if s == 6 and evt == b"LUMOS_EVT:APP:OPEN_FILE\n":
            self.tour = 7
            return []
        if s == 7 and evt == b"LUMOS_EVT:APP:FRAME:VIEWER\n":
            self.tour = 8
            return [("shot", "file_viewer"), ("inject", esc + esc)]
        if s == 8 and evt == b"LUMOS_EVT:APP_BACK\n":
            self.tour = 9
            return [("inject", right + right)]
        if s == 9 and evt.startswith(b"LUMOS_EVT:SHELL:"):
            self.tour = 10
            return [("inject", enter)]
        if s == 10 and evt == b"LUMOS_EVT:APP:BROWSER\n":
            self.tour = 11
            return []
        if s == 11 and evt == b"LUMOS_EVT:APP:FRAME:BROWSER\n":
            self.tour = 12
            return [("shot", "app_browser"), ("inject", esc)]
        if s == 12 and evt == b"LUMOS_EVT:APP_BACK\n":
            self.tour = 13
            return []
        if s == 13 and evt.startswith(b"LUMOS_EVT:SHELL:"):
            self.tour = 14
            return [("shot", "shell_final"), ("stop", None)]
        return []

    def _handle_e9(self):
        if b"\n" not in self.e9:
            return
        while b"\n" in self.e9:
            line, _, rest = self.e9.partition(b"\n")
            self.e9 = bytearray(rest)
            if not line.startswith(b"LUMOS_EVT:"):
                continue
            evt = bytes(line) + b"\n"
            self.events.append(evt)
            if os.environ.get("KBG"):
                print(f"  [E9 ] line={line!r} inject={self.inject}",
                      flush=True)
            try:
                plan = self._plan(evt)
            except Exception as ex:
                print(f"  [PLAN-ERR] {ex!r}", flush=True)
                plan = []
            if os.environ.get("KBG"):
                print(f"  [PLAN] {plan}", flush=True)
            for kind, arg in plan:
                try:
                    if kind == "shot":
                        self._shoot(arg)
                    elif kind == "inject":
                        print(f"  [INJ] {arg}", flush=True)
                        self.kbd_queue.extend(arg)
                    elif kind == "stop":
                        self.stopped = True
                        self.mu.emu_stop()
                except Exception as ex:
                    print(f"  [ACT-ERR] {kind}: {ex!r}", flush=True)
            if self.stopped:
                return

    def _shoot(self, name):
        bi = bytes(self.mu.mem_read(0x7000, 32))
        _magic, _ver, lfb, pitch, w, h = struct.unpack_from("<6I", bi, 0)
        if _magic != 0x4C554D4F:
            print(f"  [UYARI] {name}: boot_info gecersiz")
            return
        raw = bytes(self.mu.mem_read(lfb, pitch * h))
        rowb = w * 4
        data = b"".join(raw[y * pitch:y * pitch + rowb] for y in range(h))
        try:
            im = Image.frombytes("RGBA", (w, h), data, "raw", "BGRX")
        except Exception:
            px = bytearray(w * h * 4)
            for i in range(w * h):
                b0, g0, r0, _ = data[4 * i:4 * i + 4]
                px[4 * i:4 * i + 4] = bytes((r0, g0, b0, 255))
            im = Image.frombytes("RGBA", (w, h), bytes(px))
        out = os.path.join(BUILD, f"shot_{name}.png")
        im.convert("RGB").save(out)
        self.shots.append(out)
        print(f"  [PNG] {out}", flush=True)

    # ------------------------------------------------------------- calistir
    def run(self):
        for reg, val in (
            (UC_X86_REG_CS, 0), (UC_X86_REG_DS, 0), (UC_X86_REG_ES, 0),
            (UC_X86_REG_SS, 0), (UC_X86_REG_SP, 0x7C00),
            (UC_X86_REG_EAX, 0), (UC_X86_REG_EBX, 0), (UC_X86_REG_ECX, 0),
            (UC_X86_REG_EDX, 0x0080), (UC_X86_REG_ESI, 0),
            (UC_X86_REG_EDI, 0), (UC_X86_REG_EBP, 0),
            (UC_X86_REG_EFLAGS, 0x2),
        ):
            self.mu.reg_write(reg, val)

        print(f"boot_test: [{self.tag}] emulasyon basliyor ...", flush=True)
        try:
            self.mu.emu_start(0x7C00, 0, timeout=180 * UC_SECOND_SCALE,
                              count=MAX_INSNS)
        except UcError as e:
            self.err = str(e)
        return self

    @property
    def tag(self):
        t = f"mode={self.target_mode}"
        if self.scenario != "default":
            t += f", {self.scenario}"
        if self.chs:
            t += ", CHS"
        if not self.inject:
            t += ", yeniden-baslangic"
        return t

    def report(self):
        print(f"  [EVT] {[e.decode().strip() for e in self.events]}")
        try:
            eip = self.mu.reg_read(UC_X86_REG_EIP)
            print(f"  [DBG] kuyruk={self.kbd_queue} resp={self.kbd_resp} "
                  f"eip=0x{eip:x}")
        except Exception:
            pass
        e9all = bytes(self.e9)
        if e9all:
            print(f"  [E9 ] {e9all.decode('ascii', errors='replace')!r}")
        if self.err:
            print(f"  [ERR] {self.err}")


def expect(cond, msg, failures):
    if cond:
        print(f"  [OK ] {msg}")
    else:
        print(f"  [HATA] {msg}")
        failures.append(msg)


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--mode", choices=["touch", "tv", "console"],
                    default=None)
    ap.add_argument("--scenario", choices=["default", "noinput"],
                    default="default")
    ap.add_argument("--chs", action="store_true")
    args = ap.parse_args()

    if not os.path.exists(IMG_PATH):
        print("lumos.img yok — once 'make'", file=sys.stderr)
        return 1
    img = open(IMG_PATH, "rb").read()

    mode_ids = {"touch": 1, "tv": 2, "console": 3}
    target = mode_ids[args.mode] if args.mode else 0
    failures = []

    # ---- 1) OOBE akisi (secili mod) ----
    cmos = default_cmos()
    m1 = Machine(img, cmos, target_mode=target, scenario=args.scenario,
                 chs=args.chs, inject=True).run()
    m1.report()
    ev = m1.events
    expect(READY_TOKEN in bytes(m1.log) or
           any(b"SHELL:" in e for e in ev), "shell'e ulasildi", failures)
    expect(b"LUMOS_EVT:MODES\n" in ev, "OOBE mod ekrani gosterildi",
           failures)
    expect(b"LUMOS_EVT:CONFIRM\n" in ev, "onay ekrani gosterildi", failures)
    expect(b"LUMOS_EVT:SAVED\n" in ev, "tercih kalici yazildi", failures)
    if not args.chs or True:
        want = [b"LUMOS_EVT:SHELL:DESKTOP\n", b"LUMOS_EVT:SHELL:TOUCH\n",
                b"LUMOS_EVT:SHELL:TV\n", b"LUMOS_EVT:SHELL:CONSOLE\n"][target]
        expect(want in ev, f"dogru shell: {want.decode().strip()}",
               failures)
    expect(not m1.err, "hata yok", failures)

    # ---- 2) Kalıcılık: ikinci boot OOBE'yi atlamali ----
    m2 = Machine(img, cmos, target_mode=target, inject=False).run()
    m2.report()
    expect(b"LUMOS_EVT:MODES\n" not in m2.events,
           "ikinci boot: OOBE atlandi", failures)
    expect(any(b"SHELL:" in e for e in m2.events),
           "ikinci boot: dogrudan shell", failures)
    expect(not m2.err, "ikinci boot: hata yok", failures)

    # ---- 3) Ek senaryolar (varsayilan mod seti icin) ----
    if args.mode is None and args.scenario == "default" and not args.chs:
        for name, mid in (("touch", 1), ("tv", 2), ("console", 3)):
            c = default_cmos()
            m = Machine(img, c, target_mode=mid).run()
            m.report()
            expect(any(f"SHELL:{name.upper()}".encode() in e
                       for e in m.events), f"{name} shell'i", failures)
            expect(not m.err, f"{name}: hata yok", failures)

        # klavye yok ekranı
        c = default_cmos()
        m = Machine(img, c, scenario="noinput").run()
        m.report()
        expect(b"LUMOS_EVT:NOINPUT\n" in m.events,
               "cihaz baglama ekrani gosterildi", failures)
        expect(any(b"SHELL:" in e for e in m.events),
               "baglama sonrasi akis tamamlandi", failures)

        # CHS yolu (ISO boot'un kullandigi)
        c = default_cmos()
        m = Machine(img, c, chs=True).run()
        m.report()
        expect(any(b"SHELL:" in e for e in m.events),
               "CHS ile yukleme + shell", failures)
        expect(not m.err, "CHS: hata yok", failures)

    # --- uygulama turu: kartlar acilir, dosya birlestirme calisir ---
    mt = Machine(img, cmos=m1.cmos, scenario="apptour", inject=True)
    print("boot_test: apptour (uygulama turu) ...")
    mt.run()
    for nm in ("app_settings", "app_files", "file_viewer", "app_browser",
               "shell_final"):
        expect(os.path.exists(os.path.join(BUILD, f"shot_{nm}.png")),
               f"uygulama ekrani: {nm}", failures)
    expect(b"LUMOS_EVT:APP:SETTINGS\n" in mt.events,
           "Ayarlar uygulamasi acildi", failures)
    expect(b"LUMOS_EVT:APP:OPEN_FILE\n" in mt.events,
           "dosya birlestirme: txt kendi uygulamasinda acildi", failures)
    expect(b"LUMOS_EVT:APP:BROWSER\n" in mt.events,
           "tarayici uygulamasi acildi", failures)
    expect(not mt.err, "apptour: hata yok", failures)

    if failures:
        print(f"boot_test: FAIL ({len(failures)})")
        return 1
    print("boot_test: PASS")
    return 0


if __name__ == "__main__":
    sys.exit(main())
