/**
 * PINS Generated Driver Source File
 *
 * @file      pins.c
 * @brief     GPIO and PPS configuration for QSPI Flash Demo
 * @skipline  Device : dsPIC33AK512MPS512
 *
 * QSPI Flash Pin Connections on Curiosity Platform Board:
 * --------------------------------------------------------
 * P74_QSPI_MOSI  -> RP13/RA12  (Pin 3)   - Data Out to Flash
 * P76_QSPI_SCK   -> RP66/RE1   (Pin 2)   - Clock (PTG generated)
 * P78_QSPI_HOLD  -> RP65/RE0   (Pin 1)   - Hold (active low)
 * P80_QSPI_WP    -> RP68/RE3   (Pin 6)   - Write Protect (active low)
 * P82_QSPI_MISO  -> RP14/RA13  (Pin 12)  - Data In from Flash
 * P84_QSPI_CS    -> RP64/RD15  (Pin 97)  - Chip Select (active low)
 *
 * In Quad mode, data lines become bidirectional:
 * IO0 (MOSI) -> RA12
 * IO1 (MISO) -> RA13
 * IO2 (WP)   -> RE3
 * IO3 (HOLD) -> RE0
 */

#include <xc.h>
#include <stddef.h>
#include "../pins.h"

#define PINS_PPSLock()           (RPCONbits.IOLOCK = 1)
#define PINS_PPSUnlock()         (RPCONbits.IOLOCK = 0)

void PINS_Initialize(void)
{
    /****************************************************************************
     * Setting the Output Latch SFR(s)
     ***************************************************************************/
    LATA = 0x0000UL;
    LATB = 0x0000UL;
    LATC = 0x0000UL;
    LATD = 0x8000UL;    // RD15 (CS) high initially
    LATE = 0x0009UL;    // RE0 (HOLD) and RE3 (WP) high initially
    LATF = 0x0000UL;
    LATG = 0x0000UL;
    LATH = 0x0002UL;

    /****************************************************************************
     * Setting the GPIO Direction SFR(s)
     * QSPI pins configured for initial SPI mode (single data line)
     ***************************************************************************/
    TRISA = 0xDFFFUL;   // RA12 output (MOSI), RA13 input (MISO)
    TRISB = 0xFFFFUL;
    TRISC = 0xFFFFUL;
    TRISD = 0x7FFFUL;   // RD15 output (CS)
    TRISE = 0x07F4UL;   // RE0 output (HOLD), RE1 output (SCK), RE3 output (WP)
    TRISF = 0x0FEFUL;
    TRISG = 0x03F7UL;
    TRISH = 0x0005UL;

    /****************************************************************************
     * Setting the Weak Pull Up and Weak Pull Down SFR(s)
     ***************************************************************************/
    CNPUA = 0x0000UL;
    CNPUB = 0x0000UL;
    CNPUC = 0x0000UL;
    CNPUD = 0x0000UL;
    CNPUE = 0x0000UL;
    CNPUF = 0x0000UL;
    CNPUG = 0x0000UL;
    CNPUH = 0x0000UL;
    CNPDA = 0x0000UL;
    CNPDB = 0x0000UL;
    CNPDC = 0x0000UL;
    CNPDD = 0x0000UL;
    CNPDE = 0x0000UL;
    CNPDF = 0x0000UL;
    CNPDG = 0x0000UL;
    CNPDH = 0x0000UL;

    /****************************************************************************
     * Setting the Open Drain SFR(s)
     ***************************************************************************/
    ODCA = 0x0000UL;
    ODCB = 0x0000UL;
    ODCC = 0x0000UL;
    ODCD = 0x0000UL;
    ODCE = 0x0000UL;
    ODCF = 0x0000UL;
    ODCG = 0x0000UL;
    ODCH = 0x0000UL;

    /****************************************************************************
     * Setting the Analog/Digital Configuration SFR(s)
     * All QSPI pins must be digital
     ***************************************************************************/
    ANSELA = 0xCFFFUL;  // RA12, RA13 digital
    ANSELB = 0xFFFFUL;
    ANSELE = 0x0000UL;  // RE0, RE1, RE3 digital
    ANSELF = 0x0001UL;

    /****************************************************************************
     * Set the PPS for UART (debug output)
     ***************************************************************************/
    PINS_PPSUnlock();

    // UART1 for debug: RD1 = U1RX, RH1 = U1TX
    RPINR13bits.U1RXR = 0x0032UL;   // RD1->UART1:U1RX
    RPOR28bits.RP114R = 0x0013UL;   // RH1->UART1:U1TX

    PINS_PPSLock();
}

/**
 * @brief Configure QSPI data pins for quad mode (all bidirectional)
 */
void PINS_QSPI_QuadModeEnable(void)
{
    // Set all 4 data pins as outputs for writing
    TRISAbits.TRISA12 = 0;  // IO0 output
    TRISAbits.TRISA13 = 0;  // IO1 output
    TRISEbits.TRISE3 = 0;   // IO2 output
    TRISEbits.TRISE0 = 0;   // IO3 output
}

/**
 * @brief Configure QSPI data pins for quad read (all inputs)
 */
void PINS_QSPI_QuadReadMode(void)
{
    // Set all 4 data pins as inputs for reading
    TRISAbits.TRISA12 = 1;  // IO0 input
    TRISAbits.TRISA13 = 1;  // IO1 input
    TRISEbits.TRISE3 = 1;   // IO2 input
    TRISEbits.TRISE0 = 1;   // IO3 input
}

/**
 * @brief Configure QSPI data pins for single SPI mode
 */
void PINS_QSPI_SingleModeEnable(void)
{
    // MOSI output, MISO input, HOLD/WP outputs (active high)
    TRISAbits.TRISA12 = 0;  // MOSI output
    TRISAbits.TRISA13 = 1;  // MISO input
    TRISEbits.TRISE3 = 0;   // WP output (drive high)
    TRISEbits.TRISE0 = 0;   // HOLD output (drive high)
    LATEbits.LATE3 = 1;     // WP = high (not write protected)
    LATEbits.LATE0 = 1;     // HOLD = high (not held)
}
