/*
 * S5PV210 Minimal Platform Shim
 * Bare-metal shim for iOS 6.1.6 on Samsung Galaxy S GT-I9000
 * Verified register addresses from s5pv210-linux-froyo (commit 5478c69)
 */

#include "s5pv210.h"

/* Log buffer in reserved DRAM (survives WDT warm reset) */
#define LOG_SIZE               (256 * 1024)
#define DRAM_BASE              0x40000000
#define DRAM_SIZE              (512 * 1024 * 1024)  /* 512 MB */
#define LOG_BUFFER_PHYS        (DRAM_BASE + DRAM_SIZE - LOG_SIZE)

static char *log_buf = (char *)LOG_BUFFER_PHYS;
static uint32_t log_head = 0;
static uint32_t current_stage = 0;

/* Forward declarations */
void vic_init(void);
void timer_init(void);
void uart_init(void);
void fb_init(void);
void coarse_init(void);
void coarse_set_stage(uint32_t stage);
void exy_warm_reset(void);
uint64_t exy_timebase(void);

/* XNU entry points (provided by chainloader/FIT) */
extern void xnu_entry(void) __attribute__((weak));
extern void xnu_decrementer_callback(void) __attribute__((weak));

/* Default weak implementations */
void xnu_entry(void) { for(;;) __asm__("wfi"); }
void xnu_decrementer_callback(void) { }

/* Write PMU INFORM7 with stage number (survives WDT reset).
 * INFORM7 is unused by Samsung kernel (only INFORM0-2 are used, verified from
 * cpuidle.c:316-321, pm.c:76). Using INFORM7 avoids any conflict with Samsung
 * SBL reboot-mode convention (SBL behavior unverified from source).
 */
static inline void inform_stage(uint32_t stage) {
    current_stage = stage;
    writel((BOOT_NORMAL | (stage << BOOT_STAGE_SHIFT)), PMU_INFORM7);
}

/* Log to reserved DRAM buffer (circular) */
void log_write(const char *str) {
    while (*str) {
        log_buf[log_head++] = *str++;
        if (log_head >= LOG_SIZE) log_head = 0;
    }
}

void log_write_hex(uint32_t val) {
    static const char hex[] = "0123456789ABCDEF";
    char buf[11] = "0x";
    for (int i = 7; i >= 0; i--) {
        buf[9 - i] = hex[(val >> (i * 4)) & 0xF];
    }
    buf[10] = '\0';
    log_write(buf);
}

void log_write_str(const char *str) {
    log_write(str);
}

void log_write_char(char c) {
    char buf[2] = {c, 0};
    log_write(buf);
}


/* Platform entry point - called from entry.S */
void shim_main(void) {
    /* Stage 0: INFORM write ASAP (before anything else) */
    inform_stage(0);
    log_write_str("[SHIM] Entry\n");

    /* Stage 1: INFORM + basic HW init */
    inform_stage(1);
    log_write_str("[SHIM] Stage 1: Basic init\n");

    /* Setup log buffer in INFORM4/5 for recovery */
    writel(LOG_BUFFER_PHYS, PMU_INFORM4);
    writel(LOG_SIZE, PMU_INFORM5);

    /* Stage 2: VIC interrupt controller */
    inform_stage(2);
    log_write_str("[SHIM] Stage 2: VIC init\n");
    vic_init();

    /* Stage 3: System Timer + PWM Timer (timebase + decrementer) */
    inform_stage(3);
    log_write_str("[SHIM] Stage 3: Timer init\n");
    timer_init();

    /* Stage 4: UART0 (optional, cheap) */
    inform_stage(4);
    log_write_str("[SHIM] Stage 4: UART init\n");
    uart_init();
    uart_puts("[SHIM] UART0 ready\n");

    /* Stage 5: Framebuffer (FIMD0) - visible proof */
    inform_stage(5);
    log_write_str("[SHIM] Stage 5: FIMD init\n");
    fb_init();

    /* Stage 6: Coarse signals (backlight, vibrator) */
    inform_stage(6);
    log_write_str("[SHIM] Stage 6: Coarse signals\n");
    coarse_init();

    /* Stage 7: Ready for XNU */
    inform_stage(7);
    log_write_str("[SHIM] Stage 7: Jumping to XNU...\n");
    uart_puts("[SHIM] Jumping to XNU...\n");

    /* Coarse signal: 7 pulses = stage 7 */
    coarse_set_stage(7);

    /* Enable WDT deadline (op2_deadline will use timebase) */
    writel(0x8000, S5P_WDT_BASE + WDT_WTDAT);
    writel(0x1, S5P_WDT_BASE + WDT_WTCNT);
    writel(0x8000, S5P_WDT_BASE + WDT_WTCNT);
    writel(0x8, S5P_WDT_BASE + WDT_WTCNT);
    writel(0x8021, S5P_WDT_BASE + WDT_WTCON);  /* Enable + reset + 16 div */

    /* Jump to XNU entry (passed via register/linker) */
    /* This will be filled in by the chainloader */
    extern void xnu_entry(void);
    xnu_entry();

    /* Should never reach here */
    for (;;) __asm__("wfi");
}