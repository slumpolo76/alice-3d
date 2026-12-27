    .section .rodata.INTROP,"a"
    .align 2
    .global INTROP
INTROP:
    .incbin "data/INTROP.bin"
    .section .rodata.INTROD,"a"
    .align 2
    .global INTROD
INTROD:
    .incbin "data/INTROD.bin"
