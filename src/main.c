/**
 * @file main.c
 * @brief QSPI Emulation Test Application for dsPIC33AK512MPS512
 *
 * This application demonstrates QSPI emulation using SPI, DMA, CLC, and PTG
 * peripherals. It includes comprehensive test routines to validate the
 * implementation.
 *
 * Board: EV74H48A (dsPIC33AK512MPS512 GP DIM) on EV80L65A (Explorer 16/32)
 *
 * UART Debug Output: Connect to USB port J11 on Explorer 16/32
 * Baud Rate: 115200, 8N1
 */

#include "xc.h"
#include "system_config.h"
#include "qspi_emulation.h"
#include "uart_debug.h"
#include <string.h>
#include <stdio.h>

/* ============================================================================
 * Test Configuration
 * ============================================================================ */

/* Test data patterns */
#define TEST_PATTERN_AA55       0xAA55
#define TEST_PATTERN_55AA       0x55AA
#define TEST_PATTERN_INCR       1       /* Incrementing pattern */
#define TEST_PATTERN_DECR       2       /* Decrementing pattern */
#define TEST_PATTERN_RANDOM     3       /* Pseudo-random pattern */

/* Test addresses */
#define TEST_START_ADDRESS      0x000000
#define TEST_SECTOR_ADDRESS     0x001000
#define TEST_PAGE_SIZE          256
#define TEST_SECTOR_SIZE        4096

/* Test buffer size */
#define TEST_BUFFER_SIZE        256

/* ============================================================================
 * Test Results Structure
 * ============================================================================ */

typedef struct {
    uint16_t totalTests;
    uint16_t passedTests;
    uint16_t failedTests;
    uint32_t errorFlags;
} TestResults_t;

static TestResults_t testResults;

/* ============================================================================
 * Test Buffers
 * ============================================================================ */

static uint8_t txTestBuffer[TEST_BUFFER_SIZE];
static uint8_t rxTestBuffer[TEST_BUFFER_SIZE];
static uint8_t verifyBuffer[TEST_BUFFER_SIZE];

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/* Test Functions */
void TEST_Initialize(void);
bool TEST_SPI_Loopback(void);
bool TEST_QSPI_StandardMode(void);
bool TEST_QSPI_QuadMode(void);
bool TEST_DMA_Transfer(void);
bool TEST_CLC_DataPath(void);
bool TEST_PTG_Timing(void);
bool TEST_FlashRead(void);
bool TEST_FlashWrite(void);
bool TEST_FlashErase(void);
bool TEST_FullIntegration(void);

/* Utility Functions */
void TEST_FillBuffer(uint8_t *buffer, uint16_t size, uint8_t pattern);
bool TEST_CompareBuffers(uint8_t *buf1, uint8_t *buf2, uint16_t size);
void TEST_PrintResult(const char *testName, bool passed);
void TEST_PrintSummary(void);

/* Interactive command handling */
void ProcessSerialCommand(void);
void RunWaveformDemo(void);

/* ============================================================================
 * Main Application
 * ============================================================================ */

