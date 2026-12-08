.section .text.boot, "ax"
.align 7
.global _start
.type _start, %function

_start:
    mrs     x0, mpidr_el1
    and     x0, x0, #0xff
    cbz     x0, 1f
0:
    wfe
    b       0b

1:
    mrs     x0, CurrentEL
    lsr     x0, x0, #2
    cmp     x0, #3
    b.eq    enter_el3
    cmp     x0, #2
    b.eq    enter_el2
    cmp     x0, #1
    b.eq    enter_el1
    b       0b

enter_el3:
    mrs     x0, scr_el3
    orr     x0, x0, #(1 << 10)
    orr     x0, x0, #(1 << 8)
    orr     x0, x0, #1
    msr     scr_el3, x0
    mov     x0, #0x3c9
    msr     spsr_el3, x0
    adr     x0, enter_el2
    msr     elr_el3, x0
    eret

enter_el2:
    mov     x0, #(1 << 31)
    msr     hcr_el2, x0
    mov     x0, #3
    msr     cnthctl_el2, x0
    msr     cntvoff_el2, xzr
    mov     x0, #0x3c5
    msr     spsr_el2, x0
    adr     x0, enter_el1
    msr     elr_el2, x0
    eret

enter_el1:
    ldr     x0, =__stack_top
    mov     sp, x0

    ldr     x0, =__bss_start
    ldr     x1, =__bss_end
2:
    cmp     x0, x1
    b.hs    3f
    stp     xzr, xzr, [x0], #16
    b       2b
3:
    bl      kmain
4:
    wfe
    b       4b

.size _start, . - _start
