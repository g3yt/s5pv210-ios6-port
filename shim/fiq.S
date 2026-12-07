/*
 * FIQ Handler for S5PV210
 * Timer decrementer interrupt (PWM Timer 4) -> FIQ
 * Verified from m0xnu shim and s5pv210-linux-froyo
 */

.section ".drv.text", "ax"
.code 32

.global fiq_handler
.global timer_fiq_handler

/* FIQ entry - r8-r12 are banked, lr_fiq, spsr_fiq */
fiq_handler:
    /* Save r0-r7, lr (lr_fiq is banked) */
    stmfd   sp!, {r0-r7, lr}

    /* Call C handler */
    bl      timer_decrementer_handler

    /* Restore */
    ldmfd   sp!, {r0-r7, pc}^

/* Alternate name for timer FIQ */
timer_fiq_handler:
    b       fiq_handler

/* Vector table for FIQ (placed at 0xFFFF001C or VBAR) */
.section ".vectors.fiq", "a"
.global fiq_vectors
fiq_vectors:
    /* FIQ vector - directly executable */
    b       fiq_handler