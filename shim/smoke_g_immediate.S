/*
 * S5PV210 Smoke-G-Immediate Path — PMU INFORM7 immediate readback.
 * Write 0xDEADBEEF to PMU INFORM7, immediately read it back,
 * compare, then WDT warm reset.
 *   If readback matches: short delay before WDT (address valid)
 *   If readback mismatches: long delay before WDT (address invalid)
 * Time the reboot interval to determine if INFORM7 address is valid.
 *
 * Registers ASSUMED:
 *   PMU INFORM7:    0xE010F01C (SYSCON + 0xF000 + 0x1C — NOT verified)
 *   WDT base:       0xE2700000  (verified)
 */

.section ".text", "ax"
.code 32

.global _start

_start:
    msr     cpsr_c, #0xd3        @ SVC mode, IRQ/FIQ masked

    /* Write breadcrumb 0xDEADBEEF to PMU INFORM7 */
    ldr     r3, =0xE010F01C      @ PMU INFORM7 (ASSUMED)
    ldr     r4, =0xDEADBEEF      @ breadcrumb magic value
    str     r4, [r3]             @ INFORM7 = 0xDEADBEEF

    /* Immediately read back INFORM7 */
    ldr     r5, [r3]             @ r5 = value read from INFORM7

    /* Compare with breadcrumb */
    ldr     r6, =0xDEADBEEF      @ expected value
    cmp     r5, r6
    beq     addr_valid           @ jump if readback matches

    /* Address invalid: long delay */
    mov     r1, #0x40000000      @ long delay count
    b       delay_loop

addr_valid:
    /* Address valid: short delay */
    mov     r1, #0x00010000      @ short delay count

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