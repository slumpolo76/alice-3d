@ void tex_run(u16*row,int x,int n,u32 P,u32 dP,const u8*tex)   P = v(6.10):u(6.10)
@ void tex_run2(...)  come sopra, un texel ogni due pixel (x e n pari, dP gia' raddoppiato)
    .section .iwram.texloop,"ax",%progbits
    .arm
    .macro TX d
    and \d,r12,r3
    orr \d,\d,\d,lsl #10
    ldrb \d,[r5,\d,lsr #20]
    add r3,r3,r4
    .endm
    .global tex_run
    .type tex_run,%function
tex_run:
    push {r4-r9,lr}
    ldr r4,[sp,#28]
    ldr r5,[sp,#32]
    mov r12,#0xFC000000
    orr r12,r12,#0xFC00
    bic r6,r1,#1
    add r0,r0,r6
    tst r1,#1
    beq 1f
    TX r6
    ldrb r7,[r0]
    orr r6,r7,r6,lsl #8
    strh r6,[r0],#2
    sub r2,r2,#1
1:  subs r2,r2,#8
    blt 3f
2:  TX r6
    TX r7
    orr r6,r6,r7,lsl #8
    TX r8
    TX r9
    orr r8,r8,r9,lsl #8
    strh r6,[r0],#2
    strh r8,[r0],#2
    TX r6
    TX r7
    orr r6,r6,r7,lsl #8
    TX r8
    TX r9
    orr r8,r8,r9,lsl #8
    strh r6,[r0],#2
    strh r8,[r0],#2
    subs r2,r2,#8
    bge 2b
3:  adds r2,r2,#6
    blt 5f
4:  TX r6
    TX r7
    orr r6,r6,r7,lsl #8
    strh r6,[r0],#2
    subs r2,r2,#2
    bge 4b
5:  tst r2,#1
    beq 6f
    TX r6
    ldrb r7,[r0,#1]
    orr r6,r6,r7,lsl #8
    strh r6,[r0]
6:  pop {r4-r9,lr}
    bx lr
    .global tex_run2
    .type tex_run2,%function
tex_run2:
    push {r4-r9,lr}
    ldr r4,[sp,#28]
    ldr r5,[sp,#32]
    mov r12,#0xFC000000
    orr r12,r12,#0xFC00
    add r0,r0,r1
    subs r2,r2,#8
    blt 3f
2:  TX r6
    orr r6,r6,r6,lsl #8
    TX r7
    orr r7,r7,r7,lsl #8
    TX r8
    orr r8,r8,r8,lsl #8
    TX r9
    orr r9,r9,r9,lsl #8
    strh r6,[r0],#2
    strh r7,[r0],#2
    strh r8,[r0],#2
    strh r9,[r0],#2
    subs r2,r2,#8
    bge 2b
3:  adds r2,r2,#6
    blt 6f
4:  TX r6
    orr r6,r6,r6,lsl #8
    strh r6,[r0],#2
    subs r2,r2,#2
    bge 4b
6:  pop {r4-r9,lr}
    bx lr
@ Span* collect(int top,int bot): toglie dai varchi liberi il poligono xl/xr e mette in sp[] i tratti da disegnare.
@ Caso comune (un solo varco nella riga) qui; gli altri in collect_row (C).
    .global collect
    .type collect,%function
collect:
    push {r4-r11,lr}
    mov lr,r1                  @ bot
    mov r1,r0                  @ y
    ldr r0,=spans
    ldr r3,=xl
    add r3,r3,r1,lsl #1
    ldr r4,=gp
    add r2,r1,r1,lsl #1
    add r4,r4,r2,lsl #2        @ 12 byte per riga
    ldr r5,=gc
    add r5,r5,r1
    mov r6,#320
    ldr r7,=fast
    ldr r7,[r7]
1:  ldrb r8,[r5]
    cmp r8,#0
    beq 9f
    ldrsh r9,[r3]
    ldrsh r10,[r3,r6]
    add r9,r9,r7
    bic r9,r9,r7
    add r10,r10,r7
    bic r10,r10,r7
    cmp r9,r10
    bge 9f
    cmp r8,#1
    bne 7f
    ldrh r11,[r4]
    and r12,r11,#255
    mov r11,r11,lsr #8         @ r12=ga r11=gb
    cmp r12,r9
    bge 4f
    cmp r11,r9                 @ ga<a
    ble 9f
    strb r9,[r4,#1]
    cmp r11,r10
    movle r10,r11
    ble 8f
    strb r10,[r4,#2]           @ il varco si divide in due
    strb r11,[r4,#3]
    mov r8,#2
    strb r8,[r5]
    b 8f
4:  cmp r12,r10                @ ga>=a
    bge 9f
    mov r9,r12
    cmp r11,r10
    strbgt r10,[r4]
    bgt 8f
    mov r10,r11
    mov r8,#0
    strb r8,[r5]
    ldr r2,=openrows
    ldr r8,[r2]
    sub r8,r8,#1
    str r8,[r2]
8:  orr r8,r1,r9,lsl #8
    orr r8,r8,r10,lsl #16
    str r8,[r0],#4
9:  add r1,r1,#1
    add r3,r3,#2
    add r4,r4,#12
    add r5,r5,#1
    cmp r1,lr
    blt 1b
    pop {r4-r11,lr}
    bx lr
7:  push {r1,r3,lr}
    mov r2,r10
    mov r3,r0
    mov r0,r1
    mov r1,r9
    bl collect_row
    pop {r1,r3,lr}
    b 9b
    .ltorg
