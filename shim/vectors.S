/*
 * Exception Vectors for S5PV210 (ARMv7-A, Cortex-A8)
 * Placed at 0x00000000 or VBAR (0xFFFF0000)
 * Verified from m0xnu shim
 */

#define S5P_VIC0_BASE    0xF2000000
#define VIC_VECT_ADDR    0x30

.section ".vectors", "ax"
.code 32

.global exception_vectors
.global reset_vector
.global undef_vector
.global svc_vector
.global pabort_vector
.global dabort_vector
.global irq_vector
.global fiq_vector
.global vic_default_handler

/* Vector table (8 entries * 4 bytes = 32 bytes) */
exception_vectors:
reset_vector:     b       reset_handler
undef_vector:     b       undef_handler
svc_vector:       b       svc_handler
pabort_vector:    b       pabort_handler
dabort_vector:    b       dabort_handler
/* Reserved */     b       reserved_handler
irq_vector:       b       irq_handler
fiq_vector:       b       fiq_handler

/* Handlers - minimal, just loop or call C */
reset_handler:
    /* Set up stacks for each mode */
    /* SVC mode stack */
    mrs     r0, cpsr
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x13      /* SVC mode */
    msr     cpsr_c, r0
    ldr     sp, =svc_stack_top

    /* IRQ mode stack */
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x12      /* IRQ mode */
    msr     cpsr_c, r0
    ldr     sp, =irq_stack_top

    /* FIQ mode stack */
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x11      /* FIQ mode */
    msr     cpsr_c, r0
    ldr     sp, =fiq_stack_top

    /* Abort mode stack */
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x17      /* Abort mode */
    msr     cpsr_c, r0
    ldr     sp, =abt_stack_top

    /* Undef mode stack */
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x1B      /* Undef mode */
    msr     cpsr_c, r0
    ldr     sp, =und_stack_top

    /* Return to SVC mode */
    bic     r0, r0, #0x1F
    orr     r0, r0, #0x13
    msr     cpsr_c, r0

    /* Jump to C entry */
    b       shim_entry

undef_handler:
    b       .

svc_handler:
    b       .

pabort_handler:
    b       .

dabort_handler:
    b       .

reserved_handler:
    b       .

irq_handler:
    /* Save context */
    stmfd   sp!, {r0-r12, lr}

    /* Get VIC vector address */
    ldr     r0, =S5P_VIC0_BASE
    ldr     r1, [r0, #0x30]    /* VIC_VECT_ADDR */

    /* Call handler */
    mov     lr, pc
    bx      r1

    /* Restore and return */
    ldmfd   sp!, {r0-r12, pc}^

fiq_handler:
    /* FIQ has banked r8-r14, just call C handler */
    bl      timer_decrementer_handler
    subs    pc, lr, #4

/* Default VIC handler - loops forever */
vic_default_handler:
    b       .

/* Stack definitions (allocated in .bss) */
.section ".bss.stacks", "aw", %nobits
.align 8
svc_stack_bottom:
    .space  4096
svc_stack_top:

.align 8
irq_stack_bottom:
    .space  2048
irq_stack_top:

.align 8
fiq_stack_bottom:
    .space  1024
fiq_stack_top:

.align 8
abt_stack_bottom:
    .space  1024
abt_stack_top:

.align 8
und_stack_bottom:
    .space  1024
und_stack_top: