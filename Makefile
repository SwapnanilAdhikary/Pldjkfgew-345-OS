# Pldjkfgew@345 OS — macOS build (Homebrew toolchain)

BREW_PREFIX  := $(shell brew --prefix 2>/dev/null)
GCC_PREFIX   := $(shell brew --prefix i686-elf-gcc 2>/dev/null)
BINUTIL_PREFIX := $(shell brew --prefix i686-elf-binutils 2>/dev/null)
CC      := $(GCC_PREFIX)/bin/i686-elf-gcc
LD      := $(BINUTIL_PREFIX)/bin/i686-elf-ld
OBJCOPY := $(BINUTIL_PREFIX)/bin/i686-elf-objcopy
GDB     := $(BINUTIL_PREFIX)/bin/i686-elf-gdb
AS      := nasm
QEMU    := qemu-system-i386

BUILD   := build
BOOT    := boot
KERNEL  := kernel
FS      := fs

CFLAGS  := -ffreestanding -O2 -Wall -Wextra -std=gnu11 \
           -fno-stack-protector -fno-pic -fno-pie -m32 \
           -I$(KERNEL) -I$(KERNEL)/mm -I$(KERNEL)/shell -I$(KERNEL)/weird \
           -I$(KERNEL)/gui -I$(FS) -Iinclude
ASFLAGS := -f elf32
NASM_BOOT := -f bin

