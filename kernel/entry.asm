extern kernel_main

section .text.boot
bits 32

global kernel_entry
kernel_entry:
    mov esp, stack_top
    call kernel_main
.hang:
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:
