/**
 * QSPI Flash Driver Header File
 *
 * @file      qspi_flash.h
 * @brief     QSPI Flash interface for SST26VF020A
 * @skipline  Device : dsPIC33AK512MPS512
 *
 * This driver implements a bit-bang QSPI interface using:
 * - GPIO pins for data lines (IO0-IO3)
 * - PTG-timed clock generation on RE1
 * - DMA for automated data transfers
 */

#ifndef QSPI_FLASH_H
#define QSPI_FLASH_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/*******************************************************************************
 * SST26VF020A Command Definitions
 ******************************************************************************/

// Configuration Commands
#define QSPI_CMD_NOP            0x00    // No operation
#define QSPI_CMD_RSTEN          0x66    // Reset Enable
#define QSPI_CMD_RST            0x99    // Reset Memory
#define QSPI_CMD_EQIO           0x38    // Enable Quad I/O
#define QSPI_CMD_RSTQIO         0xFF    // Reset Quad I/O

// Read Commands
#define QSPI_CMD_READ           0x03    // Read Memory (up to 40MHz)
#define QSPI_CMD_READ_HS        0x0B    // High-Speed Read (up to 104MHz)
#define QSPI_CMD_SQOR           0x6B    // SPI Quad Output Read
#define QSPI_CMD_SQIOR          0xEB    // SPI Quad I/O Read
#define QSPI_CMD_SDOR           0x3B    // SPI Dual Output Read
#define QSPI_CMD_SDIOR          0xBB    // SPI Dual I/O Read
#define QSPI_CMD_SB             0xC0    // Set Burst Length

// Identification Commands
#define QSPI_CMD_RDID           0x9F    // Read JEDEC-ID (Manufacturer, Type, Capacity)
#define QSPI_CMD_QRDID          0xAF    // Quad Read JEDEC-ID
#define QSPI_CMD_SFDP           0x5A    // Serial Flash Discoverable Parameters

// Write Commands
#define QSPI_CMD_WREN           0x06    // Write Enable
#define QSPI_CMD_WRDI           0x04    // Write Disable
#define QSPI_CMD_SE             0x20    // Sector Erase (4KB)
#define QSPI_CMD_BE             0xD8    // Block Erase (64KB)
#define QSPI_CMD_CE             0xC7    // Chip Erase
#define QSPI_CMD_PP             0x02    // Page Program
#define QSPI_CMD_SQPP           0x32    // SPI Quad Page Program

// Protection Commands
#define QSPI_CMD_RBPR           0x72    // Read Block-Protection Register
#define QSPI_CMD_WBPR           0x42    // Write Block-Protection Register
#define QSPI_CMD_LBPR           0x8D    // Lock Down Block-Protection Register
#define QSPI_CMD_NVWLDR         0xE8    // Non-Volatile Write Lock-Down Register
#define QSPI_CMD_ULBPR          0x98    // Global Block Protection Unlock
#define QSPI_CMD_RSID           0x88    // Read Security ID
#define QSPI_CMD_PSID           0xA5    // Program User Security ID area
#define QSPI_CMD_LSID           0x85    // Lockout Security ID Programming

// Status Register Commands
#define QSPI_CMD_RDSR           0x05    // Read Status Register
#define QSPI_CMD_WRSR           0x01    // Write Status Register
#define QSPI_CMD_RDCR           0x35    // Read Configuration Register

/*******************************************************************************
 * SST26VF020A Timing Parameters (in microseconds)
 ******************************************************************************/

#define QSPI_TIMEOUT_RESET_US       100     // Reset time
#define QSPI_TIMEOUT_PP_MS          3       // Page program time (max)
#define QSPI_TIMEOUT_SE_MS          25      // Sector erase time (max)
#define QSPI_TIMEOUT_BE_MS          25      // Block erase time (max)
#define QSPI_TIMEOUT_CE_MS          50      // Chip erase time (max)

/*******************************************************************************
 * SST26VF020A Device Parameters
 ******************************************************************************/

#define QSPI_PAGE_SIZE              256     // Page size in bytes
#define QSPI_SECTOR_SIZE            4096    // Sector size (4KB)
#define QSPI_BLOCK_SIZE             65536   // Block size (64KB)
#define QSPI_TOTAL_SIZE_016B        2097152 // SST26VF016B: 2MB = 16Mbit
#define QSPI_TOTAL_SIZE_020A        262144  // SST26VF020A: 256KB = 2Mbit
#define QSPI_TOTAL_SIZE             QSPI_TOTAL_SIZE_016B  // Current device

