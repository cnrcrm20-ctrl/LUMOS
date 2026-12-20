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
           -O2 -Wall -Wextra -Ikernel -Ithird_party -I$(BUILD)/gen

KOBJS := $(BUILD)/entry_64.o $(BUILD)/kernel.o $(BUILD)/fb.o \
         $(BUILD)/oobe.o $(BUILD)/shell.o $(BUILD)/kbd.o \
         $(BUILD)/settings.o $(BUILD)/apps.o $(BUILD)/fontatlas.o $(BUILD)/assets.o \
         $(BUILD)/texts.o

ASSETS_PNG := assets/logo.png $(wildcard assets/icons/*.png)

.PHONY: all assets test smoke iso clean

all: $(BUILD)/lumos.img

$(BUILD):
	mkdir -p $(BUILD)

# --- varlıklar (PNG üretimi + C'ye gömme) ---
assets: $(ASSETS_PNG) $(BUILD)/gen/assets.c $(BUILD)/gen/texts.c

$(ASSETS_PNG) &: tools/gen_assets.py third_party/fonts/Poppins-SemiBold.ttf
	$(VPY) tools/gen_assets.py

$(BUILD)/gen/assets.c $(BUILD)/gen/assets.h &: $(ASSETS_PNG) tools/png2c.py
	$(VPY) tools/png2c.py

# --- bootloader (16-bit stage1 + stage2 -> flat binary) ---
$(BUILD)/boot.o: boot/boot.s | $(BUILD)
	$(CC) -c -o $@ $<

$(BUILD)/boot.elf: $(BUILD)/boot.o boot/boot.ld
	$(LD) -T boot/boot.ld -o $@ $(BUILD)/boot.o

$(BUILD)/boot.bin: $(BUILD)/boot.elf
	$(OBJCOPY) -O binary $< $@

# --- çekirdek (64-bit, freestanding) ---
$(BUILD)/entry_64.o: kernel/entry_64.S | $(BUILD)
	$(CC) -c -o $@ $<

$(BUILD)/%.o: kernel/%.c $(BUILD)/gen/assets.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/gen/texts.c $(BUILD)/gen/texts.h &: $(BUILD)/gen/assets.c tools/png2c.py
	$(VPY) tools/png2c.py --alpha4

# uretilmis basliklara bagimlilik (texts.h kernel/shell tarafinda kullanilir)
$(BUILD)/kernel.o $(BUILD)/shell.o $(BUILD)/oobe.o: $(BUILD)/gen/texts.h $(BUILD)/gen/assets.h
$(BUILD)/fb.o: $(BUILD)/gen/fontatlas.h
$(BUILD)/apps.o: $(BUILD)/gen/fontatlas.h

# --- Poppins glif atlası (tüm arayüz metni) ---
$(BUILD)/gen/fontatlas.c $(BUILD)/gen/fontatlas.h &: tools/gen_fontatlas.py \
		third_party/fonts/Poppins-Regular.ttf third_party/fonts/Poppins-SemiBold.ttf
	$(VPY) tools/gen_fontatlas.py

$(BUILD)/fontatlas.o: $(BUILD)/gen/fontatlas.c $(BUILD)/gen/fontatlas.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/texts.o: $(BUILD)/gen/texts.c $(BUILD)/gen/texts.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/assets.o: $(BUILD)/gen/assets.c $(BUILD)/gen/assets.h | $(BUILD)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/kernel.elf: $(KOBJS) kernel/linker.ld
	$(LD) -nostdlib -T kernel/linker.ld -o $@ $(KOBJS)

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	$(OBJCOPY) -O binary $< $@

# --- disk imajı + ISO ---
$(BUILD)/lumos.img: $(BUILD)/boot.bin $(BUILD)/kernel.bin tools/mkimage.py
	$(PY) tools/mkimage.py

iso: $(BUILD)/lumos.img tools/mkis0.py
	$(PY) tools/mkis0.py

# --- testler ---
test: $(BUILD)/lumos.img
	$(VPY) tools/boot_test.py

smoke:
	$(VPY) tools/mode_switch_test.py

clean:
	rm -rf $(BUILD)
