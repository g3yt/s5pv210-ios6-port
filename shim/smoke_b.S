/*
 * S5PV210 Minimal Smoke-B Path — pure assembly, no C, no stack.
 * Same as smoke_a.S but COUNT = 0x10000000 (4x the iterations of smoke_a).
 * Used to verify reboot interval scales with delay (rules out leftover
 * bootloader watchdog). Position-independent.
 */

.section ".text", "ax"
.code 32

.global _start

.set    COUNT, 0x10000000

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