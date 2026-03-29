/**
 * @file pins.h
 * @brief Pin Configuration for dsPIC33AK512MPS512 on Explorer 16/32
 */

#ifndef PINS_H
#define PINS_H

#include <xc.h>

/* ============================================================================
 * LED Definitions (dsPIC33AK512MPS512 GP DIM Board)
 * ============================================================================ */

/* LED0 - Status LED on RC8 */
#define LED_D3_TRIS     TRISCbits.TRISC8
#define LED_D3_LAT      LATCbits.LATC8
#define LED_D3_PORT     PORTCbits.RC8
#define LED_D3_SetHigh()    (LATC |= (1UL << 8))
#define LED_D3_SetLow()     (LATC &= ~(1UL << 8))
#define LED_D3_Toggle()     (LATC ^= (1UL << 8))

/* LED1 - Error LED on RC9 (if available) */
#define LED_D4_TRIS     TRISCbits.TRISC9
#define LED_D4_LAT      LATCbits.LATC9
#define LED_D4_SetHigh()    (LATC |= (1UL << 9))
#define LED_D4_SetLow()     (LATC &= ~(1UL << 9))
#define LED_D4_Toggle()     (LATC ^= (1UL << 9))

/* Convenience aliases */
#define LED_STATUS_SetHigh      LED_D3_SetHigh
#define LED_STATUS_SetLow       LED_D3_SetLow
#define LED_STATUS_Toggle       LED_D3_Toggle
#define LED_ERROR_SetHigh       LED_D4_SetHigh
#define LED_ERROR_SetLow        LED_D4_SetLow
#define LED_ERROR_Toggle        LED_D4_Toggle

/* ============================================================================
 * QSPI Pin Definitions
 * ============================================================================ */

/* QSPI IO0 (MOSI) - RB0 */
#define QSPI_IO0_TRIS       TRISBbits.TRISB0
#define QSPI_IO0_LAT        LATBbits.LATB0
#define QSPI_IO0_PORT       PORTBbits.RB0
#define QSPI_IO0_SetOutput()    (TRISB &= ~(1UL << 0))
#define QSPI_IO0_SetInput()     (TRISB |= (1UL << 0))
#define QSPI_IO0_SetHigh()      (LATB |= (1UL << 0))
#define QSPI_IO0_SetLow()       (LATB &= ~(1UL << 0))
#define QSPI_IO0_Get()          ((PORTB >> 0) & 1)

/* QSPI IO1 (MISO) - RB1 */
#define QSPI_IO1_TRIS       TRISBbits.TRISB1
#define QSPI_IO1_LAT        LATBbits.LATB1
#define QSPI_IO1_PORT       PORTBbits.RB1
#define QSPI_IO1_SetOutput()    (TRISB &= ~(1UL << 1))
#define QSPI_IO1_SetInput()     (TRISB |= (1UL << 1))
#define QSPI_IO1_SetHigh()      (LATB |= (1UL << 1))
#define QSPI_IO1_SetLow()       (LATB &= ~(1UL << 1))
#define QSPI_IO1_Get()          ((PORTB >> 1) & 1)

/* QSPI IO2 - RB2 */
#define QSPI_IO2_TRIS       TRISBbits.TRISB2
#define QSPI_IO2_LAT        LATBbits.LATB2
#define QSPI_IO2_PORT       PORTBbits.RB2
#define QSPI_IO2_SetOutput()    (TRISB &= ~(1UL << 2))
#define QSPI_IO2_SetInput()     (TRISB |= (1UL << 2))
#define QSPI_IO2_SetHigh()      (LATB |= (1UL << 2))
#define QSPI_IO2_SetLow()       (LATB &= ~(1UL << 2))
#define QSPI_IO2_Get()          ((PORTB >> 2) & 1)

/* QSPI IO3 - RB3 */
#define QSPI_IO3_TRIS       TRISBbits.TRISB3
#define QSPI_IO3_LAT        LATBbits.LATB3
#define QSPI_IO3_PORT       PORTBbits.RB3
#define QSPI_IO3_SetOutput()    (TRISB &= ~(1UL << 3))
#define QSPI_IO3_SetInput()     (TRISB |= (1UL << 3))
#define QSPI_IO3_SetHigh()      (LATB |= (1UL << 3))
#define QSPI_IO3_SetLow()       (LATB &= ~(1UL << 3))
#define QSPI_IO3_Get()          ((PORTB >> 3) & 1)

/* QSPI CLK - RB4 */
#define QSPI_CLK_TRIS       TRISBbits.TRISB4
#define QSPI_CLK_LAT        LATBbits.LATB4
#define QSPI_CLK_SetOutput()    (TRISB &= ~(1UL << 4))
#define QSPI_CLK_SetHigh()      (LATB |= (1UL << 4))
#define QSPI_CLK_SetLow()       (LATB &= ~(1UL << 4))

/* QSPI CS - RB5 */
#define QSPI_CS_TRIS        TRISBbits.TRISB5
#define QSPI_CS_LAT         LATBbits.LATB5
#define QSPI_CS_SetOutput()     (TRISB &= ~(1UL << 5))
#define QSPI_CS_Assert()        (LATB &= ~(1UL << 5))   /* Active low */
#define QSPI_CS_Deassert()      (LATB |= (1UL << 5))

/* ============================================================================
 * UART1 Pin Definitions (USB-UART on Explorer 16/32)
 * ============================================================================ */

/* UART1 TX - RC1 (RP49) */
#define UART1_TX_TRIS       TRISCbits.TRISC1
#define UART1_TX_RP         49U

/* UART1 RX - RC0 (RP48) */
#define UART1_RX_TRIS       TRISCbits.TRISC0
#define UART1_RX_RP         48U

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/**
 * @brief Initialize all pin configurations
 */
void PINS_Initialize(void);

/**
 * @brief Initialize PPS (Peripheral Pin Select) mappings
 */
void PINS_PPS_Initialize(void);

#endif /* PINS_H */