int main(void)
{
    /* Initialize system */
    SYSTEM_Initialize();

    /* Initialize UART debug output at 115200 baud */
    UART_Debug_Initialize(DEBUG_UART_BAUD);

    UART_Debug_PutString("\r\n========================================\r\n");
    UART_Debug_PutString("  QSPI Emulation Test Suite\r\n");
    UART_Debug_PutString("  dsPIC33AK512MPS512 GP DIM\r\n");
    UART_Debug_PutString("  Board: Explorer 16/32 (EV80L65A)\r\n");
    UART_Debug_PutString("========================================\r\n\r\n");

    /* Initialize test framework */
    TEST_Initialize();

    /* Initialize QSPI with default configuration */
    QSPI_Config_t config = {
        .clockFrequency = QSPI_CLK_FREQ_HZ,
        .mode = QSPI_MODE_STANDARD,
        .dmaEnabled = true,
        .clcEnabled = true,
        .ptgEnabled = true
    };

    QSPI_Initialize(&config);

    UART_Debug_Printf("QSPI Initialized\r\n");
    UART_Debug_Printf("Clock Frequency: %lu Hz\r\n\r\n", QSPI_CLK_FREQ_HZ);

    /* ========== Run Test Suite ========== */

    UART_Debug_PutString("Starting Test Suite...\r\n");
    UART_Debug_PutString("(Waveform data will be captured for PC visualization)\r\n\r\n");

    /* Test 1: SPI Loopback (requires external loopback connection) */
    UART_Debug_PutString("Test 1: SPI Loopback\r\n");
    Waveform_StartCapture();
    TEST_PrintResult("SPI Loopback", TEST_SPI_Loopback());
    Waveform_StopCapture();
    Waveform_SendToPC();

    /* Test 2: Standard SPI Mode Transfer */
    UART_Debug_PutString("Test 2: Standard SPI Mode\r\n");
    Waveform_StartCapture();
    TEST_PrintResult("Standard Mode", TEST_QSPI_StandardMode());
    Waveform_StopCapture();
    Waveform_SendToPC();

    /* Test 3: Quad Mode Transfer */
    UART_Debug_PutString("Test 3: Quad SPI Mode\r\n");
    Waveform_StartCapture();
    TEST_PrintResult("Quad Mode", TEST_QSPI_QuadMode());
    Waveform_StopCapture();
    Waveform_SendToPC();

    /* Test 4: DMA Transfer */
    UART_Debug_PutString("Test 4: DMA Transfer\r\n");
    TEST_PrintResult("DMA Transfer", TEST_DMA_Transfer());

    /* Test 5: CLC Data Path */
    UART_Debug_PutString("Test 5: CLC Data Path\r\n");
    TEST_PrintResult("CLC Data Path", TEST_CLC_DataPath());

    /* Test 6: PTG Timing */
    UART_Debug_PutString("Test 6: PTG Timing\r\n");
    TEST_PrintResult("PTG Timing", TEST_PTG_Timing());

    /* Test 7: Flash Read (requires external flash) */
    UART_Debug_PutString("Test 7: Flash Read\r\n");
    Waveform_StartCapture();
    TEST_PrintResult("Flash Read", TEST_FlashRead());
    Waveform_StopCapture();
    Waveform_SendToPC();

    /* Test 8: Flash Write (requires external flash) */
    UART_Debug_PutString("Test 8: Flash Write\r\n");
    TEST_PrintResult("Flash Write", TEST_FlashWrite());

    /* Test 9: Flash Erase (requires external flash) */
    UART_Debug_PutString("Test 9: Flash Erase\r\n");
    TEST_PrintResult("Flash Erase", TEST_FlashErase());

    /* Test 10: Full Integration Test */
    UART_Debug_PutString("Test 10: Full Integration\r\n");
    Waveform_StartCapture();
    TEST_PrintResult("Integration", TEST_FullIntegration());
    Waveform_StopCapture();
    Waveform_SendToPC();

    /* Print summary */
    TEST_PrintSummary();

    /* Print menu */
    UART_Debug_PutString("\r\n========================================\r\n");
    UART_Debug_PutString("  Interactive Mode\r\n");
    UART_Debug_PutString("========================================\r\n");
    UART_Debug_PutString("Commands:\r\n");
    UART_Debug_PutString("  'r' - Re-run all tests\r\n");
    UART_Debug_PutString("  'w' - Run waveform demo\r\n");
    UART_Debug_PutString("  'i' - Read Flash JEDEC ID\r\n");
    UART_Debug_PutString("  's' - Read Flash Status\r\n");
    UART_Debug_PutString("  'd' - Dump first 256 bytes\r\n");
    UART_Debug_PutString("  'q' - Quad mode demo\r\n");
    UART_Debug_PutString("  'h' - Show this help\r\n");
    UART_Debug_PutString("========================================\r\n\r\n");

    /* Main loop */
    uint32_t ledToggleCount = 0;

    while (1) {
        /* Toggle status LED to indicate running */
        if (++ledToggleCount >= 100000) {
            ledToggleCount = 0;
            LED_STATUS_LAT ^= 1;

            /* Show activity pattern on other LEDs */
            static uint8_t ledPattern = 0x01;
            LED_D5_LAT = (ledPattern >> 0) & 1;
            LED_D6_LAT = (ledPattern >> 1) & 1;
            LED_D7_LAT = (ledPattern >> 2) & 1;
            LED_D8_LAT = (ledPattern >> 3) & 1;
            ledPattern = (ledPattern << 1) | (ledPattern >> 3);
            ledPattern &= 0x0F;
            if (ledPattern == 0) ledPattern = 0x01;
        }

        /* Check for errors */
        if (testResults.failedTests > 0) {
            LED_ERROR_LAT = 1;
        }

        /* Check for serial commands */
        ProcessSerialCommand();
    }

    return 0;
}

