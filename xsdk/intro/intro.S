/* batrider360 test 44: boot intro (port of ibara360's test 158) */
.section .rodata
.balign 16
.globl intro_bin
.type intro_bin, @object
intro_bin:
.incbin "intro.bin"
.size intro_bin, . - intro_bin