KERNEL_C := $(wildcard $(KERNEL)/*.c) \
            $(wildcard $(KERNEL)/mm/*.c) \
            $(wildcard $(KERNEL)/shell/*.c) \
            $(wildcard $(KERNEL)/weird/*.c) \
            $(wildcard $(KERNEL)/gui/*.c) \
            $(wildcard $(FS)/*.c)

KERNEL_ASM := $(KERNEL)/entry.asm $(KERNEL)/gdt.asm $(KERNEL)/isr.asm
KERNEL_C_SRC := $(filter-out $(FS)/sigilfs_format.c,$(wildcard $(FS)/*.c))
KERNEL_OBJ := $(patsubst $(KERNEL)/%.c,$(BUILD)/kernel/%.o,$(wildcard $(KERNEL)/*.c)) \
              $(patsubst $(KERNEL)/mm/%.c,$(BUILD)/kernel/mm/%.o,$(wildcard $(KERNEL)/mm/*.c)) \
              $(patsubst $(KERNEL)/shell/%.c,$(BUILD)/kernel/shell/%.o,$(wildcard $(KERNEL)/shell/*.c)) \
              $(patsubst $(KERNEL)/weird/%.c,$(BUILD)/kernel/weird/%.o,$(wildcard $(KERNEL)/weird/*.c)) \
              $(patsubst $(KERNEL)/gui/%.c,$(BUILD)/kernel/gui/%.o,$(wildcard $(KERNEL)/gui/*.c)) \
              $(patsubst $(FS)/%.c,$(BUILD)/fs/%.o,$(KERNEL_C_SRC)) \
              $(BUILD)/kernel/entry.o $(BUILD)/kernel/gdt_asm.o $(BUILD)/kernel/isr.o

.PHONY: all doctor boot-mbr boot-stage2 kernel image run debug size-mbr test clean

all: doctor image

doctor:
	@echo "=== Pldjkfgew@345 OS doctor (macOS) ==="
	@command -v $(AS) >/dev/null || (echo "MISSING: nasm — brew install nasm" && exit 1)
	@command -v $(QEMU) >/dev/null || (echo "MISSING: qemu — brew install qemu" && exit 1)
	@command -v $(CC) >/dev/null || (echo "MISSING: i686-elf-gcc — brew install i686-elf-gcc or tap messense/macos-cross-toolchains" && exit 1)
	@test -x "$(LD)" || command -v $(LD) >/dev/null || (echo "MISSING: i686-elf-ld — brew install i686-elf-binutils" && exit 1)
	@$(AS) -v 2>&1 | head -1
	@$(CC) --version 2>&1 | head -1
	@echo "OK: toolchain present"

$(BUILD):
	mkdir -p $(BUILD) $(BUILD)/kernel/mm $(BUILD)/kernel/shell $(BUILD)/kernel/weird $(BUILD)/kernel/gui $(BUILD)/fs

boot-mbr: $(BUILD)/mbr.bin size-mbr

$(BUILD)/mbr.bin: $(BOOT)/mbr.asm $(BOOT)/boot.inc | $(BUILD)
	$(AS) $(NASM_BOOT) -o $@ $< -I$(BOOT)

size-mbr: $(BUILD)/mbr.bin
	@sz=$$(wc -c < $(BUILD)/mbr.bin | tr -d ' '); \
	if [ "$$sz" -gt 512 ]; then \
	  echo "FATAL: mbr.bin is $$sz bytes (max 512)"; exit 1; \
	elif [ "$$sz" -lt 512 ]; then \
	  echo "WARN: mbr.bin is $$sz bytes (padding to 512 in image)"; \
	else echo "OK: mbr.bin is 512 bytes"; fi

boot-stage2: $(BUILD)/stage2.bin

$(BUILD)/stage2.bin: $(BOOT)/stage2.asm $(BOOT)/boot.inc | $(BUILD)
	$(AS) $(NASM_BOOT) -o $@ $< -I$(BOOT)

ICON_GEN := kernel/gui/icon_data.c kernel/gui/icons.h

icons:
	python3 tools/gen-icons.py

$(ICON_GEN): tools/gen-icons.py
	python3 tools/gen-icons.py

kernel: icons $(BUILD)/kernel.elf

$(BUILD)/kernel/entry.o: $(KERNEL)/entry.asm
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD)/kernel/gdt_asm.o: $(KERNEL)/gdt.asm
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD)/kernel/isr.o: $(KERNEL)/isr.asm
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) -o $@ $<

$(BUILD)/kernel/%.o: $(KERNEL)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/kernel/mm/%.o: $(KERNEL)/mm/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/kernel/shell/%.o: $(KERNEL)/shell/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/kernel/weird/%.o: $(KERNEL)/weird/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/kernel/gui/%.o: $(KERNEL)/gui/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

$(BUILD)/fs/%.o: $(FS)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c -o $@ $<

# entry.o MUST be first so kernel.bin at 0x100000 starts at kernel_entry
$(BUILD)/kernel.elf: $(BUILD)/kernel/entry.o $(filter-out $(BUILD)/kernel/entry.o,$(KERNEL_OBJ)) linker.ld
	$(LD) -T linker.ld -nostdlib -o $@ $(BUILD)/kernel/entry.o $(filter-out $(BUILD)/kernel/entry.o,$(KERNEL_OBJ))
	$(OBJCOPY) -O binary $@ $(BUILD)/kernel.bin

image: boot-mbr boot-stage2 kernel $(BUILD)/sigilfs.bin
	./tools/build-disk.sh

$(BUILD)/sigilfs.bin:
	./tools/mk-sigilfs.sh $@

run: image
	$(QEMU) -drive format=raw,file=$(BUILD)/pldjk345.img,if=ide -m 256 \
	  -no-reboot -no-shutdown -vga std \
	  -audiodev coreaudio,id=snd0 -machine pcspk-audiodev=snd0 \
	  -display cocoa -monitor none

debug: image
	$(QEMU) -drive format=raw,file=$(BUILD)/pldjk345.img,if=ide -m 32 \
	  -no-reboot -no-shutdown -s -S \
	  -audiodev coreaudio,id=snd0 -machine pcspk-audiodev=snd0

test: $(BUILD)
	clang -std=c11 -Wall -Wextra -I$(KERNEL)/shell -o $(BUILD)/test_syllables \
	  tests/test_syllables.c kernel/shell/syllables.c
	./$(BUILD)/test_syllables
	clang -std=c11 -Wall -Wextra -o $(BUILD)/test_dispatch_qa tests/test_dispatch_qa.c
	./$(BUILD)/test_dispatch_qa

qa: doctor test image
	@echo "=== QA: image sizes ==="
	@wc -c $(BUILD)/mbr.bin $(BUILD)/stage2.bin $(BUILD)/kernel.bin $(BUILD)/pldjk345.img
	@echo "=== QA: QEMU boot screendump (15s) ==="
	@rm -f /tmp/qmon.sock /tmp/qa_boot.ppm
	@qemu-system-i386 -drive format=raw,file=$(BUILD)/pldjk345.img,if=ide -m 128 -vga std \
	  -no-reboot -no-shutdown -display none -monitor unix:/tmp/qmon.sock,server,nowait &
	@sleep 15
	@python3 -c "import socket,time;s=socket.socket(socket.AF_UNIX);s.connect('/tmp/qmon.sock');s.sendall(b'screendump /tmp/qa_boot.ppm\n');time.sleep(2);s.close()" 2>/dev/null || true
	@pkill -f "qemu-system-i386.*pldjk345.img" 2>/dev/null || true
	@python3 tools/qa-screendump.py /tmp/qa_boot.ppm
	@echo "=== QA done ==="

clean:
	rm -rf $(BUILD)
