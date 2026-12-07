/*
 * UART0 Driver for S5PV210 (Polled)
 * Verified from s5pv210-linux-froyo source (regs-serial.h)
 * UART0 @ 0xE2900000, PCLK clock
 */

#include "s5pv210.h"

/* Initialize UART0 for 115200 8N1 */
void uart_init(void) {
    /* GPIO configuration for UART0: GPA0[0]=RX, GPA0[1]=TX */
    /* GPA0 CON register: bits 0-3 = RX, bits 4-7 = TX */
    uint32_t gpa0_con = readl(S5P_GPIO_BASE + 0x00);  /* GPA0 CON */
    gpa0_con &= ~0xFF;
    gpa0_con |= (0x2 << 0) | (0x2 << 4);  /* AF2 = UART0 */
    writel(gpa0_con, S5P_GPIO_BASE + 0x00);

    /* Disable FIFO, set 8N1 */
    writel(UART_ULCON_8N1, S5P_UART0_BASE + UART_ULCON);

    /* UCON: PCLK, interrupt/poll mode, Tx/Rx FIFO level */
    writel(S5PV210_UCON_PCLK | S5PV210_UFCON_FIFOMODE |
           S5PV210_UFCON_TXTRIG0 | S5PV210_UFCON_RXTRIG8,
           S5P_UART0_BASE + UART_UCON);

    /* UFCON: enable FIFO, trigger levels */
    writel(S5PV210_UFCON_FIFOMODE | S5PV210_UFCON_TXTRIG0 | S5PV210_UFCON_RXTRIG8,
           S5P_UART0_BASE + UART_UFCON);

    /* UBRDIV for 115200 @ PCLK (66.5 MHz typical) */
    /* UBRDIV = (PCLK / (16 * baud)) - 1 = (66500000 / (16 * 115200)) - 1 = 35 */
    writel(35, S5P_UART0_BASE + UART_UBRDIV);
    writel(0x08, S5P_UART0_BASE + UART_UDIVSLOT);  /* UDIVSLOT for 35 */
}

/* Polled putc */
void uart_putc(char c) {
    /* Wait for Tx FIFO not full */
    while (!(readl(S5P_UART0_BASE + UART_UTRSTAT) & UART_UTRSTAT_TXE));
    writel(c, S5P_UART0_BASE + UART_UTXH);
}

/* Polled puts */
void uart_puts(const char *s) {
    while (*s) {
        if (*s == '\n') uart_putc('\r');
        uart_putc(*s++);
    }
}

/* Polled getc (blocking) */
char uart_getc(void) {
    while (!(readl(S5P_UART0_BASE + UART_UTRSTAT) & 0x1));  /* Rx data ready */
    return readl(S5P_UART0_BASE + UART_URXH);
}

/* Check if data available */
int uart_tstc(void) {
    return readl(S5P_UART0_BASE + UART_UTRSTAT) & 0x1;
}