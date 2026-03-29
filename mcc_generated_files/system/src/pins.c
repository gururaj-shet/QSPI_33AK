/**
 * @file pins.c
 * @brief Pin Configuration Implementation for dsPIC33AK512MPS512
 */

#include "../pins.h"
#include <xc.h>

void PINS_Initialize(void)
{
    /* ========== Configure LED Pin (RC8 on DIM) ========== */

    /* Disable analog function on Port C */
    ANSELC = 0x0000UL;

    /* Configure RC8 as output (LED0 on DIM board) */
    TRISC &= ~(1UL << 8);

    /* Turn off LED initially */
    LATC &= ~(1UL << 8);

    /* ========== Configure QSPI Pins ========== */

    /* Disable analog function on Port B pins used for QSPI */
    ANSELB &= ~0x003FUL;    /* RB0-RB5 as digital */

    /* Configure QSPI pins as outputs initially */
    TRISB &= ~0x003FUL;     /* RB0-RB5 as outputs */

    /* Set initial states */
    LATB &= ~0x001FUL;      /* IO0-IO3, CLK = low */
    LATB |= 0x0020UL;       /* CS = high (deasserted) */

    /* ========== Configure UART1 Pins ========== */

    /* RH1 = UART1 TX (output) - RP114 */
    TRISH &= ~(1UL << 1);

    /* RD1 = UART1 RX (input) - RP50 */
    TRISD |= (1UL << 1);

    /* Initialize PPS */
    PINS_PPS_Initialize();
}

void PINS_PPS_Initialize(void)
{
    /* Unlock PPS */
    RPCONbits.IOLOCK = 0;

    /* ========== UART1 Pin Mapping (for DIM board) ========== */

    /* Map UART1 TX to RP114 (RH1) - function code 0x13 */
    RPOR28bits.RP114R = 0x13U;

    /* Map UART1 RX from RP50 (RD1) */
    RPINR13bits.U1RXR = 0x32U;  /* 0x32 = 50 decimal = RP50 */

    /* Lock PPS */
    RPCONbits.IOLOCK = 1;
}
