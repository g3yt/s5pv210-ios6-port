/*
 * S5PV210 Minimal Smoke Path — pure assembly, no C, no stack.
 * Does ONLY: register countdown delay -> WDT warm reset.
 * No FB, no I2C, no UART, no VIC, no timers, no INFORM write, no cache setup.
 * Position-independent: PC-relative branches and literal-pool loads only.
 * Verified register addresses from s5pv210-linux-froyo (commit 5478c69):
 *   WDT base: 0xE2700000 (map.h:19, system.h:31-62)
 *   WTCON=0x00, WTDAT=0x04, WTCNT=0x08 (system.h:31-62)
 *   WDT reset sequence verified from cpuidle.c:315-321, system.h:31-62
 */

.section ".text", "ax"
.code 32

.global _start

_start:
    /* Register countdown delay (~1 second at ~1 GHz Cortex-A8) */
    mov     r0, #0            /* counter = 0 */
    mov     r1, #0x3E8        /* outer loops = 1000 */
    mov     r2, #0x3E8        /* inner loops = 1000 */
outer_delay:
    sub     r2, r2, #1
    cmp     r2, #0
    bne     outer_delay
    sub     r1, r1, #1
    cmp     r1, #0
    bne     outer_delay

    /* WDT reset sequence */
    ldr     r3, =0xE2700000   /* WDT base (PC-relative literal pool load) */
    mov     r4, #0x0
    str     r4, [r3, #0x0]    /* WTCON = 0   (disable WDT) */
    mov     r4, #0x8000
    str     r4, [r3, #0x4]    /* WTDAT = 0x8000 */
    mov     r4, #0x8000
    str     r4, [r3, #0x8]    /* WTCNT = 0x8000 */
    mov     r4, #0x8021
    str     r4, [r3, #0x0]    /* WTCON = 0x8021 (enable + reset + prescaler) */

    /* Halt forever */
    b       .

/* Literal pool for 0xE2700000 (loaded by ldr r3, =0xE2700000 above) */
.pool