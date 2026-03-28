/**
 * UART1 Generated Driver Source File
 *
 * @file      uart1.c
 * @brief     UART1 implementation for debug output
 * @skipline  Device : dsPIC33AK512MPS512
 */

#include <stdint.h>
#include <stddef.h>
#include <xc.h>
#include "../uart1.h"

static const char hexDigits[] = "0123456789ABCDEF";

void UART1_Initialize(void)
{
    // MODE Asynchronous 8-bit UART
    // CLKMOD enabled for fractional baud rate
    U1CON = 0x8000000UL;

    // STAT register
    U1STAT = 0x2E0080UL;

    // BaudRate 115200; Frequency 100000000 Hz; BRG 868
    U1BRG = 0x364UL;

    // Enable UART
    U1CONbits.ON = 1;
    U1CONbits.TXEN = 1;
    U1CONbits.RXEN = 1;
}

void UART1_Write(uint8_t data)
{
    while (U1STATbits.TXBF == 1);  // Wait if TX buffer full
    U1TXB = data;
}

void UART1_WriteString(const char *str)
{
    while (*str)
    {
        UART1_Write(*str++);
    }
}

void UART1_WriteHex8(uint8_t data)
{
    UART1_Write(hexDigits[(data >> 4) & 0x0F]);
    UART1_Write(hexDigits[data & 0x0F]);
}

void UART1_WriteHex16(uint16_t data)
{
    UART1_WriteHex8((data >> 8) & 0xFF);
    UART1_WriteHex8(data & 0xFF);
}

void UART1_WriteHex32(uint32_t data)
{
    UART1_WriteHex16((data >> 16) & 0xFFFF);
    UART1_WriteHex16(data & 0xFFFF);
}

bool UART1_IsTxReady(void)
{
    return (U1STATbits.TXBF == 0);
}

bool UART1_IsRxReady(void)
{
    return (U1STATbits.RXBE == 0);
}

uint8_t UART1_Read(void)
{
    while (U1STATbits.RXBE == 1);  // Wait for data
    return U1RXB;
}
