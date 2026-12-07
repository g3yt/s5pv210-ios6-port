/*
 * Timer Driver for S5PV210
 * System Timer (24 MHz XXTI) - timebase for op2_deadline
 * PWM Timer - decrementer for XNU tbd_ops
 * Verified from s5pv210-linux-froyo source
 */

#include "s5pv210.h"

static uint32_t decrementer_match = 0;
static uint32_t decrementer_interval = 0;

/* System Timer runs at 24 MHz (XXTI) */
#define SYS_TIMER_FREQ_HZ      24000000

/* PWM Timer 4 used as decrementer (clocked from PCLK = 66.5 MHz typical) */
#define PWM4_CLK_FREQ_HZ       66500000
#define PWM4_PRESCALER         66   /* 66.5 MHz / 66 = ~1 MHz */
#define PWM4_DIV               16   /* /16 = ~62.5 kHz */
#define PWM4_TICK_HZ           (PWM4_CLK_FREQ_HZ / (PWM4_PRESCALER * PWM4_DIV))  /* ~62500 Hz */

/* Initialize System Timer (free-running counter at 24 MHz) */
void sys_timer_init(void) {
    /* System Timer is typically already running from bootloader */
    /* Just verify it's counting */
    uint32_t lo1 = readl(SYS_TIMER_CNT_LOW);
    uint32_t hi1 = readl(SYS_TIMER_CNT_HIGH);
    for (volatile int i = 0; i < 1000; i++);
    uint32_t lo2 = readl(SYS_TIMER_CNT_LOW);
    uint32_t hi2 = readl(SYS_TIMER_CNT_HIGH);

    /* If not counting, enable it */
    if (lo1 == lo2 && hi1 == hi2) {
        writel(1, SYS_TIMER_CTRL);  /* Enable counter */
    }
}

/* Get 64-bit timebase (24 MHz) - for op2_deadline */
uint64_t exy_timebase(void) {
    uint32_t hi, lo;
    do {
        hi = readl(SYS_TIMER_CNT_HIGH);
        lo = readl(SYS_TIMER_CNT_LOW);
    } while (hi != readl(SYS_TIMER_CNT_HIGH));
    return ((uint64_t)hi << 32) | lo;
}

/* Initialize PWM Timer 4 as decrementer for XNU */
void timer_init(void) {
    sys_timer_init();

    /* Configure PWM Timer 4 */
    /* TCFG0: prescaler for timer 4 (bits 20-27) */
    uint32_t tcfg0 = readl(PWM_TCFG0);
    tcfg0 &= ~(0xFF << 20);
    tcfg0 |= (PWM4_PRESCALER - 1) << 20;
    writel(tcfg0, PWM_TCFG0);

    /* TCFG1: divider for timer 4 (bits 16-19) */
    uint32_t tcfg1 = readl(PWM_TCFG1);
    tcfg1 &= ~(0xF << 16);
    tcfg1 |= (PWM4_DIV == 16 ? 4 : 0) << 16;  /* div 16 = value 4 */
    writel(tcfg1, PWM_TCFG1);

    /* Set default interval (100 Hz = 10ms tick for XNU) */
    decrementer_interval = PWM4_TICK_HZ / 100;  /* ~625 ticks */
    decrementer_match = decrementer_interval;
    writel(decrementer_match, PWM_TCNTB4);
    writel(0, PWM_TCMPB4);

    /* TCON: manual update, then auto-reload + start */
    uint32_t tcon = readl(PWM_TCON);
    tcon |= PWM_TCON_MANUAL0 << 20;  /* Manual update for timer 4 */
    writel(tcon, PWM_TCON);

    tcon &= ~(PWM_TCON_MANUAL0 << 20);
    tcon |= (PWM_TCON_AUTO0 | PWM_TCON_START0) << 20;
    writel(tcon, PWM_TCON);

    /* Enable timer 4 interrupt in VIC */
    vic_enable_irq(IRQ_TIMER4);
    vic_set_vector(IRQ_TIMER4, timer_decrementer_handler);
    vic_set_priority(IRQ_TIMER4, 15);  /* Highest priority */
}

/* Set decrementer interval (ticks at PWM4_TICK_HZ) */
void timer_set_decrementer(uint32_t ticks) {
    decrementer_interval = ticks;
    decrementer_match = ticks;
    writel(ticks, PWM_TCNTB4);
    /* Manual update to load new value */
    uint32_t tcon = readl(PWM_TCON);
    tcon |= PWM_TCON_MANUAL0 << 20;
    writel(tcon, PWM_TCON);
    tcon &= ~(PWM_TCON_MANUAL0 << 20);
    tcon |= (PWM_TCON_AUTO0 | PWM_TCON_START0) << 20;
    writel(tcon, PWM_TCON);
}

/* Get current decrementer value */
uint32_t timer_get_decrementer(void) {
    return readl(PWM_TCNTO4);
}

/* Decrementer interrupt handler (FIQ) */
void timer_decrementer_handler(void) {
    /* Reload interval */
    writel(decrementer_interval, PWM_TCNTB4);
    uint32_t tcon = readl(PWM_TCON);
    tcon |= PWM_TCON_MANUAL0 << 20;
    writel(tcon, PWM_TCON);
    tcon &= ~(PWM_TCON_MANUAL0 << 20);
    tcon |= (PWM_TCON_AUTO0 | PWM_TCON_START0) << 20;
    writel(tcon, PWM_TCON);

    /* Acknowledge in VIC */
    vic_eoi(1);  /* VIC1 for timer 4 */

    /* Call XNU's decrementer callback if registered */
    extern void xnu_decrementer_callback(void);
    xnu_decrementer_callback();
}

/* Microsecond delay using System Timer */
void udelay(uint32_t us) {
    uint64_t start = exy_timebase();
    uint64_t target = start + (us * 24);  /* 24 MHz = 24 ticks per us */
    while (exy_timebase() < target);
}

/* Millisecond delay */
void mdelay(uint32_t ms) {
    while (ms--) udelay(1000);
}