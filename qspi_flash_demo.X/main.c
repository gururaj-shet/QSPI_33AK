/**
 * QSPI Flash Demo Main Application
 *
 * @file      main.c
 * @brief     Demonstrates SPI flash read on dsPIC33AK512MPS512
 * @skipline  Device : dsPIC33AK512MPS512
 *
 * This demo:
 * 1. Initializes the SPI flash interface using GPIO bit-bang
 * 2. Reads and displays the JEDEC ID to verify flash presence
 * 3. Demonstrates standard SPI read from flash
 * 4. Outputs all results via UART at 115200 baud
 *
 * Hardware:
 * - dsPIC33 Curiosity Platform Development Board
 * - dsPIC33AK512MPS512 General Purpose DIM
 * - SST26VF016B 16Mbit SPI Flash on Curiosity Platform
 *
 * SPI Pin Connections:
 * - SCK  : RE1 (RP66)
 * - CS   : RD15 (RP64)
 * - MOSI : RA12 (RP13)
 * - MISO : RA13 (RP14)
 */

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/system/pins.h"
#include "mcc_generated_files/uart/uart1.h"
#include "mcc_generated_files/timer/tmr1.h"
#include "mcc_generated_files/qspi_driver/qspi_flash.h"
#include "mcc_generated_files/qspi_driver/spi_capture.h"

/*******************************************************************************
 * Application Configuration
 ******************************************************************************/

#define DEMO_READ_ADDRESS       0x000000    // Start address for read demo
#define DEMO_READ_LENGTH        64          // Number of bytes to read

/*******************************************************************************
 * Private Variables
 ******************************************************************************/

static uint8_t readBuffer[DEMO_READ_LENGTH];

/*******************************************************************************
 * Private Function Prototypes
 ******************************************************************************/

static void PrintBanner(void);
static void PrintJEDECID(QSPI_JEDEC_ID *id);
static void PrintHexDump(uint32_t address, uint8_t *data, uint16_t length);
static void DemoStandardRead(void);
static void PrintPeriodicRead(void);
static void ScopeTestMode(void);
static void HandleCaptureCommand(void);
static void CheckUARTCommands(void);

/*******************************************************************************
 * Main Application
 ******************************************************************************/

int main(void)
{
    QSPI_JEDEC_ID jedecId;
    QSPI_RESULT result;

    // Initialize all system peripherals
    SYSTEM_Initialize();

    // Small delay for UART to stabilize
    DelayMs(100);

    // Print welcome banner
    PrintBanner();

    // Initialize QSPI flash interface
    UART1_WriteString("Initializing SPI Flash...\r\n");
    result = QSPI_Initialize();

    if (result != QSPI_OK)
    {
        UART1_WriteString("ERROR: SPI initialization failed!\r\n");
        while (1);
    }

    UART1_WriteString("SPI Flash initialized successfully.\r\n\r\n");

    // Read and display JEDEC ID
    UART1_WriteString("Reading JEDEC ID...\r\n");
    result = QSPI_ReadJEDECID(&jedecId);

    if (result != QSPI_OK)
    {
        UART1_WriteString("ERROR: Failed to read JEDEC ID!\r\n");
        while (1);
    }

    PrintJEDECID(&jedecId);

    // Verify it's a known SST26VF device
    if (jedecId.manufacturer == QSPI_MANUFACTURER_SST &&
        jedecId.deviceType == QSPI_DEVICE_TYPE_26VF)
    {
        if (jedecId.capacity == QSPI_CAPACITY_016B)
        {
            UART1_WriteString("Device identified: SST26VF016B (16Mbit SPI Flash)\r\n\r\n");
        }
        else if (jedecId.capacity == QSPI_CAPACITY_020A)
        {
            UART1_WriteString("Device identified: SST26VF020A (2Mbit SPI Flash)\r\n\r\n");
        }
        else
        {
            UART1_WriteString("Device identified: SST26VF family (unknown capacity)\r\n\r\n");
        }
    }
    else
    {
        UART1_WriteString("WARNING: Unknown device!\r\n\r\n");
    }

    // Demonstrate standard SPI read
    DemoStandardRead();

    // Run oscilloscope test mode (continuous reads for probing)
    ScopeTestMode();

    // Main loop - periodically read flash
    UART1_WriteString("\r\n=== Demo Complete ===\r\n");
    UART1_WriteString("Entering main loop (reading flash every 2 seconds)\r\n");
    UART1_WriteString("Press 'c' to trigger SPI capture for logic analyzer\r\n");
    UART1_WriteString("Press 'r' to read flash immediately\r\n\r\n");

    while (1)
    {
        // Check for UART commands
        CheckUARTCommands();

        // Wait 2 seconds (check for commands during wait)
        for (uint16_t i = 0; i < 200; i++)
        {
            DelayMs(10);
            CheckUARTCommands();
        }

        // Print periodic read from multiple addresses
        PrintPeriodicRead();
    }

    return 0;
}

