/**
 * @file system_config.h
 * @brief System Configuration for dsPIC33AK512MPS512 GP DIM on Explorer 16/32
 *
 * Board: EV74H48A (dsPIC33AK512MPS512 GP DIM)
 * Base Board: EV80L65A (Explorer 16/32 Development Board)
 */

#ifndef SYSTEM_CONFIG_H
#define SYSTEM_CONFIG_H

#include <xc.h>

/* ============================================================================
 * Board Selection
 * ============================================================================ */

#define BOARD_EXPLORER_16_32    1       /* Explorer 16/32 with GP DIM */

/* ============================================================================
 * Oscillator Configuration
 * ============================================================================ */

/* Target instruction cycle frequency (Fcy) */
#define FCY                     200000000UL     /* 200 MHz */

/* Primary Oscillator Frequency - Explorer 16/32 has 8 MHz crystal */
#define FOSC                    8000000UL       /* 8 MHz external crystal */

/* PLL Configuration for 200 MHz operation
 * Fvco = Fin * (PLLFBDIV + 1) / (PLLPRE + 1)
 * Fpllo = Fvco / (PLLPOST + 1)
 * Fcy = Fpllo / 2
 */
#define PLL_PRE_DIV             1               /* PLLPRE = 1 (divide by 2) */
#define PLL_FB_DIV              99              /* PLLFBDIV = 99 (multiply by 100) */
#define PLL_POST_DIV            1               /* PLLPOST = 1 (divide by 2) */

/* ============================================================================
 * Explorer 16/32 Board Pin Mapping
 * ============================================================================ */

#if BOARD_EXPLORER_16_32

/* ----------------- LEDs (accent D3-D10 accent accent on Explorer 16/32) ----------------- */
/* LEDs are accent on PORTA for Explorer 16/32 */
#define LED_D3_TRIS             TRISAbits.TRISA0
#define LED_D3_LAT              LATAbits.LATA0
#define LED_D4_TRIS             TRISAbits.TRISA1
#define LED_D4_LAT              LATAbits.LATA1
#define LED_D5_TRIS             TRISAbits.TRISA2
#define LED_D5_LAT              LATAbits.LATA2
#define LED_D6_TRIS             TRISAbits.TRISA3
#define LED_D6_LAT              LATAbits.LATA3
#define LED_D7_TRIS             TRISAbits.TRISA4
#define LED_D7_LAT              LATAbits.LATA4
#define LED_D8_TRIS             TRISAbits.TRISA5
#define LED_D8_LAT              LATAbits.LATA5
#define LED_D9_TRIS             TRISAbits.TRISA6
#define LED_D9_LAT              LATAbits.LATA6
#define LED_D10_TRIS            TRISAbits.TRISA7
#define LED_D10_LAT             LATAbits.LATA7

/* LED convenience macros */
#define LED_STATUS_TRIS         LED_D3_TRIS
#define LED_STATUS_LAT          LED_D3_LAT
#define LED_ERROR_TRIS          LED_D4_TRIS
#define LED_ERROR_LAT           LED_D4_LAT
#define LED_ACTIVITY_TRIS       LED_D5_TRIS
#define LED_ACTIVITY_LAT        LED_D5_LAT

/* ----------------- Switches (S3-S6 on Explorer 16/32) ----------------- */
#define SW_S3_TRIS              TRISDbits.TRISD6
#define SW_S3_PORT              PORTDbits.RD6
#define SW_S4_TRIS              TRISDbits.TRISD7
#define SW_S4_PORT              PORTDbits.RD7
#define SW_S5_TRIS              TRISDbits.TRISD13
#define SW_S5_PORT              PORTDbits.RD13
#define SW_S6_TRIS              TRISAbits.TRISA7
#define SW_S6_PORT              PORTAbits.RA7

/* ----------------- UART1 (USB-UART Bridge via MCP2221) ----------------- */
/* On Explorer 16/32, UART routes to USB connector J11 */
#define UART1_TX_TRIS           TRISCbits.TRISC1
#define UART1_TX_RP             49              /* RP49 = RC1 */
#define UART1_RX_TRIS           TRISCbits.TRISC0
#define UART1_RX_RP             48              /* RP48 = RC0 */