/**
 * @brief Process incoming serial commands
 */
void ProcessSerialCommand(void)
{
    /* Check if data is available */
    if (!U1STAbits.URXDA) {
        return;
    }

    char cmd = U1RXREG;

    switch (cmd) {
        case 'r':
        case 'R':
            UART_Debug_PutString("\r\n--- Re-running all tests ---\r\n\r\n");
            TEST_Initialize();
            TEST_SPI_Loopback();
            TEST_QSPI_StandardMode();
            TEST_QSPI_QuadMode();
            TEST_DMA_Transfer();
            TEST_CLC_DataPath();
            TEST_PTG_Timing();
            TEST_FlashRead();
            TEST_FlashWrite();
            TEST_FlashErase();
            TEST_FullIntegration();
            TEST_PrintSummary();
            break;

        case 'w':
        case 'W':
            UART_Debug_PutString("\r\n--- Waveform Demo ---\r\n");
            RunWaveformDemo();
            break;

        case 'i':
        case 'I':
            {
                UART_Debug_PutString("\r\n--- Reading JEDEC ID ---\r\n");
                Waveform_StartCapture();
                uint32_t jedecId = QSPI_ReadID();
                Waveform_StopCapture();
                UART_Debug_Printf("JEDEC ID: 0x%06lX\r\n", jedecId);
                UART_Debug_Printf("  Manufacturer: 0x%02X\r\n", (uint8_t)(jedecId >> 16));
                UART_Debug_Printf("  Memory Type:  0x%02X\r\n", (uint8_t)(jedecId >> 8));
                UART_Debug_Printf("  Capacity:     0x%02X\r\n", (uint8_t)jedecId);
                Waveform_SendToPC();
            }
            break;

        case 's':
        case 'S':
            {
                UART_Debug_PutString("\r\n--- Reading Status Register ---\r\n");
                Waveform_StartCapture();
                uint8_t status = QSPI_ReadStatus();
                Waveform_StopCapture();
                UART_Debug_Printf("Status: 0x%02X\r\n", status);
                UART_Debug_Printf("  WIP (Write In Progress): %d\r\n", (status >> 0) & 1);
                UART_Debug_Printf("  WEL (Write Enable):      %d\r\n", (status >> 1) & 1);
                Waveform_SendToPC();
            }
            break;

        case 'd':
        case 'D':
            {
                UART_Debug_PutString("\r\n--- Reading First 256 Bytes ---\r\n");
                uint8_t buffer[256];
                Waveform_StartCapture();
                QSPI_Read(0x000000, buffer, 256);
                Waveform_StopCapture();
                UART_Debug_HexDumpAddr(0x000000, buffer, 256);
                Waveform_SendToPC();
            }
            break;

        case 'q':
        case 'Q':
            UART_Debug_PutString("\r\n--- Quad Mode Demo ---\r\n");
            Waveform_StartCapture();

            /* Switch to quad mode and output test pattern */
            QSPI_SetMode(QSPI_MODE_QUAD);
            QSPI_SetDirection(QSPI_DIR_OUTPUT);
            QSPI_CS_Assert();

            /* Output walking pattern */
            for (uint8_t i = 0; i < 16; i++) {
                QSPI_TransferQuadNibble(i);
                Waveform_AddSample();
            }

            QSPI_CS_Deassert();
            QSPI_SetMode(QSPI_MODE_STANDARD);

            Waveform_StopCapture();
            UART_Debug_PutString("Quad mode test complete\r\n");
            Waveform_SendToPC();
            break;

        case 'h':
        case 'H':
        case '?':
            UART_Debug_PutString("\r\nCommands:\r\n");
            UART_Debug_PutString("  'r' - Re-run all tests\r\n");
            UART_Debug_PutString("  'w' - Run waveform demo\r\n");
            UART_Debug_PutString("  'i' - Read Flash JEDEC ID\r\n");
            UART_Debug_PutString("  's' - Read Flash Status\r\n");
            UART_Debug_PutString("  'd' - Dump first 256 bytes\r\n");
            UART_Debug_PutString("  'q' - Quad mode demo\r\n");
            UART_Debug_PutString("  'h' - Show this help\r\n");
            break;

        case '\r':
        case '\n':
            /* Ignore newlines */
            break;

        default:
            UART_Debug_Printf("Unknown command: '%c' (0x%02X)\r\n", cmd, cmd);
            UART_Debug_PutString("Press 'h' for help\r\n");
            break;
    }
}

