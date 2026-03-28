/**
 * SPI Logic Capture Header
 *
 * @file      spi_capture.h
 * @brief     Captures SPI pin states for software logic analyzer
 */

#ifndef SPI_CAPTURE_H
#define SPI_CAPTURE_H

#include <stdint.h>
#include <stdbool.h>

// Maximum samples to capture
#define SPI_CAPTURE_MAX_SAMPLES     512

// Sample structure - each sample captures all 4 pins
typedef struct {
    uint8_t cs   : 1;   // Chip Select
    uint8_t sck  : 1;   // Clock
    uint8_t mosi : 1;   // Master Out
    uint8_t miso : 1;   // Master In
    uint8_t reserved : 4;
} SPI_SAMPLE;

/**
 * @brief Initialize capture buffer
 */
void SPI_Capture_Init(void);

/**
 * @brief Start capturing SPI signals
 */
void SPI_Capture_Start(void);

/**
 * @brief Stop capturing
 */
void SPI_Capture_Stop(void);

/**
 * @brief Sample current pin states (call this rapidly during SPI transaction)
 */
void SPI_Capture_Sample(void);

/**
 * @brief Send captured data over UART in format for Python GUI
 */
void SPI_Capture_SendToUART(void);

/**
 * @brief Perform a captured SPI read (samples pins during the read)
 * @param address Flash address to read
 * @param data Buffer to store read data
 * @param length Number of bytes to read
 */
void SPI_Capture_Read(uint32_t address, uint8_t *data, uint16_t length);

#endif /* SPI_CAPTURE_H */
