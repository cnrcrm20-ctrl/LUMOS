# LUMOS — sıfırdan işletim sistemi (x86_64, kendi bootloader'ı ile)
CC      := gcc
LD      := ld
OBJCOPY := objcopy
PY      := python3
VPY     := .venv/bin/python
BUILD   := build

CFLAGS  := -ffreestanding -fno-builtin -fno-stack-protector -fno-pie \
           -fno-asynchronous-unwind-tables -fno-unwind-tables \
           -m64 -mno-red-zone -mno-mmx -mno-sse -mno-sse2 -mno-80387 \
           -O2 -Wall -Wextra -Ikernel -Ithird_party

KOBJS := $(BUILD)/entry_64.o $(BUILD)/kernel.o $(BUILD)/fb.o

.PHONY: all test smoke clean

all: $(BUILD)/lumos.img

$(BUILD):
	mkdir -p $(BUILD)

# --- bootloader (16-bit stage1 + stage2 -> flat binary) ---
$(BUILD)/boot.o: boot/boot.s | $(BUILD)
	$(CC) -c -o $@ $<

$(BUILD)/boot.elf: $(BUILD)/boot.o boot/boot.ld
	$(LD) -T boot/boot.ld -o $@ $(BUILD)/boot.o

$(BUILD)/boot.bin: $(BUILD)/boot.elf
	$(OBJCOPY) -O binary $< $@

# --- cekirdek (64-bit, freestanding) ---
$(BUILD)/entry_64.o: kernel/entry_64.S | $(BUILD)
	$(CC) -c -o $@ $<

$(BUILD)/%.o: kernel/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/kernel.elf: $(KOBJS) kernel/linker.ld
	$(LD) -nostdlib -T kernel/linker.ld -o $@ $(KOBJS)

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	$(OBJCOPY) -O binary $< $@

# --- disk imaji ---
$(BUILD)/lumos.img: $(BUILD)/boot.bin $(BUILD)/kernel.bin tools/mkimage.py
	$(PY) tools/mkimage.py

# --- testler ---
test: $(BUILD)/lumos.img
	$(VPY) tools/boot_test.py

smoke:
	$(VPY) tools/mode_switch_test.py

clean:
	rm -rf $(BUILD)