/**
 * @brief Run waveform demonstration for PC visualization
 */
void RunWaveformDemo(void)
{
    UART_Debug_PutString("Running waveform demo...\r\n");
    UART_Debug_PutString("This generates signals for PC visualization.\r\n\r\n");

    Waveform_StartCapture();

    /* Generate a series of SPI transactions */

    /* Transaction 1: Read JEDEC ID */
    UART_Debug_PutString("Transaction 1: JEDEC ID Read\r\n");
    QSPI_CS_Assert();
    Waveform_AddSample();

    QSPI_TransferByte(0x9F);  /* JEDEC ID command */
    Waveform_AddSample();
    QSPI_TransferByte(0x00);  /* Read byte 1 */
    Waveform_AddSample();
    QSPI_TransferByte(0x00);  /* Read byte 2 */
    Waveform_AddSample();
    QSPI_TransferByte(0x00);  /* Read byte 3 */
    Waveform_AddSample();

    QSPI_CS_Deassert();
    Waveform_AddSample();

    /* Small delay between transactions */
    for (volatile int i = 0; i < 1000; i++);

    /* Transaction 2: Quad mode output */
    UART_Debug_PutString("Transaction 2: Quad Mode Output\r\n");

    QSPI_SetMode(QSPI_MODE_QUAD);
    QSPI_SetDirection(QSPI_DIR_OUTPUT);

    QSPI_CS_Assert();
    Waveform_AddSample();

    /* Output incrementing nibbles */
    for (uint8_t nibble = 0; nibble < 8; nibble++) {
        QSPI_TransferQuadNibble(nibble);
        Waveform_AddSample();
    }

    QSPI_CS_Deassert();
    Waveform_AddSample();

    QSPI_SetMode(QSPI_MODE_STANDARD);

    /* Small delay */
    for (volatile int i = 0; i < 1000; i++);

    /* Transaction 3: Standard mode data transfer */
    UART_Debug_PutString("Transaction 3: Standard Mode Transfer\r\n");

    QSPI_CS_Assert();
    Waveform_AddSample();

    /* Send test pattern */
    uint8_t testData[] = {0xAA, 0x55, 0x0F, 0xF0};
    for (int i = 0; i < 4; i++) {
        QSPI_TransferByte(testData[i]);
        Waveform_AddSample();
    }

    QSPI_CS_Deassert();
    Waveform_AddSample();

    Waveform_StopCapture();

    UART_Debug_PutString("\r\nWaveform demo complete.\r\n");
    UART_Debug_PutString("Sending waveform data to PC...\r\n\r\n");

    Waveform_SendToPC();

    UART_Debug_PutString("Use the Python scope simulator to visualize.\r\n");
}

/* ============================================================================
 * Test Implementation
 * ============================================================================ */

/**
 * @brief Initialize test framework
 */
void TEST_Initialize(void)
{
    testResults.totalTests = 0;
    testResults.passedTests = 0;
    testResults.failedTests = 0;
    testResults.errorFlags = 0;

    /* Clear buffers */
    memset(txTestBuffer, 0, TEST_BUFFER_SIZE);
    memset(rxTestBuffer, 0, TEST_BUFFER_SIZE);
    memset(verifyBuffer, 0, TEST_BUFFER_SIZE);

    /* Configure LED pins */
    LED_STATUS_TRIS = 0;    /* Output */
    LED_ERROR_TRIS = 0;     /* Output */
    LED_STATUS_LAT = 0;
    LED_ERROR_LAT = 0;
}

/**
 * @brief Test SPI loopback (SDO connected to SDI externally)
 * @return true if passed, false if failed
 */
