/*
 * S5PV210 Smoke-G Path — PMU INFORM breadcrumb write.
 * Writes magic value 0xDEADBEEF to PMU INFORM7, then WDT warm reset.
 * The breadcrumb survives the WDT reset; smoke_g_reader.S reads it back.
 *
 * Registers ASSUMED (NOT found in regs-clock.h for s5pv210):
 *   SYSCON base:    0xE0100000  (verified from map.h:25)
 *   PMU INFORM7:    SYSCON + 0xF000 + 0x1C = 0xE010F01C (ASSUMED)
 *   WDT base:       0xE2700000  (verified from map.h:44 + smoke_a-e reboots)
 *
 * Position-independent: PC-relative branches and literal-pool loads only.
 * MMU assumed off.
 */

.section ".text", "ax"
.code 32

.global _start

_start:
    msr     cpsr_c, #0xd3        @ SVC mode, IRQ/FIQ masked

    /* Write breadcrumb 0xDEADBEEF to PMU INFORM7 */
    ldr     r3, =0xE010F01C      @ PMU INFORM7 (ASSUMED address)
    ldr     r4, =0xDEADBEEF      @ breadcrumb magic value (literal pool)
    str     r4, [r3]             @ INFORM7 = 0xDEADBEEF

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