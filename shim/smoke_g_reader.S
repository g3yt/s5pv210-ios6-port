/*
 * S5PV210 Smoke-G-Reader Path — PMU INFORM breadcrumb reader.
 * Reads PMU INFORM7 (0xE010F01C, ASSUMED).
 *   If value == 0xDEADBEEF: breadcrumb survived → short delay before WDT
 *   If value != 0xDEADBEEF: no breadcrumb → long delay before WDT
 * Time the reboot interval to determine whether INFORM7 survived WDT reset.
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

    /* Read PMU INFORM7 */
    ldr     r3, =0xE010F01C      @ PMU INFORM7 (ASSUMED)
    ldr     r4, [r3]             @ r4 = current INFORM7 value

    /* Compare with breadcrumb 0xDEADBEEF */
    ldr     r5, =0xDEADBEEF      @ breadcrumb magic (literal pool)
    cmp     r4, r5               @ compare INFORM7 with breadcrumb
    beq     breadcrumb_ok        @ jump if breadcrumb survived

    /* No breadcrumb: long delay */
    mov     r1, #0x40000000      @ long delay count
    b       delay_loop

breadcrumb_ok:
    /* Breadcrumb survived: short delay */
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