/* ----------------- QSPI Emulation Pins ----------------- */
/* Using PICtail Plus connector pins for external flash connection */
/* connector accent accent accent accent accent accent accent accent accent
 * accent accent PICtail Plus Site 1 (accent J5):
 * Pin 1:  RB0 (IO0/MOSI)
 * Pin 2:  RB1 (IO1/MISO)
 * Pin 3:  RB2 (IO2)
 * Pin 4:  RB3 (IO3)
 * Pin 5:  RB4 (SCK)
 * Pin 6:  RB5 (CS)
 */
#define QSPI_IO0_PIN            0               /* RB0 - RP32 */
#define QSPI_IO1_PIN            1               /* RB1 - RP33 */
#define QSPI_IO2_PIN            2               /* RB2 - RP34 */
#define QSPI_IO3_PIN            3               /* RB3 - RP35 */
#define QSPI_CLK_PIN            4               /* RB4 - RP36 */
#define QSPI_CS_PIN             5               /* RB5 - (GPIO) */

/* RP numbers for PPS mapping */
#define QSPI_IO0_RP             32              /* RP32 = RB0 */
#define QSPI_IO1_RP             33              /* RP33 = RB1 */
#define QSPI_IO2_RP             34              /* RP34 = RB2 */
#define QSPI_IO3_RP             35              /* RP35 = RB3 */
#define QSPI_CLK_RP             36              /* RP36 = RB4 */

#endif /* BOARD_EXPLORER_16_32 */

/* ============================================================================
 * SPI Pin Mapping
 * ============================================================================ */

/* SPI1 Pin Mapping */
#define SPI1_SCK_RP             QSPI_CLK_RP     /* SCK1 on RB4 */
#define SPI1_SDO_RP             QSPI_IO0_RP     /* SDO1 on RB0 */
#define SPI1_SDI_RP             QSPI_IO1_RP     /* SDI1 on RB1 */

/* CLC Output Pin Mapping */
#define CLC1_OUT_RP             QSPI_IO0_RP     /* CLC1OUT on RB0 */
#define CLC2_OUT_RP             QSPI_IO1_RP     /* CLC2OUT on RB1 */
#define CLC3_OUT_RP             QSPI_IO2_RP     /* CLC3OUT on RB2 */
#define CLC4_OUT_RP             QSPI_IO3_RP     /* CLC4OUT on RB3 */

/* ============================================================================
 * DMA Configuration
 * ============================================================================ */

/* DMA Channel Assignments */
#define DMA_CHANNEL_SPI_TX      0               /* DMA Channel 0 for SPI TX */
#define DMA_CHANNEL_SPI_RX      1               /* DMA Channel 1 for SPI RX */
#define DMA_CHANNEL_CLC         2               /* DMA Channel 2 for CLC data */

/* DMA Buffer Alignment */
#define DMA_BUFFER_ALIGN        __attribute__((aligned(4)))

/* ============================================================================
 * PTG Configuration
 * ============================================================================ */

/* PTG Step Timing (in PTG clock cycles) */
#define PTG_STEP_DELAY          10              /* Delay between steps */
#define PTG_CLK_DIV             4               /* PTG clock divider */

/* ============================================================================
 * Timer Configuration
 * ============================================================================ */

/* Timer1 for system tick */
#define TIMER1_PRESCALE         64
#define TIMER1_PERIOD           (FCY / TIMER1_PRESCALE / 1000)  /* 1ms tick */

/* ============================================================================
 * Debug Configuration
 * ============================================================================ */

/* Debug UART (if available) */
#define DEBUG_UART_BAUD         115200
#define DEBUG_ENABLED           1

/* LED Indicators (optional) */
#define LED_STATUS_TRIS         TRISAbits.TRISA0
#define LED_STATUS_LAT          LATAbits.LATA0
#define LED_ERROR_TRIS          TRISAbits.TRISA1
#define LED_ERROR_LAT           LATAbits.LATA1

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

void SYSTEM_Initialize(void);
void CLOCK_Initialize(void);
void PPS_Initialize(void);
void INTERRUPT_Initialize(void);

#endif /* SYSTEM_CONFIG_H */