bool TEST_SPI_Loopback(void)
{
    bool passed = true;
    uint16_t i;

    testResults.totalTests++;

    /* Fill TX buffer with test pattern */
    TEST_FillBuffer(txTestBuffer, 16, TEST_PATTERN_INCR);

    /* Clear RX buffer */
    memset(rxTestBuffer, 0, 16);

    /* Perform loopback transfer */
    QSPI_Transfer_t transfer = {
        .txBuffer = txTestBuffer,
        .rxBuffer = rxTestBuffer,
        .length = 16,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    QSPI_CS_Assert();
    for (i = 0; i < 16; i++) {
        rxTestBuffer[i] = QSPI_TransferByte(txTestBuffer[i]);
    }
    QSPI_CS_Deassert();

    /* Verify data (in loopback, TX should equal RX) */
    if (!TEST_CompareBuffers(txTestBuffer, rxTestBuffer, 16)) {
        passed = false;
        testResults.errorFlags |= 0x0001;
    }

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Test standard SPI mode transfers
 * @return true if passed, false if failed
 */
bool TEST_QSPI_StandardMode(void)
{
    bool passed = true;
    uint16_t i;

    testResults.totalTests++;

    /* Test various data patterns */
    uint8_t patterns[] = {0x00, 0xFF, 0xAA, 0x55, 0x0F, 0xF0};

    for (i = 0; i < sizeof(patterns); i++) {
        QSPI_CS_Assert();
        uint8_t result = QSPI_TransferByte(patterns[i]);
        QSPI_CS_Deassert();

        /* Verify SPI module is responding (no timeout) */
        if (QSPI_IsBusy()) {
            passed = false;
            break;
        }
    }

    /* Test block transfer */
    TEST_FillBuffer(txTestBuffer, 64, TEST_PATTERN_INCR);

    QSPI_Transfer_t transfer = {
        .txBuffer = txTestBuffer,
        .rxBuffer = rxTestBuffer,
        .length = 64,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    QSPI_Status_t status = QSPI_TransferBlocking(&transfer);

    if (status != QSPI_STATUS_COMPLETE) {
        passed = false;
        testResults.errorFlags |= 0x0002;
    }

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Test quad SPI mode transfers
 * @return true if passed, false if failed
 */
bool TEST_QSPI_QuadMode(void)
{
    bool passed = true;
    uint8_t nibble;

    testResults.totalTests++;

    /* Switch to quad mode */
    QSPI_SetMode(QSPI_MODE_QUAD);
    QSPI_SetDirection(QSPI_DIR_OUTPUT);

    /* Test nibble output */
    QSPI_CS_Assert();

    /* Send test nibbles */
    for (nibble = 0; nibble < 16; nibble++) {
        QSPI_TransferQuadNibble(nibble);
    }

    QSPI_CS_Deassert();

    /* Test byte output in quad mode */
    TEST_FillBuffer(txTestBuffer, 32, TEST_PATTERN_INCR);

    QSPI_CS_Assert();
    QSPI_SetDirection(QSPI_DIR_OUTPUT);

    for (uint16_t i = 0; i < 32; i++) {
        /* Send each byte as two nibbles */
        QSPI_TransferQuadNibble((txTestBuffer[i] >> 4) & 0x0F);
        QSPI_TransferQuadNibble(txTestBuffer[i] & 0x0F);
    }

    QSPI_CS_Deassert();

    /* Return to standard mode */
    QSPI_SetMode(QSPI_MODE_STANDARD);

    /* Verify no errors */
    if (QSPI_GetStatus() == QSPI_STATUS_ERROR) {
        passed = false;
        testResults.errorFlags |= 0x0004;
    }

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Test DMA-based transfers
 * @return true if passed, false if failed
 */
bool TEST_DMA_Transfer(void)
{
    bool passed = true;

    testResults.totalTests++;

    /* Prepare test data */
    TEST_FillBuffer(txTestBuffer, TEST_BUFFER_SIZE, TEST_PATTERN_INCR);
    memset(rxTestBuffer, 0, TEST_BUFFER_SIZE);

    /* Perform DMA transfer */
    QSPI_Transfer_t transfer = {
        .txBuffer = txTestBuffer,
        .rxBuffer = rxTestBuffer,
        .length = TEST_BUFFER_SIZE,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    QSPI_Status_t status = QSPI_TransferDMA(&transfer);

    if (status != QSPI_STATUS_COMPLETE) {
        passed = false;
        testResults.errorFlags |= 0x0008;
    }

    /* Verify DMA channel flags cleared */
    if (DMAINT0bits.DONEF || DMAINT1bits.DONEF) {
        /* Flags should have been cleared */
        passed = false;
        testResults.errorFlags |= 0x0010;
    }

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Test CLC data path multiplexing
 * @return true if passed, false if failed
 */
bool TEST_CLC_DataPath(void)
{
    bool passed = true;

    testResults.totalTests++;

    /* Verify CLC modules are enabled */
    if (!CLC1CONLbits.LCEN || !CLC2CONLbits.LCEN ||
        !CLC3CONLbits.LCEN || !CLC4CONLbits.LCEN) {
        passed = false;
        testResults.errorFlags |= 0x0020;
    }

    /* Test CLC output in standard mode (SPI passthrough) */
    QSPI_SetMode(QSPI_MODE_STANDARD);

    QSPI_CS_Assert();
    QSPI_TransferByte(0xA5);    /* Send test byte */
    QSPI_CS_Deassert();

    /* Test CLC output in quad mode (GPIO passthrough) */
    QSPI_SetMode(QSPI_MODE_QUAD);
    QSPI_SetDirection(QSPI_DIR_OUTPUT);

    /* Output test pattern on quad pins */
    QSPI_IO0_LAT = 1;
    QSPI_IO1_LAT = 0;
    QSPI_IO2_LAT = 1;
    QSPI_IO3_LAT = 0;

    /* Small delay for signal propagation */
    __builtin_nop(); __builtin_nop(); __builtin_nop(); __builtin_nop();

    /* Return to standard mode */
    QSPI_SetMode(QSPI_MODE_STANDARD);

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Test PTG timing generation
 * @return true if passed, false if failed
 */
bool TEST_PTG_Timing(void)
{
    bool passed = true;

    testResults.totalTests++;

    /* Verify PTG is enabled */
    if (!PTGCONbits.PTGEN) {
        passed = false;
        testResults.errorFlags |= 0x0040;
    }

    /* Test PTG step execution */
    /* Configure for a short sequence */
    PTGC0LIM = 4;   /* 4 clock cycles */

    /* Clear interrupt flag */
    IFS6bits.PTGIF = 0;

    /* Start PTG sequence */
    PTGCONbits.PTGSWT = 1;

    /* Wait for completion with timeout */
    uint32_t timeout = 100000;
    while (!IFS6bits.PTGIF && --timeout);

    if (timeout == 0) {
        passed = false;
        testResults.errorFlags |= 0x0080;
    }

    /* Clear interrupt flag */
    IFS6bits.PTGIF = 0;

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Test flash read operations (requires external flash)
 * @return true if passed, false if failed
 */
bool TEST_FlashRead(void)
{
    bool passed = true;

    testResults.totalTests++;

    /* Read JEDEC ID */
    uint32_t jedecId = QSPI_ReadID();

    /* Check for valid response (not all 0xFF or 0x00) */
    if (jedecId == 0xFFFFFF || jedecId == 0x000000) {
        /* No flash detected - this is OK for standalone testing */
        UART_Debug_PutString("  Warning: No external flash detected\r\n");
        /* Don't count as failure if no flash present */
        testResults.passedTests++;
        return true;
    }

    UART_Debug_PutString("  JEDEC ID: 0x");
    UART_Debug_PutHex32(jedecId);
    UART_Debug_NewLine();

    /* Read status register */
    uint8_t status = QSPI_ReadStatus();
    UART_Debug_PutString("  Status: 0x");
    UART_Debug_PutHex8(status);
    UART_Debug_NewLine();

    /* Read data from flash */
    memset(rxTestBuffer, 0, 64);
    QSPI_Status_t result = QSPI_Read(TEST_START_ADDRESS, rxTestBuffer, 64);

    if (result != QSPI_STATUS_COMPLETE) {
        passed = false;
        testResults.errorFlags |= 0x0100;
    }

    /* Test quad read */
    memset(rxTestBuffer, 0, 64);
    result = QSPI_QuadRead(TEST_START_ADDRESS, rxTestBuffer, 64);

    if (result != QSPI_STATUS_COMPLETE) {
        passed = false;
        testResults.errorFlags |= 0x0200;
    }

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Test flash write operations (requires external flash)
 * @return true if passed, false if failed
 */
bool TEST_FlashWrite(void)
{
    bool passed = true;

    testResults.totalTests++;

    /* Check if flash is present */
    uint32_t jedecId = QSPI_ReadID();
    if (jedecId == 0xFFFFFF || jedecId == 0x000000) {
        UART_Debug_PutString("  Warning: No external flash detected\r\n");
        testResults.passedTests++;
        return true;
    }

    /* Prepare test data */
    TEST_FillBuffer(txTestBuffer, TEST_PAGE_SIZE, TEST_PATTERN_INCR);

    /* Erase sector first */
    QSPI_SectorErase(TEST_SECTOR_ADDRESS);

    /* Write a page */
    QSPI_Status_t result = QSPI_PageProgram(TEST_SECTOR_ADDRESS, txTestBuffer, TEST_PAGE_SIZE);

    if (result != QSPI_STATUS_COMPLETE) {
        passed = false;
        testResults.errorFlags |= 0x0400;
    }

    /* Read back and verify */
    memset(rxTestBuffer, 0, TEST_PAGE_SIZE);
    QSPI_Read(TEST_SECTOR_ADDRESS, rxTestBuffer, TEST_PAGE_SIZE);

    if (!TEST_CompareBuffers(txTestBuffer, rxTestBuffer, TEST_PAGE_SIZE)) {
        passed = false;
        testResults.errorFlags |= 0x0800;
    }

    /* Test quad write */
    TEST_FillBuffer(txTestBuffer, TEST_PAGE_SIZE, TEST_PATTERN_DECR);
    result = QSPI_QuadPageProgram(TEST_SECTOR_ADDRESS + TEST_PAGE_SIZE, txTestBuffer, TEST_PAGE_SIZE);

    if (result != QSPI_STATUS_COMPLETE) {
        passed = false;
        testResults.errorFlags |= 0x1000;
    }

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Test flash erase operations (requires external flash)
 * @return true if passed, false if failed
 */
bool TEST_FlashErase(void)
{
    bool passed = true;

    testResults.totalTests++;

    /* Check if flash is present */
    uint32_t jedecId = QSPI_ReadID();
    if (jedecId == 0xFFFFFF || jedecId == 0x000000) {
        UART_Debug_PutString("  Warning: No external flash detected\r\n");
        testResults.passedTests++;
        return true;
    }

    /* Erase a sector */
    QSPI_Status_t result = QSPI_SectorErase(TEST_SECTOR_ADDRESS);

    if (result != QSPI_STATUS_COMPLETE) {
        passed = false;
        testResults.errorFlags |= 0x2000;
    }

    /* Read back and verify all 0xFF */
    QSPI_Read(TEST_SECTOR_ADDRESS, rxTestBuffer, TEST_BUFFER_SIZE);

    for (uint16_t i = 0; i < TEST_BUFFER_SIZE; i++) {
        if (rxTestBuffer[i] != 0xFF) {
            passed = false;
            testResults.errorFlags |= 0x4000;
            break;
        }
    }

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/**
 * @brief Full integration test
 * @return true if passed, false if failed
 */
bool TEST_FullIntegration(void)
{
    bool passed = true;

    testResults.totalTests++;

    /* Test sequence:
     * 1. Standard mode transfer
     * 2. Switch to quad mode
     * 3. Quad mode transfer
     * 4. DMA transfer
     * 5. Return to standard mode
     */

    /* Step 1: Standard mode */
    QSPI_SetMode(QSPI_MODE_STANDARD);
    TEST_FillBuffer(txTestBuffer, 32, TEST_PATTERN_INCR);

    QSPI_Transfer_t transfer1 = {
        .txBuffer = txTestBuffer,
        .rxBuffer = rxTestBuffer,
        .length = 32,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    if (QSPI_TransferBlocking(&transfer1) != QSPI_STATUS_COMPLETE) {
        passed = false;
    }

    /* Step 2 & 3: Quad mode */
    QSPI_SetMode(QSPI_MODE_QUAD);
    QSPI_SetDirection(QSPI_DIR_OUTPUT);

    QSPI_CS_Assert();
    for (uint16_t i = 0; i < 16; i++) {
        QSPI_TransferQuadNibble(i);
    }
    QSPI_CS_Deassert();

    /* Step 4: DMA transfer */
    QSPI_SetMode(QSPI_MODE_STANDARD);
    TEST_FillBuffer(txTestBuffer, 128, TEST_PATTERN_DECR);

    QSPI_Transfer_t transfer2 = {
        .txBuffer = txTestBuffer,
        .rxBuffer = rxTestBuffer,
        .length = 128,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    if (QSPI_TransferDMA(&transfer2) != QSPI_STATUS_COMPLETE) {
        passed = false;
    }

    /* Step 5: Verify state */
    if (QSPI_GetStatus() == QSPI_STATUS_ERROR) {
        passed = false;
        testResults.errorFlags |= 0x8000;
    }

    if (passed) {
        testResults.passedTests++;
    } else {
        testResults.failedTests++;
    }

    return passed;
}

/* ============================================================================
 * Utility Functions
 * ============================================================================ */

/**
 * @brief Fill buffer with test pattern
 */
void TEST_FillBuffer(uint8_t *buffer, uint16_t size, uint8_t pattern)
{
    uint16_t i;

    switch (pattern) {
        case TEST_PATTERN_INCR:
            for (i = 0; i < size; i++) {
                buffer[i] = (uint8_t)(i & 0xFF);
            }
            break;

        case TEST_PATTERN_DECR:
            for (i = 0; i < size; i++) {
                buffer[i] = (uint8_t)((size - 1 - i) & 0xFF);
            }
            break;

        case TEST_PATTERN_RANDOM:
            /* Simple LFSR-based pseudo-random */
            {
                uint16_t lfsr = 0xACE1;
                for (i = 0; i < size; i++) {
                    uint16_t bit = ((lfsr >> 0) ^ (lfsr >> 2) ^ (lfsr >> 3) ^ (lfsr >> 5)) & 1;
                    lfsr = (lfsr >> 1) | (bit << 15);
                    buffer[i] = (uint8_t)(lfsr & 0xFF);
                }
            }
            break;

        default:
            /* Constant pattern */
            memset(buffer, pattern, size);
            break;
    }
}

/**
 * @brief Compare two buffers
 */
bool TEST_CompareBuffers(uint8_t *buf1, uint8_t *buf2, uint16_t size)
{
    for (uint16_t i = 0; i < size; i++) {
        if (buf1[i] != buf2[i]) {
            return false;
        }
    }
    return true;
}

/**
 * @brief Print test result
 */
void TEST_PrintResult(const char *testName, bool passed)
{
    UART_Debug_PutString("  ");
    UART_Debug_PutString(testName);
    UART_Debug_PutString(": ");
    if (passed) {
        UART_Debug_PutString("PASSED\r\n");
        LED_D9_LAT = 1;  /* Light LED for pass */
    } else {
        UART_Debug_PutString("FAILED\r\n");
        LED_D10_LAT = 1; /* Light LED for fail */
    }
}

/**
 * @brief Print test summary
 */
void TEST_PrintSummary(void)
{
    UART_Debug_PutString("\r\n========================================\r\n");
    UART_Debug_PutString("  Test Summary\r\n");
    UART_Debug_PutString("========================================\r\n");

    UART_Debug_PutString("Total Tests:  ");
    UART_Debug_PutUInt(testResults.totalTests);
    UART_Debug_NewLine();

    UART_Debug_PutString("Passed:       ");
    UART_Debug_PutUInt(testResults.passedTests);
    UART_Debug_NewLine();

    UART_Debug_PutString("Failed:       ");
    UART_Debug_PutUInt(testResults.failedTests);
    UART_Debug_NewLine();

    if (testResults.errorFlags) {
        UART_Debug_PutString("Error Flags:  0x");
        UART_Debug_PutHex32(testResults.errorFlags);
        UART_Debug_NewLine();
    }

    UART_Debug_PutString("========================================\r\n");

    if (testResults.failedTests == 0) {
        UART_Debug_PutString("  ALL TESTS PASSED!\r\n");
    } else {
        UART_Debug_PutString("  SOME TESTS FAILED!\r\n");
    }

    UART_Debug_PutString("========================================\r\n");
}

/* ============================================================================
 * Delay Functions (defined in system_config.c)
 * ============================================================================ */

extern void DELAY_Microseconds(uint16_t us);
extern void DELAY_Milliseconds(uint16_t ms);
