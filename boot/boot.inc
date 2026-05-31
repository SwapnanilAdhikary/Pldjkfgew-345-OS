; Pldjkfgew@345 OS boot constants (included by mbr.asm and stage2.asm)

%ifndef BOOT_INC
%define BOOT_INC

; Memory map
%define STAGE2_LOAD_ADDR    0x7E00
%define KERNEL_LOAD_ADDR    0x100000
%define BOOT_INFO_ADDR      0x9000
%define BOOT_INFO_MAGIC     0x54524E59  ; 'TRNY'

; Disk layout (sectors, LBA) — patched by build-disk.sh / stage2 embed
%define STAGE2_LBA          1
%define STAGE2_SECTORS      8
%define KERNEL_LBA          9
%define KERNEL_SECTORS      512
%define SIGILFS_LBA         521
%define SIGILFS_SECTORS     32

; Kernel magic at entry
%define KERNEL_MAGIC        0x4B454E4C  ; 'KENL'

%endif
