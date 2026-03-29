/**
 * @file uart1.c
 * @brief UART1 Driver Implementation for dsPIC33AK512MPS512
 *
 * Uses dsPIC33AK register naming: U1CON, U1STAT, U1BRG, U1TXB, U1RXB
 */

#include "../uart1.h"
#include "../../system/clock.h"
#include <xc.h>
#include <stdarg.h>
#include <string.h>
#include <stdio.h>

/* ============================================================================
 * UART1 Implementation
 * ============================================================================ */

void UART1_Initialize(void)
{
    /* Disable UART1 for configuration */
    U1CONbits.ON = 0;

    /* Clear status register */
    U1STAT = 0x0UL;

    /* Configure U1CON register
     *
     * U1CON bits for dsPIC33AK:
     * - ON: UART enable
     * - TXEN: Transmit enable
     * - RXEN: Receive enable
     * - BRGS: Baud rate speed (0=standard, 1=high speed)
     * - CLKMOD: Clock mode selection
     * - MODE: UART mode selection (8N1, etc.)
     */
    U1CON = 0x0UL;

    /* Configure for 8-bit data, no parity, 1 stop bit */
    U1CONbits.MODE = 0x0;       /* 8-bit, no parity */
    U1CONbits.STP = 0;          /* 1 stop bit */
    U1CONbits.BRGS = 1;         /* High-speed baud rate (4x) */
    U1CONbits.CLKSEL = 0;       /* Use peripheral clock */

    /* Calculate baud rate
     * For BRGS=1 (high speed): Baud = Fcy / (4 * (BRG + 1))
     * BRG = (Fcy / (4 * Baud)) - 1
     *
     * Fcy = 100 MHz, Baud = 115200
     * BRG = (100000000 / (4 * 115200)) - 1 = 216.01 ≈ 216
     */
    uint32_t brg = (FCY / (4UL * UART1_BAUD_RATE)) - 1UL;
    U1BRG = brg;

    /* Enable transmit and receive */
    U1CONbits.TXEN = 1;
    U1CONbits.RXEN = 1;

    /* Enable UART1 */
    U1CONbits.ON = 1;
}

void UART1_Deinitialize(void)
{
    /* Disable UART1 */
    U1CONbits.ON = 0;
}

bool UART1_IsTxReady(void)
{
    /* Check if TX buffer is not full */
    return (U1STATbits.TXBF == 0);
}

bool UART1_IsRxReady(void)
{
    /* Check if RX buffer has data (not empty) */
    return (U1STATbits.RXBE == 0);
}

bool UART1_IsTxDone(void)
{
    /* Check if transmit is complete */
    return (U1STATbits.TXMTIF == 1);
}

void UART1_Write(uint8_t data)
{
    /* Wait for TX buffer to be ready */
    while (U1STATbits.TXBF == 1);

    /* Write data to transmit buffer */
    U1TXB = data;
}

uint8_t UART1_Read(void)
{
    /* Wait for data to be available */
    while (U1STATbits.RXBE == 1);

    /* Read and return received data */
    return (uint8_t)U1RXB;
}

void UART1_WriteString(const char *str)
{
    while (*str != '\0')
    {
        UART1_Write((uint8_t)*str++);
    }
}

void UART1_WriteBuffer(const uint8_t *buffer, size_t length)
{
    for (size_t i = 0; i < length; i++)
    {
        UART1_Write(buffer[i]);
    }
}

void UART1_Printf(const char *format, ...)
{
    char buffer[256];
    va_list args;

    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

    UART1_WriteString(buffer);
}

void UART1_PrintHex(uint32_t value, uint8_t digits)
{
    static const char hexChars[] = "0123456789ABCDEF";
    char buffer[9];
    int i;

    if (digits > 8) digits = 8;

    buffer[digits] = '\0';

    for (i = digits - 1; i >= 0; i--)
    {
        buffer[i] = hexChars[value & 0x0F];
        value >>= 4;
    }

    UART1_WriteString(buffer);
}

void UART1_PrintUInt(uint32_t value)
{
    char buffer[12];
    int i = 0;

    if (value == 0)
    {
        UART1_Write('0');
        return;
    }

    while (value > 0)
    {
        buffer[i++] = '0' + (value % 10);
        value /= 10;
    }

    while (i > 0)
    {
        UART1_Write(buffer[--i]);
    }
}

void UART1_PrintInt(int32_t value)
{
    if (value < 0)
    {
        UART1_Write('-');
        value = -value;
    }

    UART1_PrintUInt((uint32_t)value);
}

void UART1_PrintNewLine(void)
{
    UART1_Write('\r');
    UART1_Write('\n');
}

void UART1_HexDump(uint32_t addr, const uint8_t *data, size_t length)
{
    size_t i, j;

    for (i = 0; i < length; i += 16)
    {
        /* Print address */
        UART1_PrintHex(addr + i, 8);
        UART1_WriteString(": ");

        /* Print hex values */
        for (j = 0; j < 16; j++)
        {
            if (i + j < length)
            {
                UART1_PrintHex(data[i + j], 2);
                UART1_Write(' ');
            }
            else
            {
                UART1_WriteString("   ");
            }

            if (j == 7)
            {
                UART1_Write(' ');
            }
        }

        UART1_WriteString(" |");

        /* Print ASCII */
        for (j = 0; j < 16 && (i + j) < length; j++)
        {
            char c = data[i + j];
            if (c >= 32 && c < 127)
            {
                UART1_Write(c);
            }
            else
            {
                UART1_Write('.');
            }
        }

        UART1_WriteString("|\r\n");
    }
}