/*******************************************************************************
 * Private Functions
 ******************************************************************************/

static void PrintBanner(void)
{
    UART1_WriteString("\r\n");
    UART1_WriteString("================================================\r\n");
    UART1_WriteString("  SPI Flash Demo - dsPIC33AK512MPS512\r\n");
    UART1_WriteString("  Curiosity Platform Development Board\r\n");
    UART1_WriteString("================================================\r\n");
    UART1_WriteString("\r\n");
    UART1_WriteString("SPI Interface (GPIO bit-bang):\r\n");
    UART1_WriteString("  - SCK: RE1, CS: RD15\r\n");
    UART1_WriteString("  - MOSI: RA12, MISO: RA13\r\n");
    UART1_WriteString("\r\n");
}

static void PrintJEDECID(QSPI_JEDEC_ID *id)
{
    UART1_WriteString("JEDEC ID: ");
    UART1_WriteHex8(id->manufacturer);
    UART1_Write(' ');
    UART1_WriteHex8(id->deviceType);
    UART1_Write(' ');
    UART1_WriteHex8(id->capacity);
    UART1_WriteString("\r\n");

    UART1_WriteString("  Manufacturer: 0x");
    UART1_WriteHex8(id->manufacturer);
    if (id->manufacturer == QSPI_MANUFACTURER_SST)
    {
        UART1_WriteString(" (Microchip/SST)");
    }
    UART1_WriteString("\r\n");

    UART1_WriteString("  Device Type:  0x");
    UART1_WriteHex8(id->deviceType);
    UART1_WriteString("\r\n");

    UART1_WriteString("  Capacity:     0x");
    UART1_WriteHex8(id->capacity);
    UART1_WriteString("\r\n");
}

static void PrintHexDump(uint32_t address, uint8_t *data, uint16_t length)
{
    uint16_t i;
    uint16_t lineOffset;

    for (lineOffset = 0; lineOffset < length; lineOffset += 16)
    {
        // Print address
        UART1_WriteHex32(address + lineOffset);
        UART1_WriteString(": ");

        // Print hex values
        for (i = 0; i < 16 && (lineOffset + i) < length; i++)
        {
            UART1_WriteHex8(data[lineOffset + i]);
            UART1_Write(' ');
        }

        // Pad if less than 16 bytes
        for (; i < 16; i++)
        {
            UART1_WriteString("   ");
        }

        // Print ASCII representation
        UART1_WriteString(" |");
        for (i = 0; i < 16 && (lineOffset + i) < length; i++)
        {
            uint8_t c = data[lineOffset + i];
            if (c >= 0x20 && c < 0x7F)
            {
                UART1_Write(c);
            }
            else
            {
                UART1_Write('.');
            }
        }
        UART1_WriteString("|\r\n");
    }
}

static void DemoStandardRead(void)
{
    QSPI_RESULT result;

    UART1_WriteString("=== Standard SPI Read Demo ===\r\n");
    UART1_WriteString("Reading ");
    UART1_WriteHex16(DEMO_READ_LENGTH);
    UART1_WriteString(" bytes from address 0x");
    UART1_WriteHex32(DEMO_READ_ADDRESS);
    UART1_WriteString("...\r\n\r\n");

    // Clear buffer
    memset(readBuffer, 0, sizeof(readBuffer));

    // Read data using standard SPI
    result = QSPI_Read(DEMO_READ_ADDRESS, readBuffer, DEMO_READ_LENGTH);

    if (result != QSPI_OK)
    {
        UART1_WriteString("ERROR: Read failed!\r\n");
        return;
    }

    // Display hex dump
    PrintHexDump(DEMO_READ_ADDRESS, readBuffer, DEMO_READ_LENGTH);
    UART1_WriteString("\r\n");
}

