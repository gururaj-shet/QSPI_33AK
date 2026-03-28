/**
 * QSPI Flash Driver Source File
 *
 * @file      qspi_flash.c
 * @brief     QSPI Flash interface implementation for SST26VF020A
 * @skipline  Device : dsPIC33AK512MPS512
 *
 * This driver implements a bit-bang QSPI interface using:
 * - GPIO pins for data lines (IO0-IO3)
 * - PTG-timed clock generation on RE1
 * - DMA for automated data transfers
 */

#include <xc.h>
#include <stddef.h>
#include <string.h>
#include "qspi_flash.h"
#include "spi_capture.h"
#include "../system/pins.h"
#include "../timer/tmr1.h"
#include "../ptg/ptg.h"
#include "../dma/dma.h"
#include "../uart/uart1.h"

/*******************************************************************************
 * Private Macros
 ******************************************************************************/

// Chip select control
#define CS_ASSERT()     QSPI_CS_LOW()
#define CS_DEASSERT()   QSPI_CS_HIGH()

// Small delay for clock setup/hold times
// At 200MHz, each Nop is ~5ns. For ~1MHz SPI clock, need ~500ns per half-period
#define CLOCK_DELAY()   { \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
}

/*******************************************************************************
 * Private Variables
 ******************************************************************************/

static bool quadModeEnabled = false;

/*******************************************************************************
 * SPI Capture Variables
 ******************************************************************************/

static SPI_SAMPLE captureBuffer[SPI_CAPTURE_MAX_SAMPLES];
static uint16_t captureIndex = 0;
static bool captureActive = false;

/*******************************************************************************
 * Low-Level SPI Bit-Bang Implementation
 ******************************************************************************/

void QSPI_SendByte(uint8_t data)
{
    uint8_t i;

    for (i = 0; i < 8; i++)
    {
        // Set data bit on IO0 (MOSI)
        if (data & 0x80)
        {
            QSPI_IO0_HIGH();
        }
        else
        {
            QSPI_IO0_LOW();
        }

        data <<= 1;

        // Clock pulse using PTG timing
        CLOCK_DELAY();
        QSPI_SCK_HIGH();
        CLOCK_DELAY();
        QSPI_SCK_LOW();
    }
}

uint8_t QSPI_ReceiveByte(void)
{
    uint8_t i;
    uint8_t data = 0;

    for (i = 0; i < 8; i++)
    {
        data <<= 1;

        // Clock pulse
        CLOCK_DELAY();
        QSPI_SCK_HIGH();
        CLOCK_DELAY();

        // Sample data bit on IO1 (MISO)
        if (QSPI_IO1_READ())
        {
            data |= 0x01;
        }

        QSPI_SCK_LOW();
    }

    return data;
}

void QSPI_SendByteQuad(uint8_t data)
{
    // Send high nibble (bits 7-4) on IO3-IO0
    QSPI_IO3_LAT = (data >> 7) & 0x01;
    QSPI_IO2_LAT = (data >> 6) & 0x01;
    QSPI_IO1_LAT = (data >> 5) & 0x01;
    QSPI_IO0_LAT = (data >> 4) & 0x01;

    CLOCK_DELAY();
    QSPI_SCK_HIGH();
    CLOCK_DELAY();
    QSPI_SCK_LOW();

    // Send low nibble (bits 3-0) on IO3-IO0
    QSPI_IO3_LAT = (data >> 3) & 0x01;
    QSPI_IO2_LAT = (data >> 2) & 0x01;
    QSPI_IO1_LAT = (data >> 1) & 0x01;
    QSPI_IO0_LAT = data & 0x01;

    CLOCK_DELAY();
    QSPI_SCK_HIGH();
    CLOCK_DELAY();
    QSPI_SCK_LOW();
}

uint8_t QSPI_ReceiveByteQuad(void)
{
    uint8_t data = 0;

    // Receive high nibble
    CLOCK_DELAY();
    QSPI_SCK_HIGH();
    CLOCK_DELAY();

    data = (QSPI_IO3_READ() << 7) |
           (QSPI_IO2_READ() << 6) |
           (QSPI_IO1_READ() << 5) |
           (QSPI_IO0_READ() << 4);

    QSPI_SCK_LOW();

    // Receive low nibble
    CLOCK_DELAY();
    QSPI_SCK_HIGH();
    CLOCK_DELAY();

    data |= (QSPI_IO3_READ() << 3) |
            (QSPI_IO2_READ() << 2) |
            (QSPI_IO1_READ() << 1) |
            QSPI_IO0_READ();

    QSPI_SCK_LOW();

    return data;
}

/*******************************************************************************
 * Command Functions
 ******************************************************************************/

static void QSPI_SendCommand(uint8_t cmd)
{
    CS_ASSERT();
    QSPI_SendByte(cmd);
    CS_DEASSERT();
}

static void QSPI_SendAddress(uint32_t address)
{
    // Send 24-bit address, MSB first
    QSPI_SendByte((address >> 16) & 0xFF);
    QSPI_SendByte((address >> 8) & 0xFF);
    QSPI_SendByte(address & 0xFF);
}

/*******************************************************************************
 * Public Functions
 ******************************************************************************/

QSPI_RESULT QSPI_Initialize(void)
{
    // Configure pins for standard SPI mode
    PINS_QSPI_SingleModeEnable();

    // Start with CS high (deasserted)
    CS_DEASSERT();

    // Clock starts low
    QSPI_SCK_LOW();

    // Small delay for power-up
    DelayMs(1);

    // Reset the device
    QSPI_Reset();

    // Wait for reset to complete
    DelayMs(1);

    quadModeEnabled = false;

    return QSPI_OK;
}

QSPI_RESULT QSPI_Reset(void)
{
    uint8_t status;
    uint16_t timeout;

    // Check for suspended operations (WSE or WSP bits set)
    status = QSPI_ReadStatusRegister();

    // If WSE (bit 2) or WSP (bit 3) is set, resume the suspended operation
    if (status & 0x0C)
    {
        // Send Resume command (0x7A) to complete any suspended operation
        CS_ASSERT();
        QSPI_SendByte(0x7A);  // Resume command
        CS_DEASSERT();

        // Wait for the resumed operation to complete
        timeout = 1000;  // 1 second max
        while (timeout--)
        {
            DelayMs(1);
            status = QSPI_ReadStatusRegister();
            if ((status & 0x0C) == 0)  // WSE and WSP cleared
            {
                break;
            }
        }
    }

    // Send Reset Enable followed by Reset command (within 8µs)
    CS_ASSERT();
    QSPI_SendByte(QSPI_CMD_RSTEN);
    CS_DEASSERT();

    // Must send RST within 8µs of RSTEN - no delay here!
    CS_ASSERT();
    QSPI_SendByte(QSPI_CMD_RST);
    CS_DEASSERT();

    // Wait for reset to complete
    DelayUs(QSPI_TIMEOUT_RESET_US);

    quadModeEnabled = false;

    return QSPI_OK;
}

QSPI_RESULT QSPI_ReadJEDECID(QSPI_JEDEC_ID *id)
{
    if (id == NULL)
    {
        return QSPI_ERROR_INVALID_PARAM;
    }

    CS_ASSERT();

    QSPI_SendByte(QSPI_CMD_RDID);

    id->manufacturer = QSPI_ReceiveByte();
    id->deviceType = QSPI_ReceiveByte();
    id->capacity = QSPI_ReceiveByte();

    CS_DEASSERT();

    return QSPI_OK;
}

uint8_t QSPI_ReadStatusRegister(void)
{
    uint8_t status;

    CS_ASSERT();
    QSPI_SendByte(QSPI_CMD_RDSR);
    status = QSPI_ReceiveByte();
    CS_DEASSERT();

    return status;
}

bool QSPI_IsBusy(void)
{
    return (QSPI_ReadStatusRegister() & QSPI_SR_BUSY) != 0;
}

QSPI_RESULT QSPI_WaitReady(uint16_t timeoutMs)
{
    uint16_t elapsed = 0;

    while (QSPI_IsBusy())
    {
        DelayMs(1);
        elapsed++;

        if (elapsed >= timeoutMs)
        {
            return QSPI_ERROR_TIMEOUT;
        }
    }

    return QSPI_OK;
}

QSPI_RESULT QSPI_Read(uint32_t address, uint8_t *data, uint16_t length)
{
    uint16_t i;

    if (data == NULL || length == 0)
    {
        return QSPI_ERROR_INVALID_PARAM;
    }

    if ((address + length) > QSPI_TOTAL_SIZE)
    {
        return QSPI_ERROR_INVALID_PARAM;
    }

    CS_ASSERT();

    // Send read command
    QSPI_SendByte(QSPI_CMD_READ);

    // Send 24-bit address
    QSPI_SendAddress(address);

    // Read data bytes
    for (i = 0; i < length; i++)
    {
        data[i] = QSPI_ReceiveByte();
    }

    CS_DEASSERT();

    return QSPI_OK;
}

QSPI_RESULT QSPI_EnableQuadIO(void)
{
    // Configure GPIO for quad mode output
    PINS_QSPI_QuadModeEnable();

    // Send EQIO command
    QSPI_SendCommand(QSPI_CMD_EQIO);

    quadModeEnabled = true;

    return QSPI_OK;
}

QSPI_RESULT QSPI_ResetQuadIO(void)
{
    // Send RSTQIO command (in quad mode, all 4 bits receive the command)
    CS_ASSERT();

    if (quadModeEnabled)
    {
        // In quad mode, send 0xFF on all lines
        QSPI_SendByteQuad(QSPI_CMD_RSTQIO);
    }
    else
    {
        QSPI_SendByte(QSPI_CMD_RSTQIO);
    }

    CS_DEASSERT();

    // Switch GPIO back to single mode
    PINS_QSPI_SingleModeEnable();

    quadModeEnabled = false;

    return QSPI_OK;
}

QSPI_RESULT QSPI_QuadRead(uint32_t address, uint8_t *data, uint16_t length)
{
    uint16_t i;
    uint8_t dummyClocks;

    if (data == NULL || length == 0)
    {
        return QSPI_ERROR_INVALID_PARAM;
    }

    // Note: SST26VF016B is 16Mbit = 2MB = 0x200000 bytes
    if ((address + length) > 0x200000UL)
    {
        return QSPI_ERROR_INVALID_PARAM;
    }

    // Keep in single SPI mode for command and address (sent on IO0 only)
    // Don't call PINS_QSPI_QuadModeEnable here!

    CS_ASSERT();

    // Send SPI Quad Output Read command (0x6B) on IO0 only
    QSPI_SendByte(QSPI_CMD_SQOR);

    // Send 24-bit address on IO0 only
    QSPI_SendAddress(address);

    // Now switch all IO lines to inputs for quad data
    PINS_QSPI_QuadReadMode();

    // Small delay for pin direction change to settle
    CLOCK_DELAY();
    CLOCK_DELAY();

    // Send 8 dummy clocks (required by SQOR command)
    for (dummyClocks = 0; dummyClocks < 8; dummyClocks++)
    {
        CLOCK_DELAY();
        QSPI_SCK_HIGH();
        CLOCK_DELAY();
        QSPI_SCK_LOW();
    }

    // Read data in quad mode (4 bits per clock)
    for (i = 0; i < length; i++)
    {
        data[i] = QSPI_ReceiveByteQuad();
    }

    CS_DEASSERT();

    // Return to single mode
    PINS_QSPI_SingleModeEnable();

    return QSPI_OK;
}

QSPI_RESULT QSPI_WriteEnable(void)
{
    uint8_t status;

    CS_ASSERT();
    QSPI_SendByte(QSPI_CMD_WREN);
    CS_DEASSERT();

    // Small delay for WEL to latch
    DelayUs(10);

    // Verify WEL bit is set
    status = QSPI_ReadStatusRegister();
    if ((status & QSPI_SR_WEL) == 0)
    {
        return QSPI_ERROR_WRITE_PROTECTED;
    }

    return QSPI_OK;
}

QSPI_RESULT QSPI_UnlockGlobalBlockProtection(void)
{
    QSPI_RESULT result;
    uint8_t i;

    // Method 1: Try ULBPR command first
    result = QSPI_WriteEnable();
    if (result != QSPI_OK)
    {
        return result;
    }

    CS_ASSERT();
    QSPI_SendByte(QSPI_CMD_ULBPR);
    CS_DEASSERT();

    DelayUs(50);

    // Method 2: Write zeros to Block Protection Register (WBPR)
    // SST26VF016B BPR size varies - send enough bytes to cover all blocks
    result = QSPI_WriteEnable();
    if (result != QSPI_OK)
    {
        return result;
    }

    CS_ASSERT();
    QSPI_SendByte(QSPI_CMD_WBPR);  // 0x42 - Write Block Protection Register

    // Write 36 bytes of 0x00 to clear all block protection (covers up to 288 blocks)
    for (i = 0; i < 36; i++)
    {
        QSPI_SendByte(0x00);
    }

    CS_DEASSERT();

    DelayMs(10);

    // Method 3: Try ULBPR again after WBPR
    result = QSPI_WriteEnable();
    if (result != QSPI_OK)
    {
        return result;
    }

    CS_ASSERT();
    QSPI_SendByte(QSPI_CMD_ULBPR);
    CS_DEASSERT();

    DelayMs(10);

    return QSPI_OK;
}

QSPI_RESULT QSPI_SectorErase(uint32_t address)
{
    QSPI_RESULT result;

    // Wait for any previous operation
    result = QSPI_WaitReady(100);
    if (result != QSPI_OK)
    {
        return result;
    }

    // Enable write
    result = QSPI_WriteEnable();
    if (result != QSPI_OK)
    {
        return result;
    }

    CS_ASSERT();

    QSPI_SendByte(QSPI_CMD_SE);
    QSPI_SendAddress(address);

    CS_DEASSERT();

    // Wait for erase to complete
    return QSPI_WaitReady(QSPI_TIMEOUT_SE_MS);
}

QSPI_RESULT QSPI_PageProgram(uint32_t address, const uint8_t *data, uint16_t length)
{
    QSPI_RESULT result;
    uint16_t i;
    uint8_t status;

    if (data == NULL || length == 0 || length > QSPI_PAGE_SIZE)
    {
        return QSPI_ERROR_INVALID_PARAM;
    }

    // Wait for any previous operation
    result = QSPI_WaitReady(100);
    if (result != QSPI_OK)
    {
        return result;
    }

    // Enable write
    result = QSPI_WriteEnable();
    if (result != QSPI_OK)
    {
        return result;
    }

    // Verify WEL is still set before programming
    status = QSPI_ReadStatusRegister();
    if ((status & QSPI_SR_WEL) == 0)
    {
        return QSPI_ERROR_WRITE_PROTECTED;
    }

    // Small delay before CS assertion
    DelayUs(5);

    CS_ASSERT();

    // Small setup time
    CLOCK_DELAY();

    QSPI_SendByte(QSPI_CMD_PP);
    QSPI_SendAddress(address);

    // Send data bytes
    for (i = 0; i < length; i++)
    {
        QSPI_SendByte(data[i]);
    }

    // Small hold time before CS release
    CLOCK_DELAY();

    CS_DEASSERT();

    // Check if programming started (BUSY bit should be set immediately)
    // If BUSY is not set, the flash rejected the command
    DelayUs(1);  // Very short delay

    uint8_t statusAfterPP = QSPI_ReadStatusRegister();

    // BUSY (bit 0) should be 1 if programming started
    // WEL (bit 1) should still be 1 during programming
    if ((statusAfterPP & QSPI_SR_BUSY) == 0)
    {
        // Programming did not start - flash rejected the command
        // This could be due to block protection
        return QSPI_ERROR_WRITE_PROTECTED;
    }

    // Wait for program to complete (increase timeout)
    return QSPI_WaitReady(50);
}

/*******************************************************************************
 * SPI Capture Functions
 ******************************************************************************/

void SPI_Capture_Init(void)
{
    memset(captureBuffer, 0, sizeof(captureBuffer));
    captureIndex = 0;
    captureActive = false;
}

void SPI_Capture_Start(void)
{
    captureIndex = 0;
    captureActive = true;
}

void SPI_Capture_Stop(void)
{
    captureActive = false;
}

void SPI_Capture_Sample(void)
{
    if (!captureActive || captureIndex >= SPI_CAPTURE_MAX_SAMPLES)
    {
        return;
    }

    // Sample all 4 SPI pins
    captureBuffer[captureIndex].cs   = (LATDbits.LATD15) ? 1 : 0;
    captureBuffer[captureIndex].sck  = (LATEbits.LATE1) ? 1 : 0;
    captureBuffer[captureIndex].mosi = (LATAbits.LATA12) ? 1 : 0;
    captureBuffer[captureIndex].miso = (PORTAbits.RA13) ? 1 : 0;

    captureIndex++;
}

void SPI_Capture_SendToUART(void)
{
    uint16_t i;

    // Send header
    UART1_WriteString("SPI_CAPTURE_START\r\n");

    // Send sample count
    UART1_WriteString("SAMPLES:");
    UART1_WriteHex16(captureIndex);
    UART1_WriteString("\r\n");

    // Send each sample as a hex digit
    for (i = 0; i < captureIndex; i++)
    {
        uint8_t sample = (captureBuffer[i].cs << 3) |
                         (captureBuffer[i].sck << 2) |
                         (captureBuffer[i].mosi << 1) |
                         captureBuffer[i].miso;

        if (sample < 10)
        {
            UART1_Write('0' + sample);
        }
        else
        {
            UART1_Write('A' + (sample - 10));
        }

        if ((i + 1) % 64 == 0)
        {
            UART1_WriteString("\r\n");
        }
    }

    UART1_WriteString("\r\nSPI_CAPTURE_END\r\n");
}

void SPI_Capture_Read(uint32_t address, uint8_t *data, uint16_t length)
{
    uint16_t i;
    uint8_t j;
    uint8_t byte;

    SPI_Capture_Init();
    SPI_Capture_Start();

    // Sample initial state (CS high)
    SPI_Capture_Sample();
    SPI_Capture_Sample();

    // Assert CS
    CS_ASSERT();
    SPI_Capture_Sample();
    SPI_Capture_Sample();

    // Send READ command (0x03)
    byte = QSPI_CMD_READ;
    for (j = 0; j < 8; j++)
    {
        if (byte & 0x80)
        {
            QSPI_IO0_HIGH();
        }
        else
        {
            QSPI_IO0_LOW();
        }
        byte <<= 1;

        SPI_Capture_Sample();
        QSPI_SCK_HIGH();
        SPI_Capture_Sample();
        QSPI_SCK_LOW();
        SPI_Capture_Sample();
    }

    // Send 24-bit address
    uint8_t addrBytes[3] = {
        (address >> 16) & 0xFF,
        (address >> 8) & 0xFF,
        address & 0xFF
    };

    for (i = 0; i < 3; i++)
    {
        byte = addrBytes[i];
        for (j = 0; j < 8; j++)
        {
            if (byte & 0x80)
            {
                QSPI_IO0_HIGH();
            }
            else
            {
                QSPI_IO0_LOW();
            }
            byte <<= 1;

            SPI_Capture_Sample();
            QSPI_SCK_HIGH();
            SPI_Capture_Sample();
            QSPI_SCK_LOW();
            SPI_Capture_Sample();
        }
    }

    // Read data bytes
    for (i = 0; i < length; i++)
    {
        byte = 0;
        for (j = 0; j < 8; j++)
        {
            byte <<= 1;

            SPI_Capture_Sample();
            QSPI_SCK_HIGH();
            SPI_Capture_Sample();

            if (QSPI_IO1_READ())
            {
                byte |= 0x01;
            }

            QSPI_SCK_LOW();
            SPI_Capture_Sample();
        }
        data[i] = byte;
    }

    // Deassert CS
    SPI_Capture_Sample();
    CS_DEASSERT();
    SPI_Capture_Sample();
    SPI_Capture_Sample();

    SPI_Capture_Stop();
}
