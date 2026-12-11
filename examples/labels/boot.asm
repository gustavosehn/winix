section .multiboot
align 4
dd 0x1BADB002
dd 0x10007
dd -(0x1BADB002 + 0x10007)
dd 0x00100000
dd 0x00100000
dd 0
dd 0
dd 0x00100030
dd 0
dd 1024
dd 768
dd 32

section .text
global _start
extern kernel_main

_start:
    mov esp, stack_top
    mov ebp, stack_top
    push ebx
    call kernel_main
.hang:
    cli
    hlt
    jmp .hang

section .bss
align 16
stack_bottom:
    resb 16384
stack_top:
