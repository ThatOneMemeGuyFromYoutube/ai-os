.section .text.boot,"ax"
.align 4
/* Multiboot v1 header: keep this in the executable text section so it is
   guaranteed to be at the beginning of the kernel file. */
/* Keep the video-request flag clear while the GUI still writes VGA text memory.
   The kernel accepts optional framebuffer metadata when a loader supplies it. */
.long 0x1BADB002
.long 0x00000003
.long -(0x1BADB002 + 0x00000003)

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
