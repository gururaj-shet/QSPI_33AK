/**
 * @file qspi_emulation.h
 * @brief QSPI Emulation using SPI, DMA, CLC and PTG for dsPIC33AK512MPS512
 * @author Microchip Technology Inc.
 * @date 2024
 *
 * This module emulates Quad SPI (QSPI) functionality using:
 * - SPI peripheral for base clock and data serialization
 * - DMA for high-speed data transfer without CPU intervention
 * - CLC (Configurable Logic Cell) for data path multiplexing (4-bit parallel)
 * - PTG (Peripheral Trigger Generator) for precise timing synchronization
 */

#ifndef QSPI_EMULATION_H
#define QSPI_EMULATION_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * Configuration Macros
 * ============================================================================ */

/* QSPI Clock Configuration */
#define QSPI_CLK_FREQ_HZ        20000000UL  /* 20 MHz QSPI clock */
#define FCY                     200000000UL /* 200 MHz instruction clock */

/* Buffer Sizes */
#define QSPI_TX_BUFFER_SIZE     256
#define QSPI_RX_BUFFER_SIZE     256
#define QSPI_DMA_BUFFER_SIZE    256

/* QSPI Pin Definitions (directly controlled GPIO for quad data) */
#define QSPI_IO0_TRIS           TRISBbits.TRISB0    /* Data IO0 (MOSI in standard SPI) */
#define QSPI_IO1_TRIS           TRISBbits.TRISB1    /* Data IO1 (MISO in standard SPI) */
#define QSPI_IO2_TRIS           TRISBbits.TRISB2    /* Data IO2 */
#define QSPI_IO3_TRIS           TRISBbits.TRISB3    /* Data IO3 */
#define QSPI_CLK_TRIS           TRISBbits.TRISB4    /* Clock output */
#define QSPI_CS_TRIS            TRISBbits.TRISB5    /* Chip Select */

#define QSPI_IO0_LAT            LATBbits.LATB0
#define QSPI_IO1_LAT            LATBbits.LATB1
#define QSPI_IO2_LAT            LATBbits.LATB2
#define QSPI_IO3_LAT            LATBbits.LATB3
#define QSPI_CLK_LAT            LATBbits.LATB4
#define QSPI_CS_LAT             LATBbits.LATB5

#define QSPI_IO0_PORT           PORTBbits.RB0
#define QSPI_IO1_PORT           PORTBbits.RB1
#define QSPI_IO2_PORT           PORTBbits.RB2
#define QSPI_IO3_PORT           PORTBbits.RB3

/* QSPI Commands (Standard Flash Commands) */
#define QSPI_CMD_READ           0x03    /* Standard Read */
#define QSPI_CMD_FAST_READ      0x0B    /* Fast Read */
#define QSPI_CMD_QUAD_READ      0x6B    /* Quad Output Fast Read */
#define QSPI_CMD_QUAD_IO_READ   0xEB    /* Quad I/O Fast Read */
#define QSPI_CMD_PAGE_PROGRAM   0x02    /* Page Program */
#define QSPI_CMD_QUAD_PROGRAM   0x32    /* Quad Page Program */
#define QSPI_CMD_WRITE_ENABLE   0x06    /* Write Enable */
#define QSPI_CMD_WRITE_DISABLE  0x04    /* Write Disable */
#define QSPI_CMD_READ_STATUS    0x05    /* Read Status Register */
#define QSPI_CMD_READ_ID        0x9F    /* Read JEDEC ID */
#define QSPI_CMD_SECTOR_ERASE   0x20    /* Sector Erase (4KB) */
#define QSPI_CMD_CHIP_ERASE     0xC7    /* Chip Erase */

/* ============================================================================
 * Type Definitions
 * ============================================================================ */

/* QSPI Transfer Mode */
typedef enum {
    QSPI_MODE_STANDARD = 0,     /* Standard SPI (1-bit data) */
    QSPI_MODE_DUAL = 1,         /* Dual SPI (2-bit data) */
    QSPI_MODE_QUAD = 2          /* Quad SPI (4-bit data) */
} QSPI_Mode_t;

