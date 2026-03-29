/**
 * @file main.c
 * @brief QSPI Emulation Demo for dsPIC33AK512MPS512
 *
 * Demonstrates QSPI emulation on Explorer 16/32 development board
 * with dsPIC33AK512MPS512 GP DIM.
 *
 * Hardware:
 * - Explorer 16/32 Development Board (EV80L65A)
 * - dsPIC33AK512MPS512 GP DIM (EV74H48A)
 * - USB-UART for debug output (115200 baud)
 * - QSPI signals on Port B (RB0-RB5)
 *
 * QSPI Pin Mapping:
 * - RB0: IO0 (MOSI)
 * - RB1: IO1 (MISO)
 * - RB2: IO2
 * - RB3: IO3
 * - RB4: CLK
 * - RB5: CS (active low)
 *
 * LED Indicators:
 * - D3 (RA0): Status - toggles during operation
 * - D4 (RA1): Error indicator
 */

#include "mcc_generated_files/system/system.h"
#include "mcc_generated_files/qspi/qspi_emu.h"
#include <xc.h>

/* ============================================================================
 * Test Functions
 * ============================================================================ */

/**
 * @brief Run QSPI demonstration tests
 */
static void RunQSPIDemo(void)
{
    uint8_t testBuffer[16];
    uint8_t mfgId;
    uint16_t devId;

    UART1_WriteString("\r\n");
    UART1_WriteString("========================================\r\n");
    UART1_WriteString("       QSPI Emulation Demo\r\n");
    UART1_WriteString("========================================\r\n");

    /* Initialize QSPI */
    QSPI_Initialize();

    /* Run self-test */
    QSPI_SelfTest();

    /* Read JEDEC ID */
    UART1_WriteString("\r\n--- Reading JEDEC ID ---\r\n");
    if (QSPI_ReadJEDECID(&mfgId, &devId))
    {
        UART1_WriteString("Manufacturer ID: 0x");
        UART1_PrintHex(mfgId, 2);
        UART1_WriteString("\r\n");

        UART1_WriteString("Device ID: 0x");
        UART1_PrintHex(devId, 4);
        UART1_WriteString("\r\n");

        /* Identify common flash manufacturers */
        switch (mfgId)
        {
            case 0xEF:
                UART1_WriteString("Manufacturer: Winbond\r\n");
                break;
            case 0xC2:
                UART1_WriteString("Manufacturer: Macronix\r\n");
                break;
            case 0x20:
                UART1_WriteString("Manufacturer: Micron/Numonyx\r\n");
                break;
            case 0x01:
                UART1_WriteString("Manufacturer: Spansion/Cypress\r\n");
                break;
            case 0xBF:
                UART1_WriteString("Manufacturer: SST/Microchip\r\n");
                break;
            case 0x00:
            case 0xFF:
                UART1_WriteString("Note: No flash detected or not connected\r\n");
                break;
            default:
                UART1_WriteString("Manufacturer: Unknown\r\n");
                break;
        }
    }

    /* Read Status Register */
    UART1_WriteString("\r\n--- Reading Status Register ---\r\n");
    {
        uint8_t status = QSPI_ReadStatus();
        UART1_WriteString("Status: 0x");
        UART1_PrintHex(status, 2);
        UART1_WriteString("\r\n");

        UART1_WriteString("  WIP (Write In Progress): ");
        UART1_WriteString((status & 0x01) ? "Yes" : "No");
        UART1_WriteString("\r\n");

        UART1_WriteString("  WEL (Write Enable Latch): ");
        UART1_WriteString((status & 0x02) ? "Yes" : "No");
        UART1_WriteString("\r\n");
    }

    /* Test Standard SPI Read */
    UART1_WriteString("\r\n--- Standard SPI Read Test ---\r\n");
    UART1_WriteString("Reading 16 bytes from address 0x000000...\r\n");

    if (QSPI_Read(0x000000, testBuffer, 16))
    {
        UART1_HexDump(0x000000, testBuffer, 16);
    }

    /* Test Fast Read */
    UART1_WriteString("\r\n--- Fast Read Test ---\r\n");
    UART1_WriteString("Fast reading 16 bytes from address 0x000000...\r\n");

    if (QSPI_FastRead(0x000000, testBuffer, 16))
    {
        UART1_HexDump(0x000000, testBuffer, 16);
    }

    /* Test Quad Read */
    UART1_WriteString("\r\n--- Quad Read Test ---\r\n");
    UART1_WriteString("Quad reading 16 bytes from address 0x000000...\r\n");

    if (QSPI_QuadRead(0x000000, testBuffer, 16))
    {
        UART1_HexDump(0x000000, testBuffer, 16);
    }

    /* Test pattern generation for scope viewing */
    UART1_WriteString("\r\n--- Generating Test Patterns for Scope ---\r\n");
    UART1_WriteString("Sending patterns: 0xAA, 0x55, 0xF0, 0x0F...\r\n");

    QSPI_ChipSelect_Assert();
    QSPI_TransferByte(0xAA);    /* 10101010 */
    QSPI_TransferByte(0x55);    /* 01010101 */
    QSPI_TransferByte(0xF0);    /* 11110000 */
    QSPI_TransferByte(0x0F);    /* 00001111 */
    QSPI_ChipSelect_Deassert();

    UART1_WriteString("Pattern sent. Check scope for waveforms.\r\n");

    /* Print statistics */
    QSPI_PrintDebugInfo();

    UART1_WriteString("\r\n========================================\r\n");
    UART1_WriteString("       Demo Complete\r\n");
    UART1_WriteString("========================================\r\n");
}

