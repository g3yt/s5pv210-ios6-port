/*
 * S5PV210 Register Definitions
 * Verified from s5pv210-linux-froyo source (commit 5478c69)
 */

#ifndef S5PV210_H
#define S5PV210_H

#include <stdint.h>

/* Base addresses */
#define S5P_SYSCON_BASE        0xE0100000
#define S5P_GPIO_BASE          0xE0200000
#define S5P_VIC0_BASE          0xF2000000
#define S5P_VIC1_BASE          0xF2100000
#define S5P_VIC2_BASE          0xF2200000
#define S5P_VIC3_BASE          0xF2300000
#define S5P_UART0_BASE         0xE2900000
#define S5P_UART1_BASE         0xE2900400
#define S5P_UART2_BASE         0xE2900800
#define S5P_UART3_BASE         0xE2900C00
#define S5P_SYS_TIMER_BASE     0xE2600000
#define S5P_PWM_BASE           0xE2500000
#define S5P_FIMD0_BASE         0xF8000000
#define S5P_MIPI_DSIM0_BASE    0xF8100000
#define S5P_WDT_BASE           0xE2700000
#define S5P_SDHCI0_BASE        0xE2A00000
#define S5P_SDHCI1_BASE        0xE2B00000
#define S5P_SDHCI2_BASE        0xE2C00000
#define S5P_SDHCI3_BASE        0xE2D00000
#define S5P_I2C0_BASE          0xE2800000
#define S5P_I2C1_BASE          0xE2810000
#define S5P_I2C2_BASE          0xE2820000
#define S5P_I2C3_BASE          0xE2830000

/* PMU INFORM registers (syscon + 0xF000) */
#define PMU_INFORM0            (S5P_SYSCON_BASE + 0xF000)
#define PMU_INFORM1            (S5P_SYSCON_BASE + 0xF004)
#define PMU_INFORM2            (S5P_SYSCON_BASE + 0xF008)
/* PMU INFORM registers - Samsung uses INFORM0-2 (verified from cpuidle.c:316-321, pm.c:76):
 *   INFORM0 (0xF000): resume address
 *   INFORM1 (0xF004): idle mode
 *   INFORM2 (0xF008): register recovery block phys addr
 * INFORM3-7 unused by Samsung kernel code. We use INFORM7 (0xF01C) for our breadcrumb
 * to avoid any conflict with Samsung SBL reboot-mode convention (unverified from source).
 */
#define PMU_INFORM3            (S5P_SYSCON_BASE + 0xF00C)  /* Unused by Samsung kernel */
#define PMU_INFORM4            (S5P_SYSCON_BASE + 0xF010)  /* Unused by Samsung kernel */
#define PMU_INFORM5            (S5P_SYSCON_BASE + 0xF014)  /* Unused by Samsung kernel */
#define PMU_INFORM6            (S5P_SYSCON_BASE + 0xF018)  /* Unused by Samsung kernel */
#define PMU_INFORM7            (S5P_SYSCON_BASE + 0xF01C)  /* Our stage breadcrumb */

#define BOOT_NORMAL            0x12345670
#define BOOT_DOWNLOAD          0x12345671
#define BOOT_RECOVERY          0x12345672
#define BOOT_STAGE_SHIFT       24
#define BOOT_STAGE_MASK        0xFF000000

/* VIC registers (PL190) */
#define VIC_IRQL_STATUS        0x000
#define VIC_FIQ_STATUS         0x004
#define VIC_RAW_INTR           0x008
#define VIC_INT_SELECT         0x00C
#define VIC_INT_ENABLE         0x010
#define VIC_INT_EN_CLEAR       0x014
#define VIC_SOFT_INT           0x018
#define VIC_SOFT_INT_CLEAR     0x01C
#define VIC_PROTECTION         0x020
#define VIC_VECT_ADDR          0x030
#define VIC_DEF_VECT_ADDR      0x034
#define VIC_VECT_BASE(x)       (0x100 + (x) * 4)
#define VIC_PRI_BASE(x)        0x200 + (x) * 4

/* VIC interrupt numbers (S5PV210 - 4 x VIC, 32 each = 128 total) */
#define VIC0_INT_BASE          0
#define VIC1_INT_BASE          32
#define VIC2_INT_BASE          64
#define VIC3_INT_BASE          96

/* System Timer (24 MHz XXTI) */
#define SYS_TIMER_CNT_LOW      (S5P_SYS_TIMER_BASE + 0x00)
#define SYS_TIMER_CNT_HIGH     (S5P_SYS_TIMER_BASE + 0x04)
#define SYS_TIMER_MATCH0       (S5P_SYS_TIMER_BASE + 0x08)
#define SYS_TIMER_MATCH1       (S5P_SYS_TIMER_BASE + 0x0C)
#define SYS_TIMER_MATCH2       (S5P_SYS_TIMER_BASE + 0x10)
#define SYS_TIMER_MATCH3       (S5P_SYS_TIMER_BASE + 0x14)
#define SYS_TIMER_CTRL         (S5P_SYS_TIMER_BASE + 0x18)
#define SYS_TIMER_INT_EN       (S5P_SYS_TIMER_BASE + 0x1C)
#define SYS_TIMER_INT_CLR      (S5P_SYS_TIMER_BASE + 0x20)

/* PWM Timer */
#define PWM_TCFG0              (S5P_PWM_BASE + 0x00)
#define PWM_TCFG1              (S5P_PWM_BASE + 0x04)
#define PWM_TCON               (S5P_PWM_BASE + 0x08)
#define PWM_TCNTB0             (S5P_PWM_BASE + 0x0C)
#define PWM_TCMPB0             (S5P_PWM_BASE + 0x10)
#define PWM_TCNTO0             (S5P_PWM_BASE + 0x14)
#define PWM_TCNTB1             (S5P_PWM_BASE + 0x18)
#define PWM_TCMPB1             (S5P_PWM_BASE + 0x1C)
#define PWM_TCNTO1             (S5P_PWM_BASE + 0x20)
#define PWM_TCNTB2             (S5P_PWM_BASE + 0x24)
#define PWM_TCMPB2             (S5P_PWM_BASE + 0x28)
#define PWM_TCNTO2             (S5P_PWM_BASE + 0x2C)
#define PWM_TCNTB3             (S5P_PWM_BASE + 0x30)
#define PWM_TCMPB3             (S5P_PWM_BASE + 0x34)
#define PWM_TCNTO3             (S5P_PWM_BASE + 0x38)
#define PWM_TCNTB4             (S5P_PWM_BASE + 0x3C)
#define PWM_TCMPB4             (S5P_PWM_BASE + 0x40)
#define PWM_TCNTO4             (S5P_PWM_BASE + 0x44)

#define PWM_TCON_START0        (1 << 0)
#define PWM_TCON_MANUAL0       (1 << 1)
#define PWM_TCON_INVERT0       (1 << 2)
#define PWM_TCON_AUTO0         (1 << 3)
#define PWM_TCON_START1        (1 << 8)
#define PWM_TCON_MANUAL1       (1 << 9)
#define PWM_TCON_INVERT1       (1 << 10)
#define PWM_TCON_AUTO1         (1 << 11)

/* UART registers (S5PV210 variant) */
#define UART_ULCON             0x00
#define UART_UCON              0x04
#define UART_UFCON             0x08
#define UART_UMCON             0x0C
#define UART_UTRSTAT           0x10
#define UART_UERSTAT           0x14
#define UART_UFSTAT            0x18
#define UART_UMSTAT            0x1C
#define UART_UTXH              0x20
#define UART_URXH              0x24
#define UART_UBRDIV            0x28
#define UART_UDIVSLOT          0x2C
#define UART_UINTP             0x30
#define UART_UINTSP            0x34
#define UART_UINTM             0x38

#define S5PV210_UCON_PCLK      (0 << 10)
#define S5PV210_UCON_UCLK      (1 << 10)
#define S5PV210_UFCON_FIFOMODE (1 << 0)
#define S5PV210_UFCON_TXTRIG0  (0 << 8)
#define S5PV210_UFCON_RXTRIG8  (2 << 4)
#define UART_ULCON_8N1         (0x3)
#define UART_UTRSTAT_TXE       (1 << 2)

/* FIMD0 registers */
#define FIMD_WINCON0           0x020
#define FIMD_WINCON1           0x024
#define FIMD_WINCON2           0x028
#define FIMD_WINCON3           0x02C
#define FIMD_WINCON4           0x030
#define FIMD_VIDCON0           0x000
#define FIMD_VIDCON1           0x004
#define FIMD_VIDTCON0          0x008
#define FIMD_VIDTCON1          0x00C
#define FIMD_VIDTCON2          0x010
#define FIMD_WIN0MAP           0x040
#define FIMD_WIN1MAP           0x044
#define FIMD_WIN2MAP           0x048
#define FIMD_WIN3MAP           0x04C
#define FIMD_WIN4MAP           0x050
#define FIMD_VIDOSD0A          0x054
#define FIMD_VIDOSD0B          0x058
#define FIMD_VIDOSD0C          0x05C
#define FIMD_VIDOSD1A          0x060
#define FIMD_VIDOSD1B          0x064
#define FIMD_VIDOSD1C          0x068
#define FIMD_VIDOSD2A          0x06C
#define FIMD_VIDOSD2B          0x070
#define FIMD_VIDOSD2C          0x074
#define FIMD_VIDOSD3A          0x078
#define FIMD_VIDOSD3B          0x07C
#define FIMD_VIDOSD3C          0x080
#define FIMD_VIDOSD4A          0x084
#define FIMD_VIDOSD4B          0x088
#define FIMD_VIDOSD4C          0x08C
#define FIMD_VIDW00ADD0B0      0x0A0
#define FIMD_VIDW00ADD1B0      0x0A4
#define FIMD_VIDW00ADD2B0      0x0A8
#define FIMD_VIDW01ADD0B0      0x0B0
#define FIMD_VIDW01ADD1B0      0x0B4
#define FIMD_VIDW01ADD2B0      0x0B8
#define FIMD_VIDW02ADD0B0      0x0C0
#define FIMD_VIDW02ADD1B0      0x0C4
#define FIMD_VIDW02ADD2B0      0x0C8
#define FIMD_VIDW03ADD0B0      0x0D0
#define FIMD_VIDW03ADD1B0      0x0D4
#define FIMD_VIDW03ADD2B0      0x0D8
#define FIMD_VIDW04ADD0B0      0x0E0
#define FIMD_VIDW04ADD1B0      0x0E4
#define FIMD_VIDW04ADD2B0      0x0E8
#define FIMD_VIDINTCON0        0x0F0
#define FIMD_VIDINTCON1        0x0F4
#define FIMD_VIDINTCON2        0x0F8
#define FIMD_W0KEYCON0         0x100
#define FIMD_W1KEYCON0         0x104
#define FIMD_W2KEYCON0         0x108
#define FIMD_W3KEYCON0         0x10C
#define FIMD_W4KEYCON0         0x110
#define FIMD_W0KEYCON1         0x114
#define FIMD_W1KEYCON1         0x118
#define FIMD_W2KEYCON1         0x11C
#define FIMD_W3KEYCON1         0x120
#define FIMD_W4KEYCON1         0x124
#define FIMD_W0KEYCON_F        0x128
#define FIMD_W1KEYCON_F        0x12C
#define FIMD_W2KEYCON_F        0x130
#define FIMD_W3KEYCON_F        0x134
#define FIMD_W4KEYCON_F        0x138

#define VIDCON0_ENVID          (1 << 0)
#define VIDCON0_ENVID_F        (1 << 1)
#define VIDCON0_PNRMODE_RGB    (0 << 2)
#define VIDCON0_BPPMODE_RGB565 (0x5 << 4)
#define VIDCON0_BPPMODE_RGB888 (0x6 << 4)
#define VIDCON0_CLKVAL_SHIFT   6
#define WINCON0_ENWIN          (1 << 0)
#define WINCON0_BPP_16BPP      (0x5 << 2)
#define WINCON0_BPP_24BPP      (0x6 << 2)

/* WDT registers */
#define WDT_WTCON              0x00
#define WDT_WTDAT              0x04
#define WDT_WTCNT              0x08
#define WDT_WTCLRINT           0x0C

#define WDT_WTCON_PRESCALE_SHIFT  8
#define WDT_WTCON_DIV_SHIFT       12
#define WDT_WTCON_ENABLE          (1 << 5)
#define WDT_WTCON_RESET           (1 << 0)
#define WDT_WTCON_INT_ENABLE      (1 << 2)

/* GPIO registers (per bank, 0x100 per bank) */
#define GPIO_GPX_BASE(x)       (S5P_GPIO_BASE + (x) * 0x100)
#define GPIO_CON               0x00
#define GPIO_DAT               0x04
#define GPIO_PUD               0x08
#define GPIO_DRV               0x0C
#define GPIO_CONPDN            0x10
#define GPIO_PUDPDN            0x14

/* GPD0 - Backlight PWM (GPD0[3] = TOUT0) */
#define GPD0_BASE              GPIO_GPX_BASE(3)
#define GPD0_CON               (GPD0_BASE + GPIO_CON)
#define GPD0_DAT               (GPD0_BASE + GPIO_DAT)

/* I2C registers (for MAX77693 PMIC / vibrator) */
#define I2C_CON                0x00
#define I2C_STAT               0x04
#define I2C_ADD                0x08
#define I2C_DS                 0x0C
#define I2C_LC                 0x10
#define I2C_CON_ACKEN          (1 << 7)
#define I2C_CON_TXRX           (1 << 5)
#define I2C_CON_MASTER         (1 << 6)
#define I2C_STAT_START         (1 << 7)
#define I2C_STAT_TXRX          (1 << 6)
#define I2C_STAT_ACK           (1 << 5)

/* SDHCI registers */
#define SDHCI_SYSAD            0x00
#define SDHCI_BLKSZ            0x04
#define SDHCI_BLKCNT           0x06
#define SDHCI_ARG              0x08
#define SDHCI_CMD              0x0C
#define SDHCI_RESP             0x10
#define SDHCI_DATA             0x20
#define SDHCI_PSTATE           0x24
#define SDHCI_HOSTCTL          0x28
#define SDHCI_PWRCTL           0x29
#define SDHCI_BLKCTL           0x2A
#define SDHCI_CLKCTL           0x2C
#define SDHCI_CAP              0x40
#define SDHCI_MAXCURR          0x48

/* S5PV210-specific interrupt mappings (from kernel source) */
#define IRQ_TIMER0             (VIC0_INT_BASE + 26)   /* PWM Timer 0 */
#define IRQ_TIMER1             (VIC0_INT_BASE + 27)   /* PWM Timer 1 */
#define IRQ_TIMER2             (VIC0_INT_BASE + 28)   /* PWM Timer 2 */
#define IRQ_TIMER3             (VIC0_INT_BASE + 29)   /* PWM Timer 3 */
#define IRQ_TIMER4             (VIC0_INT_BASE + 30)   /* PWM Timer 4 */
#define IRQ_UART0              (VIC0_INT_BASE + 9)    /* UART0 */
#define IRQ_UART1              (VIC0_INT_BASE + 10)   /* UART1 */
#define IRQ_UART2              (VIC0_INT_BASE + 11)   /* UART2 */
#define IRQ_UART3              (VIC0_INT_BASE + 12)   /* UART3 */
#define IRQ_FIMD0              (VIC1_INT_BASE + 0)    /* FIMD0 */
#define IRQ_MIPI_DSIM0         (VIC1_INT_BASE + 1)    /* MIPI DSIM0 */
#define IRQ_SDHCI0             (VIC1_INT_BASE + 16)   /* SDHCI0 */
#define IRQ_SDHCI1             (VIC1_INT_BASE + 17)   /* SDHCI1 */
#define IRQ_SDHCI2             (VIC1_INT_BASE + 18)   /* SDHCI2 */
#define IRQ_SDHCI3             (VIC1_INT_BASE + 19)   /* SDHCI3 */
#define IRQ_I2C0               (VIC1_INT_BASE + 20)   /* I2C0 */
#define IRQ_I2C1               (VIC1_INT_BASE + 21)   /* I2C1 */
#define IRQ_I2C2               (VIC1_INT_BASE + 22)   /* I2C2 */
#define IRQ_I2C3               (VIC1_INT_BASE + 23)   /* I2C3 */
#define IRQ_WDT                (VIC1_INT_BASE + 30)   /* Watchdog */

/* VIC function declarations */
void vic_init(void);
void vic_enable_irq(uint32_t irq);
void vic_disable_irq(uint32_t irq);
void vic_set_vector(uint32_t irq, void (*handler)(void));
void vic_set_priority(uint32_t irq, uint32_t priority);
uint32_t vic_get_pending(uint32_t vic_num);
uint32_t vic_get_fiq(uint32_t vic_num);
uint32_t vic_acknowledge(uint32_t vic_num);
void vic_eoi(uint32_t vic_num);
extern void vic_default_handler(void);

/* Timer function declarations */
void sys_timer_init(void);
uint64_t exy_timebase(void);
void timer_init(void);
void timer_set_decrementer(uint32_t ticks);
uint32_t timer_get_decrementer(void);
void timer_decrementer_handler(void);
void udelay(uint32_t us);
void mdelay(uint32_t ms);

/* UART function declarations */
void uart_init(void);
void uart_putc(char c);
void uart_puts(const char *s);

/* Memory map */
#define DRAM_BASE              0x40000000
#define DRAM_SIZE              (512 * 1024 * 1024)  /* 512 MB */

/* Framebuffer function declarations */
void fb_init(void);
void fb_fill(uint16_t color);
void fb_putc(int x, int y, char c, uint16_t fg, uint16_t bg);
void fb_puts(int x, int y, const char *s, uint16_t fg, uint16_t bg);
void fb_set_stage_color(uint32_t stage);

/* Coarse signal function declarations */
void coarse_init(void);
void coarse_set_stage(uint32_t stage);
void backlight_init(void);
void backlight_set(int percent);
void backlight_on(void);
void backlight_off(void);
void vibrator_init(void);
int max77693_write(uint8_t reg, uint8_t val);
void vibrate(int duration_ms, int strength);

/* Inline register access */
static inline void writel(uint32_t val, uint32_t addr) {
    *(volatile uint32_t *)addr = val;
}

static inline uint32_t readl(uint32_t addr) {
    return *(volatile uint32_t *)addr;
}

static inline void writeb(uint8_t val, uint32_t addr) {
    *(volatile uint8_t *)addr = val;
}

static inline uint8_t readb(uint32_t addr) {
    return *(volatile uint8_t *)addr;
}

#endif /* S5PV210_H */