/* QSPI Data Direction */
typedef enum {
    QSPI_DIR_OUTPUT = 0,        /* Data lines as output (write) */
    QSPI_DIR_INPUT = 1          /* Data lines as input (read) */
} QSPI_Direction_t;

/* QSPI Transfer Status */
typedef enum {
    QSPI_STATUS_IDLE = 0,       /* No transfer in progress */
    QSPI_STATUS_BUSY = 1,       /* Transfer in progress */
    QSPI_STATUS_COMPLETE = 2,   /* Transfer completed */
    QSPI_STATUS_ERROR = 3       /* Error occurred */
} QSPI_Status_t;

/* QSPI Configuration Structure */
typedef struct {
    uint32_t clockFrequency;    /* Desired QSPI clock frequency */
    QSPI_Mode_t mode;           /* Transfer mode */
    bool dmaEnabled;            /* Enable DMA transfers */
    bool clcEnabled;            /* Enable CLC for data path */
    bool ptgEnabled;            /* Enable PTG for timing */
} QSPI_Config_t;

/* QSPI Transfer Descriptor */
typedef struct {
    uint8_t *txBuffer;          /* Pointer to transmit buffer */
    uint8_t *rxBuffer;          /* Pointer to receive buffer */
    uint16_t length;            /* Transfer length in bytes */
    QSPI_Mode_t mode;           /* Transfer mode for this transaction */
    QSPI_Direction_t direction; /* Data direction */
    bool useAddress;            /* Include address phase */
    uint32_t address;           /* Address for memory operations */
} QSPI_Transfer_t;

/* QSPI Handle Structure */
typedef struct {
    QSPI_Config_t config;       /* Configuration */
    QSPI_Status_t status;       /* Current status */
    volatile uint16_t txCount;  /* Bytes transmitted */
    volatile uint16_t rxCount;  /* Bytes received */
    QSPI_Transfer_t *currentTransfer; /* Current transfer descriptor */
} QSPI_Handle_t;

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/* Initialization Functions */
void QSPI_Initialize(QSPI_Config_t *config);
void QSPI_SPI_Initialize(uint32_t clockFreq);
void QSPI_DMA_Initialize(void);
void QSPI_CLC_Initialize(void);
void QSPI_PTG_Initialize(void);
void QSPI_GPIO_Initialize(void);

/* Configuration Functions */
void QSPI_SetMode(QSPI_Mode_t mode);
void QSPI_SetDirection(QSPI_Direction_t direction);
void QSPI_SetClockFrequency(uint32_t frequency);

/* Transfer Functions */
QSPI_Status_t QSPI_Transfer(QSPI_Transfer_t *transfer);
QSPI_Status_t QSPI_TransferBlocking(QSPI_Transfer_t *transfer);
QSPI_Status_t QSPI_TransferDMA(QSPI_Transfer_t *transfer);

/* High-Level Flash Operations */
uint32_t QSPI_ReadID(void);
uint8_t QSPI_ReadStatus(void);
void QSPI_WriteEnable(void);
void QSPI_WriteDisable(void);
QSPI_Status_t QSPI_Read(uint32_t address, uint8_t *buffer, uint16_t length);
QSPI_Status_t QSPI_QuadRead(uint32_t address, uint8_t *buffer, uint16_t length);
QSPI_Status_t QSPI_PageProgram(uint32_t address, uint8_t *data, uint16_t length);
QSPI_Status_t QSPI_QuadPageProgram(uint32_t address, uint8_t *data, uint16_t length);
QSPI_Status_t QSPI_SectorErase(uint32_t address);

/* Chip Select Control */
void QSPI_CS_Assert(void);
void QSPI_CS_Deassert(void);

/* Status Functions */
QSPI_Status_t QSPI_GetStatus(void);
bool QSPI_IsBusy(void);
void QSPI_WaitReady(void);

/* Low-Level Functions */
uint8_t QSPI_TransferByte(uint8_t data);
void QSPI_TransferQuadNibble(uint8_t nibble);
uint8_t QSPI_ReceiveQuadNibble(void);

/* Interrupt Handlers */
void QSPI_DMA_TX_InterruptHandler(void);
void QSPI_DMA_RX_InterruptHandler(void);
void QSPI_PTG_InterruptHandler(void);

#endif /* QSPI_EMULATION_H */
