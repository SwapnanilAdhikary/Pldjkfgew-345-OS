; Pldjkfgew@345 OS stage2 — real mode loader -> protected mode -> kernel
; Memory map (no overlaps):
;   0x07C00-0x07DFF  MBR
;   0x07E00-0x08DFF  stage2 (8 sectors / 4 KiB)
;   0x09000          boot_info
;   0x10000          kernel temp buffer (copied to 0x100000 in PM)
;   0x90000          SigilFS image (32 sectors, below EBDA)
[BITS 16]
org 0x7E00

%include "boot.inc"

%define KERNEL_TMP_SEG   0x1000     ; phys 0x10000
%define SIGILFS_TMP_SEG  0x9000     ; phys 0x90000
%define SIGILFS_PHYS     0x90000

start16:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00          ; stack below MBR, away from stage2 code
    mov [boot_drive], dl
    ; silence PC speaker left on by MBR
    in al, 0x61
    and al, 0xFC
    out 0x61, al
    sti

    mov ax, 0x0003
    int 0x10

    call enable_a20

    ; Load kernel -> 0x10000 (256 KiB max), copied to 0x100000 in PM
    mov eax, KERNEL_LBA
    mov cx, KERNEL_SECTORS
    mov word [dap_seg], KERNEL_TMP_SEG
    mov word [dap_off], 0
    call read_lba
    jc disk_fail

    ; Load SigilFS -> 0x20000
    mov eax, SIGILFS_LBA
    mov cx, SIGILFS_SECTORS
    mov word [dap_seg], SIGILFS_TMP_SEG
    mov word [dap_off], 0
    call read_lba
    jc disk_fail

    ; boot_info
    mov di, BOOT_INFO_ADDR
    mov dword [di], BOOT_INFO_MAGIC
    mov dword [di+4], 262144
    mov al, [boot_drive]
    mov [di+8], al
    mov dword [di+12], SIGILFS_PHYS
    mov dword [di+16], SIGILFS_SECTORS

    cli
    lgdt [gdt_desc]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp 0x08:pm_entry

disk_fail:
    mov si, msg_disk
    call puts_rm
    cli
    hlt
    jmp $

puts_rm:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    int 0x10
    jmp puts_rm
.done:
    ret

; read_lba: EAX=start LBA, CX=sector count; buffer in dap_seg:dap_off
; Chunked reads (64 sectors max per transfer).
read_lba:
    push ax
    push bx
    push cx
    push dx
    push si
    push di
    mov di, ax              ; current LBA
.rd_loop:
    jcxz .rd_ok
    mov dx, 64
    cmp cx, dx
    jae .rd_n
    mov dx, cx
.rd_n:
    push dx                 ; chunk size
    mov ax, di
    mov [dap_lba], eax
    pop dx
    push dx
    mov [dap_cnt], dx
    mov byte [dap_size], 0x10
    mov byte [dap_rsv], 0
    mov ah, 0x42
    mov dl, [boot_drive]
    mov si, dap
    int 0x13
    pop dx                  ; chunk size
    jc .rd_err
    mov ax, [dap_seg]
    push dx
    shl dx, 5               ; sectors * 32 paragraphs
    add ax, dx
    mov [dap_seg], ax
    pop dx
    add di, dx
    sub cx, dx
    jmp .rd_loop
.rd_ok:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    clc
    ret
.rd_err:
    pop di
    pop si
    pop dx
    pop cx
    pop bx
    pop ax
    stc
    ret

enable_a20:
    in al, 0x92
    or al, 2
    out 0x92, al
    ret

msg_disk: db 'stage2: disk read failed', 13, 10, 0
boot_drive: db 0

align 4
dap:
dap_size: db 0x10
dap_rsv:  db 0
dap_cnt:  dw 0
dap_off:  dw 0
dap_seg:  dw 0
dap_lba:  dd 0
          dd 0

align 8
gdt:
    dq 0
    dq 0x00CF9A000000FFFF   ; 0x08 code
    dq 0x00CF92000000FFFF   ; 0x10 data
gdt_desc:
    dw gdt_desc - gdt - 1
    dd gdt

[BITS 32]
pm_entry:
    mov ax, 0x10
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, 0x90000

    mov esi, 0x10000
    mov edi, KERNEL_LOAD_ADDR
    mov ecx, KERNEL_SECTORS * 128
    rep movsd

    mov ebx, BOOT_INFO_ADDR
    mov eax, KERNEL_LOAD_ADDR
    jmp eax

times (STAGE2_SECTORS * 512) - ($ - $$) db 0
