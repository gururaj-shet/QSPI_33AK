/**
 * UART1 Generated Driver Header File
 *
 * @file      uart1.h
 * @brief     UART1 for debug output at 115200 baud
 * @skipline  Device : dsPIC33AK512MPS512
 */

#ifndef UART1_H
#define UART1_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize UART1 at 115200 baud
 */
void UART1_Initialize(void);

/**
 * @brief Write a single byte
 * @param data Byte to transmit
 */
void UART1_Write(uint8_t data);

/**
 * @brief Write a string
 * @param str Null-terminated string
 */
void UART1_WriteString(const char *str);

/**
 * @brief Write hex byte
 * @param data Byte to print as hex
 */
void UART1_WriteHex8(uint8_t data);

/**
 * @brief Write hex word
 * @param data Word to print as hex
 */
void UART1_WriteHex16(uint16_t data);

/**
 * @brief Write hex dword
 * @param data DWord to print as hex
 */
void UART1_WriteHex32(uint32_t data);

/**
 * @brief Check if TX buffer is ready
 * @return true if ready to transmit
 */
bool UART1_IsTxReady(void);

/**
 * @brief Check if RX data available
 * @return true if data available
 */
bool UART1_IsRxReady(void);

/**
 * @brief Read a single byte (blocking)
 * @return Received byte
 */
uint8_t UART1_Read(void);

#endif /* UART1_H */
