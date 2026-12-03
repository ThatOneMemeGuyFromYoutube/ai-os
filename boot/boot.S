.section .text.boot,"ax"
.align 4
/* Multiboot v1 header: keep this in the executable text section so it is
   guaranteed to be at the beginning of the kernel file. */
/* Request a preferred 640x480x32 linear RGB mode. The five words after
   the checksum reserve the a.out address-field slots (flag 16 is clear);
   graphics fields therefore begin at header offset 32 as Multiboot v1
   requires. mode_type=1 explicitly requests graphics, not text mode. */
.long 0x1BADB002
.long 0x00000007
.long -(0x1BADB002 + 0x00000007)
/* a.out address fields: unused because the kernel is an ELF image. */
.long 0
.long 0
.long 0
.long 0
.long 0
/* Graphics mode request: mode_type=1, width=640, height=480, depth=32. */
.long 1
.long 640
.long 480
.long 32

.global _start
.type _start,@function
_start:
    cli
    mov $stack_top, %esp
    /* Multiboot v1 supplies magic in EAX and the info pointer in EBX.
       Keep the stack 16-byte aligned before the two cdecl arguments. */
    sub $8, %esp
    push %ebx
    push %eax
    call kmain
    add $16, %esp
1:
    hlt
    jmp 1b

.section .bss
.align 16
stack_bottom:
    .skip 16384
stack_top:
