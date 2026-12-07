/*
 * VIC (PL190) Interrupt Controller Driver for S5PV210
 * 4 x VIC controllers: VIC0 @ 0xF2000000, VIC1 @ 0xF2100000, VIC2 @ 0xF2200000, VIC3 @ 0xF2300000
 * Verified from s5pv210-linux-froyo source
 */

#include "s5pv210.h"

/* Default handler defined in vectors.S */
extern void vic_default_handler(void);

static const uint32_t vic_bases[4] = {
    S5P_VIC0_BASE,
    S5P_VIC1_BASE,
    S5P_VIC2_BASE,
    S5P_VIC3_BASE
};

/* Initialize all 4 VIC controllers */
void vic_init(void) {
    for (int v = 0; v < 4; v++) {
        uint32_t base = vic_bases[v];

        /* Disable all interrupts */
        writel(0xFFFFFFFF, base + VIC_INT_EN_CLEAR);

        /* Clear any pending software interrupts */
        writel(0xFFFFFFFF, base + VIC_SOFT_INT_CLEAR);

        /* Set all interrupts as IRQ (not FIQ) */
        writel(0x00000000, base + VIC_INT_SELECT);

        /* Set default vector address */
        writel(0, base + VIC_DEF_VECT_ADDR);

        /* Set vector addresses for all 32 sources to default handler */
        for (int i = 0; i < 32; i++) {
            writel((uint32_t)vic_default_handler, base + VIC_VECT_BASE(i));
            /* Priority: higher = more important */
            writel(0xF - (i % 16), base + VIC_PRI_BASE(i));
        }

        /* Enable VIC protection (only privileged access) */
        writel(1, base + VIC_PROTECTION);
    }
}

/* Enable a specific interrupt */
void vic_enable_irq(uint32_t irq) {
    if (irq >= 128) return;
    uint32_t v = irq / 32;
    uint32_t bit = irq % 32;
    writel(1 << bit, vic_bases[v] + VIC_INT_ENABLE);
}

/* Disable a specific interrupt */
void vic_disable_irq(uint32_t irq) {
    if (irq >= 128) return;
    uint32_t v = irq / 32;
    uint32_t bit = irq % 32;
    writel(1 << bit, vic_bases[v] + VIC_INT_EN_CLEAR);
}

/* Set interrupt handler vector */
void vic_set_vector(uint32_t irq, void (*handler)(void)) {
    if (irq >= 128) return;
    uint32_t v = irq / 32;
    writel((uint32_t)handler, vic_bases[v] + VIC_VECT_BASE(irq % 32));
}

/* Set interrupt priority (0-15, higher = more important) */
void vic_set_priority(uint32_t irq, uint32_t priority) {
    if (irq >= 128) return;
    if (priority > 15) priority = 15;
    uint32_t v = irq / 32;
    writel(priority, vic_bases[v] + VIC_PRI_BASE(irq % 32));
}

/* Get pending IRQ status */
uint32_t vic_get_pending(uint32_t vic_num) {
    if (vic_num >= 4) return 0;
    return readl(vic_bases[vic_num] + VIC_IRQL_STATUS);
}

/* Get pending FIQ status */
uint32_t vic_get_fiq(uint32_t vic_num) {
    if (vic_num >= 4) return 0;
    return readl(vic_bases[vic_num] + VIC_FIQ_STATUS);
}

/* Acknowledge current interrupt (read vector address) */
uint32_t vic_acknowledge(uint32_t vic_num) {
    if (vic_num >= 4) return 0;
    return readl(vic_bases[vic_num] + VIC_VECT_ADDR);
}

/* End of interrupt */
void vic_eoi(uint32_t vic_num) {
    if (vic_num >= 4) return;
    writel(0, vic_bases[vic_num] + VIC_VECT_ADDR);
}