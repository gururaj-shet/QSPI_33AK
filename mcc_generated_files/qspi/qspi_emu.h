/**
 * @file qspi_emu.h
 * @brief QSPI Emulation Driver for dsPIC33AK512MPS512
 *
 * Emulates QSPI (Quad SPI) interface using GPIO bit-banging
 * Supports Standard SPI, Dual SPI, and Quad SPI modes
 */

#ifndef QSPI_EMU_H
#define QSPI_EMU_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ============================================================================
 * QSPI Configuration
 * ============================================================================ */

/* QSPI Clock frequency (Hz) - limited by GPIO toggle speed */
#define QSPI_CLOCK_FREQ         1000000UL   /* 1 MHz default */
#define QSPI_MAX_CLOCK_FREQ     10000000UL  /* 10 MHz max for bit-bang */

/* Buffer sizes */
#define QSPI_TX_BUFFER_SIZE     256
#define QSPI_RX_BUFFER_SIZE     256

/* ============================================================================
 * QSPI Data Types
 * ============================================================================ */

/**
 * @brief QSPI Transfer Mode
 */
typedef enum {
    QSPI_MODE_STANDARD = 0,     /**< Standard SPI (1-bit) */
    QSPI_MODE_DUAL     = 1,     /**< Dual SPI (2-bit) */
    QSPI_MODE_QUAD     = 2      /**< Quad SPI (4-bit) */
} QSPI_Mode_t;

/**
 * @brief QSPI Transfer Direction
 */
typedef enum {
    QSPI_DIR_WRITE = 0,         /**< Write (MCU to Flash) */
    QSPI_DIR_READ  = 1          /**< Read (Flash to MCU) */
} QSPI_Direction_t;

/**
 * @brief QSPI Clock Phase
 */
typedef enum {
    QSPI_CPHA_0 = 0,            /**< Data sampled on first edge */
    QSPI_CPHA_1 = 1             /**< Data sampled on second edge */
} QSPI_ClockPhase_t;

/**
 * @brief QSPI Clock Polarity
 */
typedef enum {
    QSPI_CPOL_0 = 0,            /**< Clock idle low */
    QSPI_CPOL_1 = 1             /**< Clock idle high */
} QSPI_ClockPolarity_t;

/**
 * @brief QSPI Configuration Structure
 */
typedef struct {
    QSPI_Mode_t         mode;           /**< Transfer mode */
    QSPI_ClockPhase_t   clockPhase;     /**< Clock phase */
    QSPI_ClockPolarity_t clockPolarity; /**< Clock polarity */
    uint32_t            clockFreq;      /**< Clock frequency in Hz */
} QSPI_Config_t;

/**
 * @brief QSPI Transfer Statistics
 */
typedef struct {
    uint32_t    bytesTransferred;       /**< Total bytes transferred */
    uint32_t    commandCount;           /**< Number of commands issued */
    uint32_t    errorCount;             /**< Number of errors */
    uint32_t    lastTransferTime;       /**< Last transfer time in us */
} QSPI_Stats_t;

/* ============================================================================
 * Common Flash Commands
 * ============================================================================ */

/* Standard SPI Flash Commands */
#define QSPI_CMD_READ_ID            0x9FU   /* Read JEDEC ID */
#define QSPI_CMD_READ_STATUS        0x05U   /* Read Status Register */
#define QSPI_CMD_WRITE_ENABLE       0x06U   /* Write Enable */
#define QSPI_CMD_WRITE_DISABLE      0x04U   /* Write Disable */
#define QSPI_CMD_READ_DATA          0x03U   /* Read Data */
#define QSPI_CMD_FAST_READ          0x0BU   /* Fast Read */
#define QSPI_CMD_PAGE_PROGRAM       0x02U   /* Page Program */
#define QSPI_CMD_SECTOR_ERASE       0x20U   /* Sector Erase (4KB) */
#define QSPI_CMD_BLOCK_ERASE_32K    0x52U   /* Block Erase (32KB) */
#define QSPI_CMD_BLOCK_ERASE_64K    0xD8U   /* Block Erase (64KB) */
#define QSPI_CMD_CHIP_ERASE         0xC7U   /* Chip Erase */

/* Dual/Quad SPI Commands */
#define QSPI_CMD_FAST_READ_DUAL_OUT 0x3BU   /* Fast Read Dual Output */
#define QSPI_CMD_FAST_READ_QUAD_OUT 0x6BU   /* Fast Read Quad Output */
#define QSPI_CMD_FAST_READ_DUAL_IO  0xBBU   /* Fast Read Dual I/O */
#define QSPI_CMD_FAST_READ_QUAD_IO  0xEBU   /* Fast Read Quad I/O */
#define QSPI_CMD_PAGE_PROG_QUAD     0x32U   /* Quad Page Program */

/* Status Register Bits */
#define QSPI_STATUS_WIP             0x01U   /* Write In Progress */
#define QSPI_STATUS_WEL             0x02U   /* Write Enable Latch */

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/**
 * @brief Initialize QSPI emulation module
 */
void QSPI_Initialize(void);

/**
 * @brief Deinitialize QSPI emulation module
 */
void QSPI_Deinitialize(void);

/**
 * @brief Configure QSPI parameters
 * @param config Pointer to configuration structure
 */
