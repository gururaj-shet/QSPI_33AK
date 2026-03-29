/**
 * @file main_uart_test.c
 * @brief Simple UART test for dsPIC33AK512MPS512 DIM
 *
 * Tests UART output without PLL - uses internal FRC
 */

#include <xc.h>
#include <stdint.h>

/* Simple delay */
void delay(uint32_t count)
{
    volatile uint32_t i;
    for (i = 0; i < count; i++) {
        __asm__ volatile ("nop");
    }
}

/* Send one character via UART1 */
void uart_putc(char c)
{
    while (U1STATbits.TXBF == 1);  /* Wait for TX buffer ready */
    U1TXB = c;
}

/* Send string via UART1 */
void uart_puts(const char *s)
{
    while (*s) {
        uart_putc(*s++);
    }
}

int main(void)
{
    /* ========== Configure LED on RC8 ========== */
    ANSELC = 0x0000UL;
    TRISC &= ~(1UL << 8);
    LATC |= (1UL << 8);  /* LED on */

    /* ========== Configure UART1 Pins ========== */
    /* RH1 = TX output */
    TRISH &= ~(1UL << 1);
    /* RD1 = RX input */
    TRISD |= (1UL << 1);

    /* ========== Configure PPS ========== */
    RPCONbits.IOLOCK = 0;
    RPOR28bits.RP114R = 0x13U;    /* U1TX on RP114 (RH1) */
    RPINR13bits.U1RXR = 0x32U;    /* U1RX from RP50 (RD1) */
    RPCONbits.IOLOCK = 1;

    /* ========== Configure UART1 ========== */
    U1CONbits.ON = 0;             /* Disable for config */
    U1CON = 0x0UL;

    U1CONbits.MODE = 0x0;         /* 8-bit, no parity */
    U1CONbits.STP = 0;            /* 1 stop bit */
    U1CONbits.BRGS = 1;           /* High-speed mode */
    U1CONbits.CLKSEL = 0;         /* Use FOSC/2 */

    /* Baud rate for 8 MHz FRC (no PLL)
     * Fcy = 4 MHz (FRC/2)
     * For BRGS=1: Baud = Fcy / (4 * (BRG + 1))
     * BRG = (Fcy / (4 * Baud)) - 1
     * BRG = (4000000 / (4 * 115200)) - 1 = 7.68 ≈ 8
     * Actual baud = 4000000 / (4 * 9) = 111111 (close enough)
     */
    U1BRG = 8;

    U1CONbits.TXEN = 1;           /* Enable TX */
    U1CONbits.RXEN = 1;           /* Enable RX */
    U1CONbits.ON = 1;             /* Enable UART */

    /* Small delay for UART to stabilize */
    delay(100000);

    /* Send test message */
    uart_puts("\r\n\r\n");
    uart_puts("=========================\r\n");
    uart_puts("UART Test - dsPIC33AK DIM\r\n");
    uart_puts("=========================\r\n");
    uart_puts("\r\n");

    /* Blink LED and send periodic message */
    while (1)
    {
        LATC ^= (1UL << 8);       /* Toggle LED */
        uart_puts("Hello from dsPIC33AK!\r\n");
        delay(500000);
    }

    return 0;
}
