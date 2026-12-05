MAGIC    equ 0x1BADB002            ; equ = names a constant (nothing is written to the file)
FLAGS    equ (1 << 0) | (1 << 1)   ; bit 0 and bit 1 -> 0x3
CHECKSUM equ -(MAGIC + FLAGS)

section .multiboot                 ; separate section, placed first by the linker
align 4                            ; start on a multiple of 4
    dd MAGIC                       ; writes 4 bytes
    dd FLAGS                       ; writes the next 4
    dd CHECKSUM                    ; writes the next 4

section .bss                ; reserved but empty area
align 16                    ; start address multiple of 16
stack_bottom:               ; a label = a name for an address
    resb 16384              ; REServe 16384 Bytes (16 KiB), nothing written
stack_top:                  ; address right AFTER the 16 KiB = top of the stack

section .text               ; executable code section
global _start               ; makes _start visible to the linker
extern kernel_main          ; kernel_main is defined elsewhere (in C)

_start:
    mov esp, stack_top      ; stack ready: esp points to its top
    call kernel_main        ; hand over to C

    cli                     ; if kernel_main returns: disable interrupts
.hang:
    hlt                     ; halt the CPU
    jmp .hang               ; if it wakes up (NMI), halt again