void QSPI_Configure(const QSPI_Config_t *config);

/**
 * @brief Set QSPI transfer mode
 * @param mode Transfer mode (Standard, Dual, or Quad)
 */
void QSPI_SetMode(QSPI_Mode_t mode);

/**
 * @brief Get current QSPI transfer mode
 * @return Current transfer mode
 */
QSPI_Mode_t QSPI_GetMode(void);

/**
 * @brief Assert chip select (active low)
 */
void QSPI_ChipSelect_Assert(void);

/**
 * @brief Deassert chip select
 */
void QSPI_ChipSelect_Deassert(void);

/**
 * @brief Transfer single byte in standard SPI mode
 * @param txData Byte to transmit
 * @return Received byte
 */
uint8_t QSPI_TransferByte(uint8_t txData);

/**
 * @brief Write multiple bytes
 * @param data Pointer to data buffer
 * @param length Number of bytes to write
 */
void QSPI_WriteBytes(const uint8_t *data, size_t length);

/**
 * @brief Read multiple bytes
 * @param data Pointer to receive buffer
 * @param length Number of bytes to read
 */
void QSPI_ReadBytes(uint8_t *data, size_t length);

/**
 * @brief Transfer in Quad mode
 * @param txData Data to transmit (if writing)
 * @param direction Transfer direction
 * @return Received data (if reading)
 */
uint8_t QSPI_TransferQuad(uint8_t txData, QSPI_Direction_t direction);

/**
 * @brief Write bytes in Quad mode
 * @param data Pointer to data buffer
 * @param length Number of bytes to write
 */
void QSPI_WriteBytesQuad(const uint8_t *data, size_t length);

/**
 * @brief Read bytes in Quad mode
 * @param data Pointer to receive buffer
 * @param length Number of bytes to read
 */
void QSPI_ReadBytesQuad(uint8_t *data, size_t length);

/**
 * @brief Send command byte (always in standard mode)
 * @param command Command byte
 */
void QSPI_SendCommand(uint8_t command);

/**
 * @brief Send 24-bit address
 * @param address 24-bit address
 * @param mode Address mode (Standard, Dual, or Quad)
 */
void QSPI_SendAddress(uint32_t address, QSPI_Mode_t mode);

/**
 * @brief Send dummy cycles
 * @param cycles Number of dummy cycles
 */
void QSPI_SendDummyCycles(uint8_t cycles);

/* ============================================================================
 * Flash Operations
 * ============================================================================ */

/**
 * @brief Read JEDEC ID from flash
 * @param manufacturerId Pointer to store manufacturer ID
 * @param deviceId Pointer to store device ID (2 bytes)
 * @return true if successful
 */
bool QSPI_ReadJEDECID(uint8_t *manufacturerId, uint16_t *deviceId);

/**
 * @brief Read status register
 * @return Status register value
 */
uint8_t QSPI_ReadStatus(void);

/**
 * @brief Check if write is in progress
 * @return true if busy
 */
bool QSPI_IsBusy(void);

/**
 * @brief Wait for write to complete
 * @param timeoutMs Timeout in milliseconds
 * @return true if completed, false if timeout
 */
bool QSPI_WaitReady(uint32_t timeoutMs);

/**
 * @brief Enable write operations
 */
void QSPI_WriteEnable(void);

/**
 * @brief Disable write operations
 */
void QSPI_WriteDisable(void);

/**
 * @brief Read data from flash (standard mode)
 * @param address Start address
 * @param data Pointer to receive buffer
 * @param length Number of bytes to read
 * @return true if successful
 */
bool QSPI_Read(uint32_t address, uint8_t *data, size_t length);

/**
 * @brief Fast read from flash (with dummy cycles)
 * @param address Start address
 * @param data Pointer to receive buffer
 * @param length Number of bytes to read
 * @return true if successful
 */
bool QSPI_FastRead(uint32_t address, uint8_t *data, size_t length);

/**
 * @brief Read data in Quad mode
 * @param address Start address
 * @param data Pointer to receive buffer
 * @param length Number of bytes to read
 * @return true if successful
 */
bool QSPI_QuadRead(uint32_t address, uint8_t *data, size_t length);

/**
 * @brief Write page to flash (max 256 bytes)
 * @param address Start address (page aligned)
 * @param data Pointer to data buffer
 * @param length Number of bytes to write (max 256)
 * @return true if successful
 */
bool QSPI_PageProgram(uint32_t address, const uint8_t *data, size_t length);

/**
 * @brief Erase sector (4KB)
 * @param address Address within sector to erase
 * @return true if erase started
 */
bool QSPI_SectorErase(uint32_t address);

/**
 * @brief Erase entire chip
 * @return true if erase started
 */
bool QSPI_ChipErase(void);

/* ============================================================================
 * Statistics and Debug
 * ============================================================================ */

/**
 * @brief Get transfer statistics
 * @param stats Pointer to statistics structure
 */
void QSPI_GetStats(QSPI_Stats_t *stats);

/**
 * @brief Reset transfer statistics
 */
void QSPI_ResetStats(void);

/**
 * @brief Print QSPI debug information
 */
void QSPI_PrintDebugInfo(void);

/**
 * @brief Run self-test (loopback)
 * @return true if test passed
 */
bool QSPI_SelfTest(void);

#endif /* QSPI_EMU_H */
