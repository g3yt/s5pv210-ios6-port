/*
 * S5PV210 Smoke-FB Path — pure assembly, no C, no stack.
 * Reads framebuffer base address from FIMD0 VIDW00ADD0B0 register,
 * fills the buffer with a solid color, then WDT warm reset.
 *
 * Register addresses verified from Samsung kernel source
 * (arch/arm/plat-s5p/include/plat/regs-fb.h,
 *  arch/arm/mach-s5pv210/include/mach/map.h):
 *   FIMD0 base:       0xF8000000  (map.h:110 S5PV210_PA_LCD)
 *   VIDW00ADD0B0:     FIMD0+0x00A0 = 0xF80000A0  (regs-fb.h:73)
 *   WDT base:         0xE2700000  (map.h:44 S5PV210_PA_WDT)
 *
 * Position-independent: PC-relative branches and literal-pool loads only.
 * MMU assumed off (physical addresses work, as proven by smoke_a/smoke_b).
 */

.section ".text", "ax"
.code 32

.global _start

_start:
    msr     cpsr_c, #0xd3        @ SVC mode, IRQ/FIQ masked

    /* Read framebuffer base address from VIDW00ADD0B0 */
    ldr     r3, =0xF80000A0      @ VIDW00ADD0B0 (framebuffer base address reg)
    ldr     r4, [r3]             @ r4 = physical framebuffer base address

    /* Fill framebuffer with solid color (red = 0x00FF0000) */
    mov     r5, #0x00FF0000      @ fill color (ARGB8888 red)
    ldr     r6, =0x00180000      @ fill 1.5MB (~480x800x4 bytes)
fill_loop:
    str     r5, [r4], #4         @ write color, post-increment pointer
    subs    r6, r6, #4           @ decrement byte counter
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
