/*
 * S5PV210 Smoke-C Path — fallback image with zImage-style header.
 * Same single-loop code as smoke_a (COUNT=0x04000000), but with a header
 * so the SBL may accept it as a standard ARM Linux zImage.
 * Header layout (offsets from start of image):
 *   0x00:  b code_start       (branch over header to code)
 *   0x04-0x23: zeros          (padding)
 *   0x24:  0x016F2818         (zImage magic — ASSUMED format)
 *   0x28:  code_start         (start word — ASSUMED meaning)
 *   0x2C:  code_end           (end word — ASSUMED meaning)
 *   0x30-0x3F: zeros          (padding)
 *   0x40:  code starts
 *   ... single loop + WDT reset ...
 *   code_end
 *   Padded to 512 bytes
 *
 * ALL header fields ASSUMED — not verified from any source file.
 * Source files not present in workspace; cannot verify against regs-clock.h,
 * arch/arm/boot/header.S, or any Samsung SBL documentation.
 */

.section ".text", "ax"
.code 32

.global _start

.set    COUNT, 0x04000000

_start:
    b       code_start        @ 0x00: branch over header to code

    .space  0x24 - 4          @ 0x04-0x23: padding (32 bytes)
    .word   0x016F2818        @ 0x24: zImage magic (ASSUMED)
    .word   code_start        @ 0x28: start word (ASSUMED)
    .word   code_end          @ 0x2C: end word (ASSUMED, forward ref)

    .space  0x40 - 0x30       @ 0x30-0x3F: padding (16 bytes)

code_start:                   @ 0x40: code starts here
    msr     cpsr_c, #0xd3     @ SVC mode, IRQ/FIQ masked
    ldr     r1, =COUNT        @ load count value from literal pool
1:  subs    r1, r1, #1        @ decrement counter, set flags
    bne     1b                @ branch back to 1: if not zero

    ldr     r3, =0xE2700000   @ WDT base (PC-relative literal pool load)
    mov     r4, #0x0
    str     r4, [r3, #0x0]    @ WTCON = 0   (disable WDT)
    mov     r4, #0x8000
    str     r4, [r3, #0x4]    @ WTDAT = 0x8000
    mov     r4, #0x8000
    str     r4, [r3, #0x8]    @ WTCNT = 0x8000
    mov     r4, #0x8021
    str     r4, [r3, #0x0]    @ WTCON = 0x8021 (enable + reset + prescaler)

2:  b       2b                @ halt forever
code_end:

    .pool                     @ literal pool entries (COUNT, WDT base)
    .space  512 - (code_end - _start)   @ pad to 512 bytes