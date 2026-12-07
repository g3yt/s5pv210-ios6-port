/*
 * S5PV210 Smoke-F Path — pure assembly, no C, no stack.
 * Configure FIMD0, fill framebuffer red, long delay, then WDT warm reset.
 * The delay gives time to observe the red screen before reboot.
 *
 * Registers verified from Samsung kernel source:
 *   FIMD0 base:   0xF8000000  (map.h:110 S5PV210_PA_LCD)
 *   VIDW00ADD0B0: FIMD0+0x00A0 = 0xF80000A0  (regs-fb.h:73)
 *   VIDCON0:      FIMD0+0x0000 = 0xF8000000  (regs-fb.h:34)
 *   WDT base:     0xE2700000  (map.h:44 S5PV210_PA_WDT)
 *
 * VIDCON0 bits (regs-fb.h:145-181):
 *   bit 0: ENVID_F (enable clock)
 *   bit 1: ENVID (enable video)
 *
 * Position-independent: PC-relative branches and literal-pool loads only.
 * MMU assumed off (physical addresses work, as proven by smoke_a/smoke_b/d/e).
 */

.section ".text", "ax"
.code 32

.global _start

.set    DELAY_COUNT, 0x40000000   @ 16x smoke_a delay

_start:
    msr     cpsr_c, #0xd3        @ SVC mode, IRQ/FIQ masked

    /* Configure FIMD0: set framebuffer base address to 0x30100000 */
    ldr     r3, =0xF80000A0      @ VIDW00ADD0B0
    ldr     r4, =0x30100000      @ framebuffer address in DRAM bank[0]
    str     r4, [r3]             @ VIDW00ADD0B0 = 0x30100000

    /* Enable FIMD0 video: VIDCON0 bit 0 (ENVID_F) + bit 1 (ENVID) */
    ldr     r3, =0xF8000000      @ VIDCON0
    mov     r4, #0x3             @ ENVID_F=1, ENVID=1
    str     r4, [r3]             @ VIDCON0 = 0x3

    /* Fill framebuffer with solid red */
    ldr     r3, =0x30100000      @ framebuffer pointer
    mov     r5, #0x00FF0000      @ fill color (ARGB8888 red)
    mov     r6, #0x400           @ fill 4 KB = 1024 words
fill_loop:
    str     r5, [r3], #4         @ write color, post-increment
    subs    r6, r6, #1
    bne     fill_loop

    /* Long delay before WDT reset — observe red screen */
    ldr     r1, =DELAY_COUNT
delay_loop:
    subs    r1, r1, #1
    bne     delay_loop

    /* WDT warm reset */
    ldr     r3, =0xE2700000      @ WDT base
    mov     r4, #0x0
    str     r4, [r3, #0x0]       @ WTCON = 0
    mov     r4, #0x8000
    str     r4, [r3, #0x4]       @ WTDAT = 0x8000
    mov     r4, #0x8000
    str     r4, [r3, #0x8]       @ WTCNT = 0x8000
    mov     r4, #0x8021
    str     r4, [r3, #0x0]       @ WTCON = 0x8021

    b     .                      @ halt forever

    .pool