/*
 * S5PV210 Minimal Smoke-A Path — pure assembly, no C, no stack.
 * Single counter loop (no nested loops): COUNT = 0x04000000 iterations.
 * Position-independent: PC-relative branches and literal-pool loads only.
 * WDT warm reset after delay, then halt.
 */

.section ".text", "ax"
.code 32

.global _start

.set    COUNT, 0x04000000

_start:
    msr     cpsr_c, #0xd3        @ SVC mode, IRQ/FIQ masked
    ldr     r1, =COUNT           @ load count value from literal pool
1:  subs    r1, r1, #1           @ decrement counter, set flags
    bne     1b                   @ branch back to 1: if not zero

    ldr     r3, =0xE2700000      @ WDT base (PC-relative literal pool load)
    mov     r4, #0x0
    str     r4, [r3, #0x0]       @ WTCON = 0   (disable WDT)
    mov     r4, #0x8000
    str     r4, [r3, #0x4]       @ WTDAT = 0x8000
    mov     r4, #0x8000
    str     r4, [r3, #0x8]       @ WTCNT = 0x8000
    mov     r4, #0x8021
    str     r4, [r3, #0x0]       @ WTCON = 0x8021 (enable + reset + prescaler)

2:  b       2b                   @ halt forever

    .pool