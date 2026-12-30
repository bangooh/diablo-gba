.syntax unified
.cpu arm7tdmi
.section .leaf,"ax",%progbits
.balign 4
.global kimage
.thumb
kimage:
 ldrb r0,[r0]
 bx lr
.org kimage+4
 cmp r2,#0
 beq 2f
1: ldrb r3,[r0]
 strb r3,[r1]
 adds r0,#1
 adds r1,#1
 subs r2,#1
 bne 1b
2: bx lr
.org kimage+24
 push {r4}
1: ldrb r3,[r0]
 ldrb r4,[r1]
 cmp r3,r4
 bne 2f
 adds r0,#1
 adds r1,#1
 subs r2,#1
 bne 1b
 movs r0,#0
 pop {r4}
 bx lr
2: lsls r0,r2,#8
 orrs r0,r3
 pop {r4}
 bx lr
.org kimage+56
 push {r4}
 ldr r4,3f
 cmp r1,#0
 beq 2f
1: ldrb r3,[r0]
 eors r2,r3
 muls r2,r4
 adds r0,#1
 subs r1,#1
 bne 1b
2: movs r0,r2
 pop {r4}
 bx lr
.balign 4
3: .word 16777619
.org kimage+92
.arm
 // GBA BIOS IRQ entry. Handle Timer 2 alone, leave other IRQs to the game.
 mov r0,#0x04000000
 add r0,r0,#0x200
 ldrh r1,[r0,#2]
 tst r1,#0x20
 beq 2f
 mov r1,#0x20
 strh r1,[r0,#2]
 adr r0,tick
 ldr r1,[r0]
 cmp r1,#0
 subne r1,r1,#1
 strne r1,[r0]
 bx lr
2: ldr r0,chain
 cmp r0,#0
 bxne r0
 bx lr
.org kimage+160
 mrs r0,cpsr
 bx lr
.org kimage+168
.thumb
 // r0=target, r1=value, r2=command. All four save-bus writes run from
 // IWRAM, with no ROM fetch or interrupt between unlock and data.
 push {r4,r5}
 ldr r3,4f
 ldr r4,5f
 movs r5,#0xaa
 strb r5,[r3]
 movs r5,#0x55
 strb r5,[r4]
 strb r2,[r3]
 strb r1,[r0]
 pop {r4,r5}
 bx lr
.balign 4
4: .word 0x0e005555
5: .word 0x0e002aaa
.org kimage+216
tick: .word 0
chain: .word 0

.section .save_signature,"a",%progbits
.balign 4
.asciz "FLASH1M_V103"
.section .bss,"aw",%nobits
.balign 4
.global flash_last_read,flash_backup_bank,flash_status,flash_active,flash_device
flash_last_read:   .space 4
flash_backup_bank: .space 4
flash_status:      .space 4
flash_active:      .space 4
flash_device:      .space 4
