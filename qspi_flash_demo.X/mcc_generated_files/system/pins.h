/**
 * PINS Generated Driver Header File
 *
 * @file      pins.h
 * @brief     GPIO and PPS definitions for QSPI Flash Demo
 * @skipline  Device : dsPIC33AK512MPS512
 */

#ifndef PINS_H
#define PINS_H

#include <xc.h>

/**
 * @brief QSPI Pin Definitions
 */
// QSPI Clock - RE1 (RP66)
#define QSPI_SCK_TRIS       TRISEbits.TRISE1
#define QSPI_SCK_LAT        LATEbits.LATE1
#define QSPI_SCK_PORT       PORTEbits.RE1

// QSPI Chip Select - RD15 (RP64)
#define QSPI_CS_TRIS        TRISDbits.TRISD15
#define QSPI_CS_LAT         LATDbits.LATD15
#define QSPI_CS_PORT        PORTDbits.RD15

// QSPI Data 0 (MOSI) - RA12 (RP13)
#define QSPI_IO0_TRIS       TRISAbits.TRISA12
#define QSPI_IO0_LAT        LATAbits.LATA12
#define QSPI_IO0_PORT       PORTAbits.RA12

// QSPI Data 1 (MISO) - RA13 (RP14)
#define QSPI_IO1_TRIS       TRISAbits.TRISA13
#define QSPI_IO1_LAT        LATAbits.LATA13
#define QSPI_IO1_PORT       PORTAbits.RA13

// QSPI Data 2 (WP#) - RE3 (RP68)
#define QSPI_IO2_TRIS       TRISEbits.TRISE3
#define QSPI_IO2_LAT        LATEbits.LATE3
#define QSPI_IO2_PORT       PORTEbits.RE3

// QSPI Data 3 (HOLD#) - RE0 (RP65)
#define QSPI_IO3_TRIS       TRISEbits.TRISE0
#define QSPI_IO3_LAT        LATEbits.LATE0
#define QSPI_IO3_PORT       PORTEbits.RE0

// LED for status indication - RC8 (LED0)
#define LED0_TRIS           TRISCbits.TRISC8
#define LED0_LAT            LATCbits.LATC8

/**
 * @brief Macros for QSPI CS control
 */
#define QSPI_CS_LOW()       (QSPI_CS_LAT = 0)
#define QSPI_CS_HIGH()      (QSPI_CS_LAT = 1)

/**
 * @brief Macros for QSPI SCK control
 */
#define QSPI_SCK_LOW()      (QSPI_SCK_LAT = 0)
#define QSPI_SCK_HIGH()     (QSPI_SCK_LAT = 1)

/**
 * @brief Macros for QSPI IO0 (MOSI) control
 */
#define QSPI_IO0_LOW()      (QSPI_IO0_LAT = 0)
#define QSPI_IO0_HIGH()     (QSPI_IO0_LAT = 1)
#define QSPI_IO0_READ()     (QSPI_IO0_PORT)

/**
 * @brief Macros for QSPI IO1 (MISO) control
 */
#define QSPI_IO1_LOW()      (QSPI_IO1_LAT = 0)
#define QSPI_IO1_HIGH()     (QSPI_IO1_LAT = 1)
#define QSPI_IO1_READ()     (QSPI_IO1_PORT)

/**
 * @brief Macros for QSPI IO2 (WP#) control
 */
#define QSPI_IO2_LOW()      (QSPI_IO2_LAT = 0)
#define QSPI_IO2_HIGH()     (QSPI_IO2_LAT = 1)
#define QSPI_IO2_READ()     (QSPI_IO2_PORT)

/**
 * @brief Macros for QSPI IO3 (HOLD#) control
 */
#define QSPI_IO3_LOW()      (QSPI_IO3_LAT = 0)
#define QSPI_IO3_HIGH()     (QSPI_IO3_LAT = 1)
#define QSPI_IO3_READ()     (QSPI_IO3_PORT)

/**
 * @brief Function prototypes
 */
void PINS_Initialize(void);
void PINS_QSPI_QuadModeEnable(void);
void PINS_QSPI_QuadReadMode(void);
void PINS_QSPI_SingleModeEnable(void);

#endif /* PINS_H */