/**
 * @brief Continuous pattern generation for scope viewing
 */
static void RunScopePatternGenerator(void)
{
    uint8_t pattern = 0;

    UART1_WriteString("\r\nGenerating continuous patterns for scope...\r\n");
    UART1_WriteString("Press any key to stop.\r\n\r\n");

    while (!UART1_IsRxReady())
    {
        /* Generate pattern */
        QSPI_ChipSelect_Assert();

        /* Send incrementing pattern */
        QSPI_TransferByte(pattern);
        pattern++;

        /* Send alternating patterns */
        QSPI_TransferByte(0xAA);
        QSPI_TransferByte(0x55);

        QSPI_ChipSelect_Deassert();

        /* Toggle status LED */
        LED_D3_Toggle();

        /* Small delay between bursts */
        SYSTEM_DelayMs(100);
    }

    /* Clear received character */
    UART1_Read();

    UART1_WriteString("Pattern generation stopped.\r\n");
}

/**
 * @brief Interactive command menu
 */
static void ProcessCommand(char cmd)
{
    switch (cmd)
    {
        case '1':
            RunQSPIDemo();
            break;

        case '2':
            UART1_WriteString("Running QSPI self-test...\r\n");
            QSPI_SelfTest();
            break;

        case '3':
            UART1_WriteString("Reading JEDEC ID...\r\n");
            {
                uint8_t mfgId;
                uint16_t devId;
                QSPI_ReadJEDECID(&mfgId, &devId);
            }
            break;

        case '4':
            UART1_WriteString("Reading status register...\r\n");
            {
                uint8_t status = QSPI_ReadStatus();
                UART1_WriteString("Status: 0x");
                UART1_PrintHex(status, 2);
                UART1_WriteString("\r\n");
            }
            break;

        case '5':
            RunScopePatternGenerator();
            break;

        case '6':
            QSPI_PrintDebugInfo();
            break;

        case 'r':
        case 'R':
            UART1_WriteString("Resetting...\r\n");
            SYSTEM_DelayMs(100);
            SYSTEM_Reset();
            break;

        case '?':
        case 'h':
        case 'H':
        default:
            UART1_WriteString("\r\n");
            UART1_WriteString("=== QSPI Demo Menu ===\r\n");
            UART1_WriteString("1 - Run full QSPI demo\r\n");
            UART1_WriteString("2 - Run self-test\r\n");
            UART1_WriteString("3 - Read JEDEC ID\r\n");
            UART1_WriteString("4 - Read status register\r\n");
            UART1_WriteString("5 - Generate scope patterns\r\n");
            UART1_WriteString("6 - Print debug info\r\n");
            UART1_WriteString("R - Reset system\r\n");
            UART1_WriteString("? - Show this menu\r\n");
            UART1_WriteString("======================\r\n");
            break;
    }
}

/* ============================================================================
 * Main Function
 * ============================================================================ */

int main(void)
{
    /* Initialize system */
    SYSTEM_Initialize();

    /* Initialize QSPI */
    QSPI_Initialize();

    /* Initial LED state */
    LED_D3_SetLow();    /* Status LED off */
    LED_D4_SetLow();    /* Error LED off */

    /* Print welcome message */
    UART1_WriteString("\r\n");
    UART1_WriteString("========================================\r\n");
    UART1_WriteString("  dsPIC33AK512MPS512 QSPI Emulation\r\n");
    UART1_WriteString("  Explorer 16/32 Development Board\r\n");
    UART1_WriteString("========================================\r\n");
    UART1_WriteString("\r\n");
    UART1_WriteString("Press '?' for command menu\r\n");
    UART1_WriteString("\r\n");

    /* Run initial demo */
    RunQSPIDemo();

    /* Main loop */
    while (1)
    {
        /* Check for UART input */
        if (UART1_IsRxReady())
        {
            char cmd = UART1_Read();
            UART1_Write(cmd);   /* Echo */
            UART1_WriteString("\r\n");
            ProcessCommand(cmd);
        }

        /* Toggle status LED periodically */
        LED_D3_Toggle();
        SYSTEM_DelayMs(500);
    }

    return 0;
}
