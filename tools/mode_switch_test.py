#!/usr/bin/env python3
"""Duman testi: gercek mod -> koruma modu -> long mode gecisi Unicorn ile calisiyor mu?
Assembler: gcc -m32? (gas .code16 ile) as + ld -Ttext=0x7C00 + objcopy."""
import struct, subprocess, sys, os
from unicorn import *
from unicorn.x86_const import *

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BUILD = os.path.join(ROOT, "build")
os.makedirs(BUILD, exist_ok=True)
SRC = os.path.join(ROOT, "tests", "mode_switch.s")

o = os.path.join(BUILD, "mode_switch.o")
elf = os.path.join(BUILD, "mode_switch.elf")
binf = os.path.join(BUILD, "mode_switch.bin")
subprocess.check_call(["gcc", "-c", SRC, "-o", o])
subprocess.check_call(["ld", "-Ttext=0x7C00", "-o", elf, o])
subprocess.check_call(["objcopy", "-O", "binary", elf, binf])

# hlt adresini sembolden bul
out = subprocess.check_output(["nm", "-n", elf]).decode()
hlt_addr = None
for line in out.splitlines():
    if line.endswith(" stop_hlt"):
        hlt_addr = int(line.split()[0], 16)
assert hlt_addr, "stop_hlt sembolu bulunamadi"

code = open(binf, "rb").read()
mu = Uc(UC_ARCH_X86, UC_MODE_16)
mu.mem_map(0x0, 0x1000000)
mu.mem_write(0x7C00, code)
mu.reg_write(UC_X86_REG_CS, 0)
mu.reg_write(UC_X86_REG_DS, 0)
mu.reg_write(UC_X86_REG_ES, 0)
mu.reg_write(UC_X86_REG_SS, 0)
mu.reg_write(UC_X86_REG_SP, 0x7C00)
mu.reg_write(UC_X86_REG_IP, 0x7C00)

try:
    mu.emu_start(0x7C00, hlt_addr, timeout=5 * UC_SECOND_SCALE, count=1_000_000)
    marker = struct.unpack("<Q", bytes(mu.mem_read(0x400000, 8)))[0]
    print(f"MARKER=0x{marker:x}")
    if marker == 0x1122334455667788:
        print("PASS: long mode'a gecis calisiyor")
        sys.exit(0)
    print("FAIL: beklenen degerler yok")
    sys.exit(1)
except UcError as e:
    print(f"FAIL: {e}")
    sys.exit(1)
