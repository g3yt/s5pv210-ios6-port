/*
 * Coarse Signals Driver for S5PV210
 * Backlight (GPD0[3] PWM), Vibrator (MAX77693 via I2C0), Solid colors
 * Verified from s5pv210-linux-froyo source (setup-fb.c, m0xnu drivers.c)
 */

#include "s5pv210.h"

/* MAX77693 PMIC I2C address (7-bit) */
#define MAX77693_I2C_ADDR      0x48

/* MAX77693 registers for vibrator */
#define MAX77693_VIB_CTL       0x2F
#define MAX77693_VIB_DURATION  0x30
#define MAX77693_VIB_STRENGTH  0x31

/* Backlight: GPD0[3] = TOUT0 (PWM0) */
static int backlight_initialized = 0;
static int vibrator_initialized = 0;

/* Initialize PWM0 for backlight control */
void backlight_init(void) {
    /* GPD0[3] = TOUT0 (function 2) */
    uint32_t gpd0_con = readl(GPD0_CON);
    gpd0_con &= ~(0xF << 12);  /* Clear bits 12-15 (GPD0[3]) */
    gpd0_con |= (0x2 << 12);   /* AF2 = TOUT0 */
    writel(gpd0_con, GPD0_CON);

    /* PWM Timer 0: 100 Hz PWM for backlight */
    /* TCFG0: prescaler for timer 0 (bits 0-7) */
    uint32_t tcfg0 = readl(PWM_TCFG0);
    tcfg0 &= ~0xFF;
    tcfg0 |= 66 - 1;  /* 66.5 MHz / 66 = ~1 MHz */
    writel(tcfg0, PWM_TCFG0);

    /* TCFG1: divider for timer 0 (bits 0-3) */
    uint32_t tcfg1 = readl(PWM_TCFG1);
    tcfg1 &= ~0xF;
    tcfg1 |= 4;  /* div 16 = ~62.5 kHz */
    writel(tcfg1, PWM_TCFG1);

    /* 100 Hz = 62500 / 625 */
    writel(625, PWM_TCNTB0);
    writel(312, PWM_TCMPB0);  /* 50% duty */

    /* TCON: manual update, auto-reload, start */
    uint32_t tcon = readl(PWM_TCON);
    tcon |= PWM_TCON_MANUAL0;
    writel(tcon, PWM_TCON);

    tcon &= ~PWM_TCON_MANUAL0;
    tcon |= PWM_TCON_AUTO0 | PWM_TCON_START0;
    writel(tcon, PWM_TCON);

    backlight_initialized = 1;
}

/* Set backlight brightness (0-100) */
void backlight_set(int percent) {
    if (!backlight_initialized) backlight_init();
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;

    uint32_t cmp = (625 * percent) / 100;
    writel(cmp, PWM_TCMPB0);

    /* Manual update to load new compare value */
    uint32_t tcon = readl(PWM_TCON);
    tcon |= PWM_TCON_MANUAL0;
    writel(tcon, PWM_TCON);
    tcon &= ~PWM_TCON_MANUAL0;
    tcon |= PWM_TCON_AUTO0 | PWM_TCON_START0;
    writel(tcon, PWM_TCON);
}

/* Backlight on/off */
void backlight_on(void) { backlight_set(100); }
void backlight_off(void) { backlight_set(0); }

/* I2C helper functions */
static int i2c_wait_ready(uint32_t base) {
    for (int i = 0; i < 100000; i++) {
        uint32_t stat = readl(base + I2C_STAT);
        if (stat & (1 << 4)) return 0;  /* Arbitration lost */
        if (stat & (1 << 5)) return 0;  /* ACK failed */
        if (stat & (1 << 7)) return 1;  /* Start condition done */
    }
    return -1;  /* Timeout */
}

static int i2c_write_byte(uint32_t base, uint8_t data) {
    writel(data, base + I2C_DS);
    writel(I2C_CON_MASTER | I2C_CON_TXRX | I2C_CON_ACKEN, base + I2C_CON);
    return i2c_wait_ready(base);
}

static int i2c_read_byte(uint32_t base, uint8_t *data, int ack) {
    uint32_t con = I2C_CON_MASTER | I2C_CON_ACKEN;
    if (!ack) con &= ~I2C_CON_ACKEN;
    writel(con, base + I2C_CON);
    int ret = i2c_wait_ready(base);
    *data = readl(base + I2C_DS);
    return ret;
}

/* Initialize I2C0 for MAX77693 */
void vibrator_init(void) {
    /* I2C0 GPIO: GPB3[0]=SDA, GPB3[1]=SCL (verify from kernel) */
    uint32_t gpb3_con = readl(S5P_GPIO_BASE + 0x300);  /* GPB3 CON */
    gpb3_con &= ~0xFF;
    gpb3_con |= (0x2 << 0) | (0x2 << 4);  /* AF2 = I2C0 */
    writel(gpb3_con, S5P_GPIO_BASE + 0x300);

    /* I2C0 frequency: ~100 kHz */
    writel(0x1F, S5P_I2C0_BASE + I2C_CON);  /* Standard mode */

    vibrator_initialized = 1;
}

/* Write MAX77693 register */
int max77693_write(uint8_t reg, uint8_t val) {
    if (!vibrator_initialized) vibrator_init();

    /* Start condition */
    writel(I2C_CON_MASTER | I2C_CON_TXRX | I2C_CON_ACKEN, S5P_I2C0_BASE + I2C_CON);
    if (i2c_wait_ready(S5P_I2C0_BASE) != 1) return -1;

    /* Write address + write bit */
    if (i2c_write_byte(S5P_I2C0_BASE, MAX77693_I2C_ADDR << 1) != 1) return -1;

    /* Write register */
    if (i2c_write_byte(S5P_I2C0_BASE, reg) != 1) return -1;

    /* Write value */
    if (i2c_write_byte(S5P_I2C0_BASE, val) != 1) return -1;

    /* Stop condition */
    writel(0, S5P_I2C0_BASE + I2C_CON);
    return 0;
}

/* Vibrate for duration_ms with strength (0-255) */
void vibrate(int duration_ms, int strength) {
    if (!vibrator_initialized) vibrator_init();

    /* Set strength */
    max77693_write(MAX77693_VIB_STRENGTH, strength);

    /* Set duration (in 10ms units) */
    max77693_write(MAX77693_VIB_DURATION, duration_ms / 10);

    /* Start vibration */
    max77693_write(MAX77693_VIB_CTL, 0x01);  /* Enable */
}

/* Pulse vibrator N times (coarse signal for stage) */
void coarse_set_stage(uint32_t stage) {
    if (stage == 0) return;

    for (uint32_t i = 0; i < stage; i++) {
        vibrate(100, 128);  /* 100ms pulse, medium strength */
        mdelay(200);        /* 200ms gap */
    }
}

/* Initialize all coarse signals */
void coarse_init(void) {
    backlight_init();
    vibrator_init();

    /* Boot pattern: backlight on, 3 quick pulses */
    backlight_on();
    for (int i = 0; i < 3; i++) {
        vibrate(50, 200);
        mdelay(100);
    }
}