# Pldjkfgew@345 OS on macOS

## Install

```bash
xcode-select --install
brew install nasm qemu i686-elf-gcc i686-elf-binutils
```

If `i686-elf-gcc` is unavailable:

```bash
brew tap messense/macos-cross-toolchains
brew install i686-elf-gcc i686-elf-binutils
```

Optional GDB: `brew install i386-elf-gdb` (use `i386-elf-gdb` in place of `i686-elf-gdb`).

## Daily workflow

```bash
make doctor && make test && make image && make run
```

## QEMU PC speaker

`make run` passes:

```
-audiodev coreaudio,id=snd0 -machine pcspk-audiodev=snd0
```

## GDB

Terminal 1: `make debug`  
Terminal 2:

```bash
$(brew --prefix)/opt/i686-elf/bin/i686-elf-gdb build/kernel.elf
(gdb) target remote :1234
(gdb) break kernel_main
```

## Apple Silicon

`qemu-system-i386` uses TCG; same commands as Intel Macs.

## Linux appendix

```bash
sudo apt install nasm qemu-system-x86 gcc-multilib
# use i686-elf toolchain built from osdev guides
```
