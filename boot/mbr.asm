; Pldjkfgew@345 OS MBR — 512-byte triptych (cube+song, maze, stage2)
[BITS 16]
org 0x7C00

%define VGA   0xB800
; Scratch state in free low memory (0x0500-0x07FF), NOT inside the
; 0x7C00-0x7DFF boot sector where it would overwrite our own code.
%define STATE 0x0500

start:
    cld
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, 0x7C00
    mov [STATE], dl

    mov ax, 0x0003
    int 0x10
    mov ax, VGA
    mov es, ax
    xor di, di
    mov ax, 0x0720
    mov cx, 80*25
    rep stosw

    xor ax, ax
    mov [STATE+2], ax
    mov [STATE+4], ax
    mov [STATE+6], ax
    mov [STATE+8], ax
    mov [STATE+10], ax
    mov word [STATE+12], 0xACE1

    call spk_init
    jmp main_loop

; Turn PC speaker off (must run before leaving MBR)
spk_off:
    in al, 0x61
    and al, 0xFC
    out 0x61, al
    mov al, 0xB6
    out 0x43, al
    ret

spk_init:
    mov al, 0xB6
    out 0x43, al
    ret

spk_note:
    mov bx, [STATE+6]
    shl bx, 1
    mov ax, [notes+bx]
    test ax, ax
    jz spk_off
    out 0x42, al
    mov al, ah
    out 0x42, al
    in al, 0x61
    or al, 3
    out 0x61, al
    ret

notes: dw 0x4CE0,0x3E00,0x3400,0x2A00,0x2400,0x2000,0x1A00,0x1600

delay:
    mov cx, 0x4000
.d: loop .d
    ret

; DL=char  BH=row  BL=col
putc:
    push ax
    movzx di, bl
    movzx ax, bh
    imul ax, ax, 80
    add di, ax
    shl di, 1
    mov ah, 0x0E
    xchg al, dl
    mov [es:di], ax
    pop ax
    ret

main_loop:
    cmp word [STATE+10], 0
    jne do_maze
    call cube_frame
    inc word [STATE+8]
    cmp word [STATE+8], 18
    jb .nd
    mov word [STATE+8], 0
    inc word [STATE+6]
    and word [STATE+6], 7
    call spk_note
.nd:
    call delay
    inc word [STATE+4]
    cmp word [STATE+4], 90
    jb main_loop
    mov word [STATE+10], 1
    xor ax, ax
    mov [STATE+4], ax
    call spk_off
    mov ax, VGA
    mov es, ax
    xor di, di
    mov ax, 0x0720
    mov cx, 80*25
    rep stosw
    jmp main_loop

do_maze:
    call maze_draw
    call delay
    inc word [STATE+4]
    cmp word [STATE+4], 50
    jb main_loop
    jmp load_s2

sin4:
    movzx bx, al
    and bx, 15
    mov al, [stbl+bx]
    ret
stbl: db 0,1,2,3,4,5,6,7,7,6,5,4,3,2,1,0

cube_frame:
    mov ax, VGA
    mov es, ax
    mov di, 80*2*6
    mov cx, 80*10
    mov ax, 0x0720
    rep stosw
    inc word [STATE+2]
    mov cx, 8
    mov si, vt
.cv:
    push cx
    lodsw
    mov bx, ax
    lodsw
    mov dx, ax
    push si
    mov ax, bx
    sar ax, 5
    add ax, 38
    mov bl, al
    mov ax, dx
    sar ax, 5
    add ax, 11
    mov bh, al
    mov dl, '*'
    call putc
    pop si
    pop cx
    loop .cv
    ret

vt: dw 0,0, 0x180,0, 0x180,0x180, 0,0x180, 0,0, 0xE00,0, 0xE00,0xE00, 0,0xE00

maze_draw:
    mov cx, 12
    xor bx, bx
.md:
    mov ax, [STATE+12]
    imul ax, ax, 27713
    add ax, 17
    mov [STATE+12], ax
    test al, 1
    jnz .v
    mov dl, 0xC4
    jmp .dr
.v:
    mov dl, 0xB3
.dr:
    mov bh, 3
    add bh, bl
    mov bl, 5
    add bl, bh
    and bl, 74
    call putc
    inc bx
    loop .md
    ret

load_s2:
    call spk_off
    xor ax, ax
    mov es, ax          ; ES=0 (buffer segment) BEFORE loading AX
    mov bx, 0x7E00
    mov dl, [STATE]     ; boot drive
    mov dh, 0           ; head 0
    mov cx, 0x0002      ; cylinder 0, sector 2
    mov ax, 0x0208      ; AH=02 read, AL=08 sectors
    int 0x13
    jc .de
    jmp 0x7E00
.de:
    mov dl, 'E'
    xor bh, bh
    xor bl, bl
    call putc
    cli
    hlt

times 510-($-$$) db 0
dw 0xAA55