// Manufacturer IDs
#define QSPI_MANUFACTURER_SST       0xBF    // Microchip/SST
#define QSPI_DEVICE_TYPE_26VF       0x26    // 26VF family
#define QSPI_CAPACITY_016B          0x12    // 16Mbit capacity (SST26VF016B)
#define QSPI_CAPACITY_020A          0x41    // 2Mbit capacity (SST26VF020A)

/*******************************************************************************
 * Status Register Bits
 ******************************************************************************/

#define QSPI_SR_BUSY                0x01    // Write in progress
#define QSPI_SR_WEL                 0x02    // Write enable latch
#define QSPI_SR_WSE                 0x04    // Write suspend-erase status
#define QSPI_SR_WSP                 0x08    // Write suspend-program status
#define QSPI_SR_WPLD                0x10    // Write protection lock-down
#define QSPI_SR_SEC                 0x20    // Security ID status
#define QSPI_SR_RES                 0x40    // Reserved
#define QSPI_SR_BUSY2               0x80    // Busy status (mirror)

/*******************************************************************************
 * QSPI Result Codes
 ******************************************************************************/

typedef enum {
    QSPI_OK = 0,
    QSPI_ERROR_TIMEOUT,
    QSPI_ERROR_INVALID_PARAM,
    QSPI_ERROR_DEVICE_NOT_FOUND,
    QSPI_ERROR_WRITE_PROTECTED,
    QSPI_ERROR_BUSY
} QSPI_RESULT;

/*******************************************************************************
 * JEDEC ID Structure
 ******************************************************************************/

typedef struct {
    uint8_t manufacturer;
    uint8_t deviceType;
    uint8_t capacity;
} QSPI_JEDEC_ID;

/*******************************************************************************
 * Function Prototypes
 ******************************************************************************/

/**
 * @brief Initialize QSPI flash interface
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_Initialize(void);

/**
 * @brief Reset QSPI flash device
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_Reset(void);

/**
 * @brief Read JEDEC ID from flash
 * @param id Pointer to JEDEC_ID structure to fill
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_ReadJEDECID(QSPI_JEDEC_ID *id);

/**
 * @brief Read status register
 * @return Status register value
 */
uint8_t QSPI_ReadStatusRegister(void);

/**
 * @brief Check if device is busy
 * @return true if busy, false if ready
 */
bool QSPI_IsBusy(void);

/**
 * @brief Wait for device to become ready
 * @param timeoutMs Maximum wait time in milliseconds
 * @return QSPI_OK if ready, QSPI_ERROR_TIMEOUT if timeout
 */
QSPI_RESULT QSPI_WaitReady(uint16_t timeoutMs);

/**
 * @brief Read data from flash using standard SPI read
 * @param address 24-bit flash address
 * @param data Pointer to buffer for read data
 * @param length Number of bytes to read
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_Read(uint32_t address, uint8_t *data, uint16_t length);

/**
 * @brief Read data from flash using Quad Output mode
 * @param address 24-bit flash address
 * @param data Pointer to buffer for read data
 * @param length Number of bytes to read
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_QuadRead(uint32_t address, uint8_t *data, uint16_t length);

/**
 * @brief Enable Quad I/O mode
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_EnableQuadIO(void);

/**
 * @brief Reset to standard SPI mode
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_ResetQuadIO(void);

/**
 * @brief Write enable command
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_WriteEnable(void);

/**
 * @brief Global block protection unlock
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_UnlockGlobalBlockProtection(void);

/**
 * @brief Erase a 4KB sector
 * @param address Address within the sector to erase
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_SectorErase(uint32_t address);

/**
 * @brief Program a page (up to 256 bytes)
 * @param address 24-bit flash address (must be page-aligned)
 * @param data Pointer to data to program
 * @param length Number of bytes to program (max 256)
 * @return QSPI_OK on success
 */
QSPI_RESULT QSPI_PageProgram(uint32_t address, const uint8_t *data, uint16_t length);

/*******************************************************************************
 * Low-Level SPI Bit-Bang Functions
 ******************************************************************************/

/**
 * @brief Send a single byte over SPI (MSB first)
 * @param data Byte to send
 */
void QSPI_SendByte(uint8_t data);

/**
 * @brief Receive a single byte over SPI
 * @return Received byte
 */
uint8_t QSPI_ReceiveByte(void);

/**
 * @brief Send a byte using quad mode (IO0-IO3)
 * @param data Byte to send
 */
void QSPI_SendByteQuad(uint8_t data);

/**
 * @brief Receive a byte using quad mode (IO0-IO3)
 * @return Received byte
 */
uint8_t QSPI_ReceiveByteQuad(void);

#endif /* QSPI_FLASH_H */
