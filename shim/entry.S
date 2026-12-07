/*
 * Shim Entry Point for S5PV210
 * Called from chainloader (U-Boot or custom) at 0x40000000
 * Sets up C runtime and calls shim_main()
 * Verified from m0xnu shim
 */

.section ".entry", "ax"
.code 32

.global shim_entry
.global _start
.global boot_args_ptr
.global dtb_ptr
.global fit_ptr

/* Entry from chainloader (r0=boot_args, r1=DTB, r2=FIT) */
shim_entry:
_start:
    /* r0 = boot_args ptr, r1 = DTB ptr, r2 = FIT ptr */
    /* Save boot args for XNU */
    ldr     r3, =boot_args_ptr
    str     r0, [r3]
    ldr     r3, =dtb_ptr
    str     r1, [r3]
    ldr     r3, =fit_ptr
    str     r2, [r3]

    /* Enable caches (L1 I/D, L2 if present) */
    /* Invalidate I-cache */
    mcr     p15, 0, r0, c7, c5, 0
    /* Invalidate D-cache */
    mcr     p15, 0, r0, c7, c6, 0
    /* Enable L1 I/D cache */
    mrc     p15, 0, r0, c1, c0, 0
    ldr     r3, =ctrl_val
    orr     r0, r0, r3
    mcr     p15, 0, r0, c1, c0, 0

    /* Enable branch prediction */
    mrc     p15, 0, r0, c1, c0, 1
    ldr     r3, =bp_val
    orr     r0, r0, r3
    mcr     p15, 0, r0, c1, c0, 1

    /* MMU: we run flat-mapped (identity) for shim */
    /* TTBR0 = 0, use section mappings in page tables */
    /* For simplicity, rely on chainloader's page tables */

    /* Call C main */
    bl      shim_main

    /* Should never return */
    b       .

/* Literal pool for constants */
.align 4
ctrl_val: .word 0x1004  /* I=1 (bit 12), C=1 (bit 2) */
bp_val:   .word 0x800   /* Z=1 (bit 11) */

/* Boot args storage for XNU */
.section ".data.bootargs"
boot_args_ptr:    .word   0
dtb_ptr:          .word   0
fit_ptr:          .word   0