static void PrintPeriodicRead(void)
{
    QSPI_RESULT result;
    uint8_t lineBuffer[16];
    uint32_t addresses[4] = {0x00, 0x10, 0x20, 0x30};
    uint8_t addrIdx;

    UART1_WriteString("--- Periodic Read ---\r\n");

    for (addrIdx = 0; addrIdx < 4; addrIdx++)
    {
        result = QSPI_Read(addresses[addrIdx], lineBuffer, 16);
        if (result == QSPI_OK)
        {
            // Print address
            UART1_WriteHex32(addresses[addrIdx]);
            UART1_WriteString(": ");

            // Print hex values
            for (uint8_t i = 0; i < 16; i++)
            {
                UART1_WriteHex8(lineBuffer[i]);
                UART1_Write(' ');
            }
            UART1_WriteString("\r\n");
        }
        else
        {
            UART1_WriteString("Read error at 0x");
            UART1_WriteHex32(addresses[addrIdx]);
            UART1_WriteString("\r\n");
        }
    }
    UART1_WriteString("\r\n");
}

static void ScopeTestMode(void)
{
    uint8_t dummyBuffer[16];
    uint16_t count;

    UART1_WriteString("\r\n=== OSCILLOSCOPE TEST MODE ===\r\n");
    UART1_WriteString("Continuous SPI reads for 10 seconds...\r\n");
    UART1_WriteString("Probe points:\r\n");
    UART1_WriteString("  - SCK  (Clock): RE1\r\n");
    UART1_WriteString("  - CS   (Chip Select): RD15 - trigger on falling edge\r\n");
    UART1_WriteString("  - MOSI (Data Out): RA12\r\n");
    UART1_WriteString("  - MISO (Data In): RA13\r\n");
    UART1_WriteString("\r\nStarting continuous reads NOW...\r\n");

    // Perform continuous reads for ~10 seconds
    // Each iteration is about 1ms, so 10000 iterations = 10 seconds
    for (count = 0; count < 10000; count++)
    {
        QSPI_Read(0x000000, dummyBuffer, 16);
        // Small delay between reads
        DelayUs(100);
    }

    UART1_WriteString("Scope test complete.\r\n\r\n");
}

static void CheckUARTCommands(void)
{
    if (UART1_IsRxReady())
    {
        uint8_t cmd = UART1_Read();

        switch (cmd)
        {
            case 'c':
            case 'C':
                HandleCaptureCommand();
                break;

            case 'r':
            case 'R':
                PrintPeriodicRead();
                break;

            case 'h':
            case 'H':
            case '?':
                UART1_WriteString("\r\n=== Commands ===\r\n");
                UART1_WriteString("  c - Capture SPI transaction (for logic analyzer)\r\n");
                UART1_WriteString("  r - Read flash immediately\r\n");
                UART1_WriteString("  h - Show this help\r\n\r\n");
                break;

            default:
                break;
        }
    }
}

static void HandleCaptureCommand(void)
{
    uint8_t captureBuffer[8];

    UART1_WriteString("\r\n=== SPI Capture Mode ===\r\n");
    UART1_WriteString("Performing captured SPI read from address 0x000000...\r\n\r\n");

    // Perform a captured read (samples all pins during transaction)
    SPI_Capture_Read(0x000000, captureBuffer, 8);

    // Show the data we read
    UART1_WriteString("Data read: ");
    for (uint8_t i = 0; i < 8; i++)
    {
        UART1_WriteHex8(captureBuffer[i]);
        UART1_Write(' ');
    }
    UART1_WriteString("\r\n\r\n");

    // Send capture data to UART for Python GUI
    SPI_Capture_SendToUART();

    UART1_WriteString("\r\nCapture complete. Use Python GUI to visualize.\r\n\r\n");
}
