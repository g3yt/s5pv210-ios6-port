/*
 * S5PV210 Smoke-D Path — pure assembly, no C, no stack.
 * Direct DRAM write to known address 0x30100000, fill 4 KB with red,
 * then WDT warm reset. No register reads — isolates whether
 * VIDW00ADD0B0 read caused smoke_fb hang.
 *
 * Register addresses verified from Samsung kernel source:
 *   WDT base:         0xE2700000  (map.h:44 S5PV210_PA_WDT)
 *   DRAM base:        0x30000000  (map.h:149 S5PV210_PA_SDRAM)
 *
 * Position-independent: PC-relative branches and literal-pool loads only.
 * MMU assumed off (physical addresses work, as proven by smoke_a/smoke_b).
 */

.section ".text", "ax"
.code 32

.global _start

_start:
    msr     cpsr_c, #0xd3        @ SVC mode, IRQ/FIQ masked

    /* Write to known DRAM address 0x30100000 (within bank[0]) */
    ldr     r3, =0x30100000      @ framebuffer candidate address
    mov     r5, #0x00FF0000      @ fill color (ARGB8888 red)
    mov     r6, #0x400           @ fill 4 KB = 1024 words
fill_loop:
    str     r5, [r3], #4         @ write color, post-increment pointer
    subs    r6, r6, #1           @ decrement word counter
    bne     fill_loop            @ loop if not zero

    /* WDT warm reset */
    ldr     r3, =0xE2700000      @ WDT base (PC-relative literal pool load)
    mov     r4, #0x0
    str     r4, [r3, #0x0]       @ WTCON = 0   (disable WDT)
    mov     r4, #0x8000
    str     r4, [r3, #0x4]       @ WTDAT = 0x8000
    mov     r4, #0x8000
    str     r4, [r3, #0x8]       @ WTCNT = 0x8000
    mov     r4, #0x8021
    str     r4, [r3, #0x0]       @ WTCON = 0x8021 (enable + reset + prescaler)

    b     .                      @ halt forever

    .pool
