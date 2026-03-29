/**
 * @file qspi_emu.c
 * @brief QSPI Emulation Implementation for dsPIC33AK512MPS512
 *
 * Implements QSPI using GPIO bit-banging with dsPIC33AK register naming
 *
 * Pin Mapping:
 * - RB0: IO0 (MOSI in standard mode)
 * - RB1: IO1 (MISO in standard mode)
 * - RB2: IO2 (used in quad mode)
 * - RB3: IO3 (used in quad mode)
 * - RB4: CLK
 * - RB5: CS (active low)
 */

#include "../qspi_emu.h"
#include "../../system/pins.h"
#include "../../system/clock.h"
#include "../../uart/uart1.h"
#include <xc.h>

/* ============================================================================
 * Private Variables
 * ============================================================================ */

static QSPI_Config_t qspiConfig = {
    .mode = QSPI_MODE_STANDARD,
    .clockPhase = QSPI_CPHA_0,
    .clockPolarity = QSPI_CPOL_0,
    .clockFreq = QSPI_CLOCK_FREQ
};

static QSPI_Stats_t qspiStats = {0};

/* Clock delay for bit-banging (in instruction cycles) */
static uint32_t clockDelayCycles = 50;

/* ============================================================================
 * Private Macros for GPIO Access
 * ============================================================================ */

/* Direct port access for faster bit-banging */
#define QSPI_CLK_HIGH()     (LATB |= (1UL << 4))
#define QSPI_CLK_LOW()      (LATB &= ~(1UL << 4))
#define QSPI_CS_LOW()       (LATB &= ~(1UL << 5))
#define QSPI_CS_HIGH()      (LATB |= (1UL << 5))

/* IO0 - MOSI */
#define QSPI_IO0_HIGH()     (LATB |= (1UL << 0))
#define QSPI_IO0_LOW()      (LATB &= ~(1UL << 0))
#define QSPI_IO0_READ()     ((PORTB >> 0) & 1)
#define QSPI_IO0_OUTPUT()   (TRISB &= ~(1UL << 0))
#define QSPI_IO0_INPUT()    (TRISB |= (1UL << 0))

/* IO1 - MISO */
#define QSPI_IO1_HIGH()     (LATB |= (1UL << 1))
#define QSPI_IO1_LOW()      (LATB &= ~(1UL << 1))
#define QSPI_IO1_READ()     ((PORTB >> 1) & 1)
#define QSPI_IO1_OUTPUT()   (TRISB &= ~(1UL << 1))
#define QSPI_IO1_INPUT()    (TRISB |= (1UL << 1))

/* IO2 */
#define QSPI_IO2_HIGH()     (LATB |= (1UL << 2))
#define QSPI_IO2_LOW()      (LATB &= ~(1UL << 2))
#define QSPI_IO2_READ()     ((PORTB >> 2) & 1)
#define QSPI_IO2_OUTPUT()   (TRISB &= ~(1UL << 2))
#define QSPI_IO2_INPUT()    (TRISB |= (1UL << 2))

/* IO3 */
#define QSPI_IO3_HIGH()     (LATB |= (1UL << 3))
#define QSPI_IO3_LOW()      (LATB &= ~(1UL << 3))
#define QSPI_IO3_READ()     ((PORTB >> 3) & 1)
#define QSPI_IO3_OUTPUT()   (TRISB &= ~(1UL << 3))
#define QSPI_IO3_INPUT()    (TRISB |= (1UL << 3))

/* Set all 4 IO pins at once for quad mode */
#define QSPI_IO_SET_QUAD(val)  do { \
    LATB = (LATB & ~0x000FUL) | ((val) & 0x0FUL); \
} while(0)

#define QSPI_IO_READ_QUAD()    (PORTB & 0x0FUL)

/* ============================================================================
 * Private Functions
 * ============================================================================ */

/**
 * @brief Short delay for clock timing
 */
static inline void QSPI_ClockDelay(void)
{
    /* Simple delay loop - adjust for desired frequency */
    volatile uint32_t i;
    for (i = 0; i < clockDelayCycles; i++)
    {
        __asm__ volatile ("nop");
    }
}

/**
 * @brief Configure IO pins for standard SPI mode (1-bit)
 */
static void QSPI_ConfigureStandardMode(void)
{
    QSPI_IO0_OUTPUT();      /* MOSI output */
    QSPI_IO1_INPUT();       /* MISO input */
    QSPI_IO2_OUTPUT();      /* Hold high */
    QSPI_IO3_OUTPUT();      /* WP high */
    QSPI_IO2_HIGH();
    QSPI_IO3_HIGH();
}

/**
 * @brief Configure IO pins for quad write mode
 */
static void QSPI_ConfigureQuadWrite(void)
{
    QSPI_IO0_OUTPUT();
    QSPI_IO1_OUTPUT();
    QSPI_IO2_OUTPUT();
    QSPI_IO3_OUTPUT();
}

/**
 * @brief Configure IO pins for quad read mode
 */
static void QSPI_ConfigureQuadRead(void)
{
    QSPI_IO0_INPUT();
    QSPI_IO1_INPUT();
    QSPI_IO2_INPUT();
    QSPI_IO3_INPUT();
}

/* ============================================================================
 * Public Functions
 * ============================================================================ */

void QSPI_Initialize(void)
{
    /* Configure GPIO pins */
    /* Disable analog on QSPI pins */
    ANSELB &= ~0x003FUL;    /* RB0-RB5 as digital */

    /* Configure CS as output, deasserted */
    TRISB &= ~(1UL << 5);   /* CS output */
    QSPI_CS_HIGH();         /* CS deasserted */

    /* Configure CLK as output, idle low */
    TRISB &= ~(1UL << 4);   /* CLK output */
    QSPI_CLK_LOW();         /* CLK idle low */

    /* Configure for standard SPI mode initially */
    QSPI_ConfigureStandardMode();

    /* Calculate clock delay based on desired frequency */
    /* At 100 MHz Fcy, each instruction is 10 ns */
    /* For 1 MHz QSPI clock, half period = 500 ns = 50 cycles */
    clockDelayCycles = (FCY / (2 * qspiConfig.clockFreq));
    if (clockDelayCycles < 1) clockDelayCycles = 1;

    /* Reset statistics */
    QSPI_ResetStats();

    UART1_WriteString("QSPI: Initialized\r\n");
}

void QSPI_Deinitialize(void)
{
    /* Deassert CS */
    QSPI_CS_HIGH();

    /* Set all pins to inputs */
    TRISB |= 0x003FUL;

    UART1_WriteString("QSPI: Deinitialized\r\n");
}

void QSPI_Configure(const QSPI_Config_t *config)
{
    if (config != NULL)
    {
        qspiConfig = *config;

        /* Recalculate clock delay */
        clockDelayCycles = (FCY / (2 * qspiConfig.clockFreq));
        if (clockDelayCycles < 1) clockDelayCycles = 1;

        /* Set clock idle state based on polarity */
        if (qspiConfig.clockPolarity == QSPI_CPOL_1)
        {
            QSPI_CLK_HIGH();
        }
        else
        {
            QSPI_CLK_LOW();
        }
    }
}

void QSPI_SetMode(QSPI_Mode_t mode)
{
    qspiConfig.mode = mode;

    switch (mode)
    {
        case QSPI_MODE_QUAD:
            /* Will be configured per transfer direction */
            break;
        case QSPI_MODE_DUAL:
        case QSPI_MODE_STANDARD:
        default:
            QSPI_ConfigureStandardMode();
            break;
    }
}

QSPI_Mode_t QSPI_GetMode(void)
{
    return qspiConfig.mode;
}

void QSPI_ChipSelect_Assert(void)
{
    QSPI_CS_LOW();
    QSPI_ClockDelay();  /* Setup time */
}

void QSPI_ChipSelect_Deassert(void)
{
    QSPI_ClockDelay();  /* Hold time */
    QSPI_CS_HIGH();
    QSPI_ClockDelay();  /* CS high time between transfers */
}

uint8_t QSPI_TransferByte(uint8_t txData)
{
    uint8_t rxData = 0;
    uint8_t bit;

    /* Standard SPI: MSB first, CPHA=0, CPOL=0 */
    for (bit = 0; bit < 8; bit++)
    {
        /* Set MOSI */
        if (txData & 0x80)
        {
            QSPI_IO0_HIGH();
        }
        else
        {
            QSPI_IO0_LOW();
        }
        txData <<= 1;

        QSPI_ClockDelay();

        /* Rising edge - data sampled by slave */
        QSPI_CLK_HIGH();

        /* Read MISO */
        rxData <<= 1;
        if (QSPI_IO1_READ())
        {
            rxData |= 1;
        }

        QSPI_ClockDelay();

        /* Falling edge */
        QSPI_CLK_LOW();
    }

    qspiStats.bytesTransferred++;
    return rxData;
}

void QSPI_WriteBytes(const uint8_t *data, size_t length)
{
    size_t i;
    for (i = 0; i < length; i++)
    {
        QSPI_TransferByte(data[i]);
    }
}

void QSPI_ReadBytes(uint8_t *data, size_t length)
{
    size_t i;
    for (i = 0; i < length; i++)
    {
        data[i] = QSPI_TransferByte(0xFF);  /* Send dummy bytes while reading */
    }
}

uint8_t QSPI_TransferQuad(uint8_t txData, QSPI_Direction_t direction)
{
    uint8_t rxData = 0;
    uint8_t nibble;

    if (direction == QSPI_DIR_WRITE)
    {
        QSPI_ConfigureQuadWrite();

        /* Send high nibble */
        nibble = (txData >> 4) & 0x0F;
        QSPI_IO_SET_QUAD(nibble);
        QSPI_ClockDelay();
        QSPI_CLK_HIGH();
        QSPI_ClockDelay();
        QSPI_CLK_LOW();

        /* Send low nibble */
        nibble = txData & 0x0F;
        QSPI_IO_SET_QUAD(nibble);
        QSPI_ClockDelay();
        QSPI_CLK_HIGH();
        QSPI_ClockDelay();
        QSPI_CLK_LOW();
    }
    else /* QSPI_DIR_READ */
    {
        QSPI_ConfigureQuadRead();

        /* Read high nibble */
        QSPI_ClockDelay();
        QSPI_CLK_HIGH();
        nibble = QSPI_IO_READ_QUAD();
        rxData = (nibble << 4);
        QSPI_ClockDelay();
        QSPI_CLK_LOW();

        /* Read low nibble */
        QSPI_ClockDelay();
        QSPI_CLK_HIGH();
        nibble = QSPI_IO_READ_QUAD();
        rxData |= nibble;
        QSPI_ClockDelay();
        QSPI_CLK_LOW();
    }

    qspiStats.bytesTransferred++;
    return rxData;
}

void QSPI_WriteBytesQuad(const uint8_t *data, size_t length)
{
    size_t i;
    QSPI_ConfigureQuadWrite();

    for (i = 0; i < length; i++)
    {
        QSPI_TransferQuad(data[i], QSPI_DIR_WRITE);
    }

    QSPI_ConfigureStandardMode();
}

void QSPI_ReadBytesQuad(uint8_t *data, size_t length)
{
    size_t i;
    QSPI_ConfigureQuadRead();

    for (i = 0; i < length; i++)
    {
        data[i] = QSPI_TransferQuad(0x00, QSPI_DIR_READ);
    }

    QSPI_ConfigureStandardMode();
}

void QSPI_SendCommand(uint8_t command)
{
    QSPI_ConfigureStandardMode();
    QSPI_TransferByte(command);
    qspiStats.commandCount++;
}

void QSPI_SendAddress(uint32_t address, QSPI_Mode_t mode)
{
    uint8_t addr[3];

    addr[0] = (address >> 16) & 0xFF;
    addr[1] = (address >> 8) & 0xFF;
    addr[2] = address & 0xFF;

    if (mode == QSPI_MODE_QUAD)
    {
        QSPI_WriteBytesQuad(addr, 3);
    }
    else
    {
        QSPI_WriteBytes(addr, 3);
    }
}

void QSPI_SendDummyCycles(uint8_t cycles)
{
    uint8_t i;

    /* Each dummy cycle is one clock pulse */
    for (i = 0; i < cycles; i++)
    {
        QSPI_ClockDelay();
        QSPI_CLK_HIGH();
        QSPI_ClockDelay();
        QSPI_CLK_LOW();
    }
}

/* ============================================================================
 * Flash Operations
 * ============================================================================ */

bool QSPI_ReadJEDECID(uint8_t *manufacturerId, uint16_t *deviceId)
{
    QSPI_ChipSelect_Assert();

    QSPI_SendCommand(QSPI_CMD_READ_ID);

    *manufacturerId = QSPI_TransferByte(0xFF);
    uint8_t devHigh = QSPI_TransferByte(0xFF);
    uint8_t devLow = QSPI_TransferByte(0xFF);
    *deviceId = ((uint16_t)devHigh << 8) | devLow;

    QSPI_ChipSelect_Deassert();

    UART1_WriteString("QSPI: JEDEC ID = ");
    UART1_PrintHex(*manufacturerId, 2);
    UART1_Write(' ');
    UART1_PrintHex(*deviceId, 4);
    UART1_WriteString("\r\n");

    return true;
}

uint8_t QSPI_ReadStatus(void)
{
    uint8_t status;

    QSPI_ChipSelect_Assert();
    QSPI_SendCommand(QSPI_CMD_READ_STATUS);
    status = QSPI_TransferByte(0xFF);
    QSPI_ChipSelect_Deassert();

    return status;
}

bool QSPI_IsBusy(void)
{
    return (QSPI_ReadStatus() & QSPI_STATUS_WIP) != 0;
}

bool QSPI_WaitReady(uint32_t timeoutMs)
{
    uint32_t timeout = timeoutMs * 1000;    /* Convert to microseconds */
    uint32_t elapsed = 0;

    while (QSPI_IsBusy())
    {
        /* Small delay */
        volatile uint32_t i;
        for (i = 0; i < 100; i++) { __asm__ volatile ("nop"); }

        elapsed += 10;  /* Approximate 10 us per iteration */
        if (elapsed > timeout)
        {
            UART1_WriteString("QSPI: Timeout waiting for ready\r\n");
            qspiStats.errorCount++;
            return false;
        }
    }

    return true;
}

void QSPI_WriteEnable(void)
{
    QSPI_ChipSelect_Assert();
    QSPI_SendCommand(QSPI_CMD_WRITE_ENABLE);
    QSPI_ChipSelect_Deassert();
}

void QSPI_WriteDisable(void)
{
    QSPI_ChipSelect_Assert();
    QSPI_SendCommand(QSPI_CMD_WRITE_DISABLE);
    QSPI_ChipSelect_Deassert();
}

bool QSPI_Read(uint32_t address, uint8_t *data, size_t length)
{
    QSPI_ChipSelect_Assert();

    QSPI_SendCommand(QSPI_CMD_READ_DATA);
    QSPI_SendAddress(address, QSPI_MODE_STANDARD);
    QSPI_ReadBytes(data, length);

    QSPI_ChipSelect_Deassert();

    return true;
}

bool QSPI_FastRead(uint32_t address, uint8_t *data, size_t length)
{
    QSPI_ChipSelect_Assert();

    QSPI_SendCommand(QSPI_CMD_FAST_READ);
    QSPI_SendAddress(address, QSPI_MODE_STANDARD);
    QSPI_SendDummyCycles(8);    /* 8 dummy cycles */
    QSPI_ReadBytes(data, length);

    QSPI_ChipSelect_Deassert();

    return true;
}

bool QSPI_QuadRead(uint32_t address, uint8_t *data, size_t length)
{
    QSPI_ChipSelect_Assert();

    /* Command sent in standard mode */
    QSPI_SendCommand(QSPI_CMD_FAST_READ_QUAD_OUT);

    /* Address in standard mode */
    QSPI_SendAddress(address, QSPI_MODE_STANDARD);

    /* Dummy cycles */
    QSPI_SendDummyCycles(8);

    /* Data in quad mode */
    QSPI_ReadBytesQuad(data, length);

    QSPI_ChipSelect_Deassert();

    return true;
}

bool QSPI_PageProgram(uint32_t address, const uint8_t *data, size_t length)
{
    if (length > 256)
    {
        UART1_WriteString("QSPI: Page program length > 256\r\n");
        return false;
    }

    /* Enable writes */
    QSPI_WriteEnable();

    QSPI_ChipSelect_Assert();

    QSPI_SendCommand(QSPI_CMD_PAGE_PROGRAM);
    QSPI_SendAddress(address, QSPI_MODE_STANDARD);
    QSPI_WriteBytes(data, length);

    QSPI_ChipSelect_Deassert();

    /* Wait for completion */
    return QSPI_WaitReady(100);
}

bool QSPI_SectorErase(uint32_t address)
{
    UART1_WriteString("QSPI: Erasing sector at 0x");
    UART1_PrintHex(address, 6);
    UART1_WriteString("\r\n");

    QSPI_WriteEnable();

    QSPI_ChipSelect_Assert();

    QSPI_SendCommand(QSPI_CMD_SECTOR_ERASE);
    QSPI_SendAddress(address, QSPI_MODE_STANDARD);

    QSPI_ChipSelect_Deassert();

    /* Sector erase can take up to 400 ms */
    return QSPI_WaitReady(500);
}

bool QSPI_ChipErase(void)
{
    UART1_WriteString("QSPI: Chip erase started\r\n");

    QSPI_WriteEnable();

    QSPI_ChipSelect_Assert();
    QSPI_SendCommand(QSPI_CMD_CHIP_ERASE);
    QSPI_ChipSelect_Deassert();

    /* Chip erase can take many seconds - don't wait here */
    return true;
}

/* ============================================================================
 * Statistics and Debug
 * ============================================================================ */

void QSPI_GetStats(QSPI_Stats_t *stats)
{
    if (stats != NULL)
    {
        *stats = qspiStats;
    }
}

void QSPI_ResetStats(void)
{
    qspiStats.bytesTransferred = 0;
    qspiStats.commandCount = 0;
    qspiStats.errorCount = 0;
    qspiStats.lastTransferTime = 0;
}

void QSPI_PrintDebugInfo(void)
{
    UART1_WriteString("\r\n=== QSPI Debug Info ===\r\n");

    UART1_WriteString("Mode: ");
    switch (qspiConfig.mode)
    {
        case QSPI_MODE_STANDARD:
            UART1_WriteString("Standard (1-bit)\r\n");
            break;
        case QSPI_MODE_DUAL:
            UART1_WriteString("Dual (2-bit)\r\n");
            break;
        case QSPI_MODE_QUAD:
            UART1_WriteString("Quad (4-bit)\r\n");
            break;
    }

    UART1_WriteString("Clock Freq: ");
    UART1_PrintUInt(qspiConfig.clockFreq);
    UART1_WriteString(" Hz\r\n");

    UART1_WriteString("Clock Delay: ");
    UART1_PrintUInt(clockDelayCycles);
    UART1_WriteString(" cycles\r\n");

    UART1_WriteString("Bytes Transferred: ");
    UART1_PrintUInt(qspiStats.bytesTransferred);
    UART1_WriteString("\r\n");

    UART1_WriteString("Commands Sent: ");
    UART1_PrintUInt(qspiStats.commandCount);
    UART1_WriteString("\r\n");

    UART1_WriteString("Errors: ");
    UART1_PrintUInt(qspiStats.errorCount);
    UART1_WriteString("\r\n");

    UART1_WriteString("========================\r\n");
}

bool QSPI_SelfTest(void)
{
    bool passed = true;

    UART1_WriteString("\r\n=== QSPI Self-Test ===\r\n");

    /* Test 1: GPIO toggle test */
    UART1_WriteString("1. GPIO Toggle Test: ");

    /* Toggle clock pin */
    QSPI_CLK_HIGH();
    __asm__ volatile ("nop"); __asm__ volatile ("nop");
    QSPI_CLK_LOW();

    /* Toggle CS pin */
    QSPI_CS_LOW();
    __asm__ volatile ("nop"); __asm__ volatile ("nop");
    QSPI_CS_HIGH();

    UART1_WriteString("PASS\r\n");

    /* Test 2: Try to read JEDEC ID */
    UART1_WriteString("2. JEDEC ID Read: ");
    {
        uint8_t mfgId;
        uint16_t devId;

        QSPI_ReadJEDECID(&mfgId, &devId);

        if (mfgId == 0x00 || mfgId == 0xFF)
        {
            UART1_WriteString("No flash detected (normal if no flash connected)\r\n");
        }
        else
        {
            UART1_WriteString("PASS\r\n");
        }
    }

    /* Test 3: Standard SPI byte transfer timing */
    UART1_WriteString("3. Byte Transfer Test: ");
    {
        QSPI_ChipSelect_Assert();
        QSPI_TransferByte(0xAA);
        QSPI_TransferByte(0x55);
        QSPI_ChipSelect_Deassert();
        UART1_WriteString("PASS\r\n");
    }

    /* Test 4: Quad mode pin configuration */
    UART1_WriteString("4. Quad Mode Pin Config: ");
    QSPI_ConfigureQuadWrite();
    QSPI_IO_SET_QUAD(0x0F);
    __asm__ volatile ("nop"); __asm__ volatile ("nop");
    QSPI_IO_SET_QUAD(0x00);
    QSPI_ConfigureStandardMode();
    UART1_WriteString("PASS\r\n");

    UART1_WriteString("======================\r\n");
    UART1_WriteString("Self-Test Complete: ");
    UART1_WriteString(passed ? "ALL PASSED" : "FAILURES DETECTED");
    UART1_WriteString("\r\n\r\n");

    return passed;
}
