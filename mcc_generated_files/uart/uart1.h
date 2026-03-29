/**
 * @file uart1.h
 * @brief UART1 Driver for dsPIC33AK512MPS512
 *
 * Provides debug output via UART1 connected to USB-UART bridge
 * on Explorer 16/32 development board.
 */

#ifndef UART1_H
#define UART1_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* ============================================================================
 * UART Configuration
 * ============================================================================ */

#define UART1_BAUD_RATE         115200UL
#define UART1_TX_BUFFER_SIZE    256
#define UART1_RX_BUFFER_SIZE    64

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/**
 * @brief Initialize UART1 module
 */
void UART1_Initialize(void);

/**
 * @brief Deinitialize UART1 module
 */
void UART1_Deinitialize(void);

/**
 * @brief Check if transmit buffer is empty
 * @return true if empty
 */
bool UART1_IsTxReady(void);

/**
 * @brief Check if receive data is available
 * @return true if data available
 */
bool UART1_IsRxReady(void);

/**
 * @brief Check if transmit is complete
 * @return true if complete
 */
bool UART1_IsTxDone(void);

/**
 * @brief Write a single byte
 * @param data Byte to transmit
 */
void UART1_Write(uint8_t data);

/**
 * @brief Read a single byte
 * @return Received byte
 */
uint8_t UART1_Read(void);

/**
 * @brief Write a string
 * @param str Null-terminated string
 */
void UART1_WriteString(const char *str);

/**
 * @brief Write a buffer of bytes
 * @param buffer Pointer to data
 * @param length Number of bytes to write
 */
void UART1_WriteBuffer(const uint8_t *buffer, size_t length);

/**
 * @brief Print formatted output (simple printf substitute)
 * @param format Format string
 */
void UART1_Printf(const char *format, ...);

/**
 * @brief Print a hex value
 * @param value Value to print
 * @param digits Number of hex digits (2, 4, or 8)
 */
void UART1_PrintHex(uint32_t value, uint8_t digits);

/**
 * @brief Print an unsigned integer
 * @param value Value to print
 */
void UART1_PrintUInt(uint32_t value);

/**
 * @brief Print a signed integer
 * @param value Value to print
 */
void UART1_PrintInt(int32_t value);

/**
 * @brief Print a newline
 */
void UART1_PrintNewLine(void);

/**
 * @brief Hex dump of data
 * @param addr Starting address to display
 * @param data Pointer to data
 * @param length Number of bytes
 */
void UART1_HexDump(uint32_t addr, const uint8_t *data, size_t length);

#endif /* UART1_H */
