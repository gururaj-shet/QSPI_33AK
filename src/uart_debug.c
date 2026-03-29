/**
 * @file uart_debug.c
 * @brief UART Debug Output Implementation
 *
 * Provides debug output via UART1 on Explorer 16/32 board.
 * Includes waveform capture functionality for PC-based visualization.
 */

#include "uart_debug.h"
#include "system_config.h"
#include "qspi_emulation.h"
#include <string.h>
#include <stdio.h>

/* ============================================================================
 * Static Variables
 * ============================================================================ */

/* Current debug level */
static DebugLevel_t currentDebugLevel = DEBUG_LEVEL_INFO;

/* Waveform capture buffer */
#if DEBUG_WAVEFORM_CAPTURE
static WaveformCapture_t waveformCapture;
#endif

/* Timer for timestamps (using Timer1) */
static volatile uint32_t systemTickMs = 0;
static volatile uint32_t systemTickUs = 0;

/* TX buffer for non-blocking output */
static char txBuffer[UART_TX_BUFFER_SIZE];
static volatile uint16_t txHead = 0;
static volatile uint16_t txTail = 0;

/* ============================================================================
 * UART Initialization
 * ============================================================================ */

/**
 * @brief Initialize UART1 for debug output
 * @param baudRate Desired baud rate (default 115200)
 */
void UART_Debug_Initialize(uint32_t baudRate)
{
    /* Disable UART1 for configuration */
    U1MODEbits.UARTEN = 0;

    /* Configure UART1 pins */
    UART_TX_TRIS = 0;   /* TX as output */
    UART_RX_TRIS = 1;   /* RX as input */

    /* Unlock PPS */
    __builtin_write_RPCON(0x0000);

    /* Map UART1 TX to RP49 (RC1) */
    RPOR12bits.RP49R = 0b000001;    /* U1TX function */

    /* Map UART1 RX from RP48 (RC0) */
    RPINR18bits.U1RXR = 48;         /* U1RX input from RP48 */

    /* Lock PPS */
    __builtin_write_RPCON(0x0800);

    /* Configure UART1 mode
     * - 8-bit data, no parity, 1 stop bit
     * - High-speed baud rate (BRG generates 4 clocks per bit)
     */
    U1MODE = 0x0000;
    U1MODEbits.BRGH = 1;            /* High-speed mode */
    U1MODEbits.PDSEL = 0b00;        /* 8-bit, no parity */
    U1MODEbits.STSEL = 0;           /* 1 stop bit */

    /* Calculate baud rate
     * BRGH = 1: Baud = Fp / (4 * (BRG + 1))
     * BRG = (Fp / (4 * Baud)) - 1
     */
    uint32_t brg = (FCY / (4 * baudRate)) - 1;
    if (brg > 0xFFFF) brg = 0xFFFF;
    U1BRG = (uint16_t)brg;

    /* Configure UART1 status/control */
    U1STA = 0x0000;
    U1STAbits.UTXEN = 1;            /* Enable TX */
    U1STAbits.URXEN = 1;            /* Enable RX */

    /* Enable UART1 TX interrupt (for buffered output) */
    IFS0bits.U1TXIF = 0;            /* Clear TX interrupt flag */
    IEC0bits.U1TXIE = 0;            /* Disable TX interrupt initially */

    /* Enable UART1 */
    U1MODEbits.UARTEN = 1;

    /* Initialize Timer1 for timestamps */
    T1CON = 0x0000;
    T1CONbits.TCKPS = 0b01;         /* 1:8 prescaler */
    PR1 = (FCY / 8 / 1000) - 1;     /* 1ms period */
    IFS0bits.T1IF = 0;
    IEC0bits.T1IE = 1;              /* Enable Timer1 interrupt */
    T1CONbits.TON = 1;              /* Start Timer1 */

    /* Initialize waveform capture */
#if DEBUG_WAVEFORM_CAPTURE
    Waveform_Clear();
#endif

    /* Clear TX buffer */
    txHead = 0;
    txTail = 0;

    /* Print startup message */
    UART_Debug_PutString("\r\n\r\n");
    UART_Debug_PutString("=====================================\r\n");
    UART_Debug_PutString(" dsPIC33AK512MPS512 QSPI Emulation\r\n");
    UART_Debug_PutString(" Debug Console Ready\r\n");
    UART_Debug_PutString(" Board: Explorer 16/32 + GP DIM\r\n");
    UART_Debug_PutString(" Baud: ");
    UART_Debug_PutUInt(baudRate);
    UART_Debug_PutString("\r\n");
    UART_Debug_PutString("=====================================\r\n\r\n");
}

/**
 * @brief Set the current debug output level
 * @param level New debug level
 */
void UART_Debug_SetLevel(DebugLevel_t level)
{
    currentDebugLevel = level;
}

/* ============================================================================
 * Basic Output Functions
 * ============================================================================ */

/**
 * @brief Output a single character (blocking)
 * @param c Character to output
 */
void UART_Debug_PutChar(char c)
{
    /* Wait for TX buffer to be ready */
    while (U1STAbits.UTXBF);

    /* Send character */
    U1TXREG = c;
}

/**
 * @brief Output a null-terminated string
 * @param str String to output
 */
void UART_Debug_PutString(const char *str)
{
    while (*str) {
        UART_Debug_PutChar(*str++);
    }
}

/**
 * @brief Output an 8-bit value as hex
 * @param value Value to output
 */
void UART_Debug_PutHex8(uint8_t value)
{
    static const char hexChars[] = "0123456789ABCDEF";
    UART_Debug_PutChar(hexChars[(value >> 4) & 0x0F]);
    UART_Debug_PutChar(hexChars[value & 0x0F]);
}

/**
 * @brief Output a 16-bit value as hex
 * @param value Value to output
 */
void UART_Debug_PutHex16(uint16_t value)
{
    UART_Debug_PutHex8((value >> 8) & 0xFF);
    UART_Debug_PutHex8(value & 0xFF);
}

/**
 * @brief Output a 32-bit value as hex
 * @param value Value to output
 */
void UART_Debug_PutHex32(uint32_t value)
{
    UART_Debug_PutHex16((value >> 16) & 0xFFFF);
    UART_Debug_PutHex16(value & 0xFFFF);
}

/**
 * @brief Output a signed integer as decimal
 * @param value Value to output
 */
void UART_Debug_PutInt(int32_t value)
{
    char buffer[12];
    int i = 0;
    bool negative = false;

    if (value < 0) {
        negative = true;
        value = -value;
    }

    if (value == 0) {
        UART_Debug_PutChar('0');
        return;
    }

    while (value > 0) {
        buffer[i++] = '0' + (value % 10);
        value /= 10;
    }

    if (negative) {
        UART_Debug_PutChar('-');
    }

    while (i > 0) {
        UART_Debug_PutChar(buffer[--i]);
    }
}

/**
 * @brief Output an unsigned integer as decimal
 * @param value Value to output
 */
void UART_Debug_PutUInt(uint32_t value)
{
    char buffer[12];
    int i = 0;

    if (value == 0) {
        UART_Debug_PutChar('0');
        return;
    }

    while (value > 0) {
        buffer[i++] = '0' + (value % 10);
        value /= 10;
    }

    while (i > 0) {
        UART_Debug_PutChar(buffer[--i]);
    }
}

/**
 * @brief Output a newline sequence
 */
void UART_Debug_NewLine(void)
{
    UART_Debug_PutString("\r\n");
}

/* ============================================================================
 * Formatted Output
 * ============================================================================ */

/**
 * @brief Printf-style formatted output
 * @param format Format string
 * @param ... Variable arguments
 */
void UART_Debug_Printf(const char *format, ...)
{
    char buffer[256];
    va_list args;

    va_start(args, format);
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);

#if DEBUG_TIMESTAMP
    UART_Debug_PrintTimestamp();
#endif

    UART_Debug_PutString(buffer);
}

/* ============================================================================
 * Hex Dump Functions
 * ============================================================================ */

/**
 * @brief Output a hex dump of data
 * @param data Pointer to data
 * @param length Number of bytes
 */
void UART_Debug_HexDump(const uint8_t *data, uint16_t length)
{
    UART_Debug_HexDumpAddr(0, data, length);
}

/**
 * @brief Output a hex dump with address prefix
 * @param address Starting address
 * @param data Pointer to data
 * @param length Number of bytes
 */
void UART_Debug_HexDumpAddr(uint32_t address, const uint8_t *data, uint16_t length)
{
    uint16_t i, j;

    for (i = 0; i < length; i += 16) {
        /* Print address */
        UART_Debug_PutHex32(address + i);
        UART_Debug_PutString(": ");

        /* Print hex values */
        for (j = 0; j < 16; j++) {
            if (i + j < length) {
                UART_Debug_PutHex8(data[i + j]);
                UART_Debug_PutChar(' ');
            } else {
                UART_Debug_PutString("   ");
            }

            if (j == 7) {
                UART_Debug_PutChar(' ');
            }
        }

        UART_Debug_PutString(" |");

        /* Print ASCII representation */
        for (j = 0; j < 16 && (i + j) < length; j++) {
            char c = data[i + j];
            if (c >= 32 && c < 127) {
                UART_Debug_PutChar(c);
            } else {
                UART_Debug_PutChar('.');
            }
        }

        UART_Debug_PutString("|\r\n");
    }
}

/* ============================================================================
 * Waveform Capture Functions
 * ============================================================================ */

#if DEBUG_WAVEFORM_CAPTURE

/**
 * @brief Clear the waveform capture buffer
 */
void Waveform_Clear(void)
{
    waveformCapture.writeIndex = 0;
    waveformCapture.sampleCount = 0;
    waveformCapture.capturing = false;
    waveformCapture.startTime = 0;
}

/**
 * @brief Start capturing waveform data
 */
void Waveform_StartCapture(void)
{
    Waveform_Clear();
    waveformCapture.capturing = true;
    waveformCapture.startTime = UART_Debug_GetTimestamp();

    DEBUG_INFO("Waveform capture started\r\n");
}

/**
 * @brief Stop capturing waveform data
 */
void Waveform_StopCapture(void)
{
    waveformCapture.capturing = false;

    DEBUG_INFO("Waveform capture stopped: %d samples\r\n", waveformCapture.sampleCount);
}

/**
 * @brief Add a sample to the waveform capture buffer
 *
 * Call this function at each state change or clock edge to capture
 * the current state of all QSPI signals.
 */
void Waveform_AddSample(void)
{
    if (!waveformCapture.capturing) {
        return;
    }

    if (waveformCapture.writeIndex >= WAVEFORM_MAX_SAMPLES) {
        /* Buffer full - stop capturing */
        waveformCapture.capturing = false;
        return;
    }

    WaveformSample_t *sample = &waveformCapture.samples[waveformCapture.writeIndex];

    /* Capture current pin states */
    sample->timestamp = UART_Debug_GetTimestamp() - waveformCapture.startTime;
    sample->io0 = QSPI_IO0_PORT;
    sample->io1 = QSPI_IO1_PORT;
    sample->io2 = QSPI_IO2_PORT;
    sample->io3 = QSPI_IO3_PORT;
    sample->clk = QSPI_CLK_LAT;
    sample->cs = !QSPI_CS_LAT;  /* Invert so 1 = active */

    waveformCapture.writeIndex++;
    waveformCapture.sampleCount++;
}

/**
 * @brief Send captured waveform data to PC via UART
 *
 * Output format (CSV-compatible for easy import):
 * #WAVEFORM_START
 * TIME_US,CLK,CS,IO0,IO1,IO2,IO3
 * 0,0,0,0,0,0,0
 * 50,1,1,1,0,1,0
 * ...
 * #WAVEFORM_END
 */
void Waveform_SendToPC(void)
{
    uint16_t i;

    /* Send header */
    UART_Debug_PutString("\r\n#WAVEFORM_START\r\n");
    UART_Debug_PutString("TIME_US,CLK,CS,IO0,IO1,IO2,IO3\r\n");

    /* Send samples */
    for (i = 0; i < waveformCapture.sampleCount; i++) {
        WaveformSample_t *s = &waveformCapture.samples[i];

        UART_Debug_PutUInt(s->timestamp);
        UART_Debug_PutChar(',');
        UART_Debug_PutChar('0' + s->clk);
        UART_Debug_PutChar(',');
        UART_Debug_PutChar('0' + s->cs);
        UART_Debug_PutChar(',');
        UART_Debug_PutChar('0' + s->io0);
        UART_Debug_PutChar(',');
        UART_Debug_PutChar('0' + s->io1);
        UART_Debug_PutChar(',');
        UART_Debug_PutChar('0' + s->io2);
        UART_Debug_PutChar(',');
        UART_Debug_PutChar('0' + s->io3);
        UART_Debug_PutString("\r\n");
    }

    /* Send footer */
    UART_Debug_PutString("#WAVEFORM_END\r\n\r\n");

    UART_Debug_Printf("Sent %d waveform samples\r\n", waveformCapture.sampleCount);
}

#endif /* DEBUG_WAVEFORM_CAPTURE */

/* ============================================================================
 * Protocol Decoder Output
 * ============================================================================ */

/**
 * @brief Send SPI frame data to PC for visualization
 * @param txData Transmitted data
 * @param rxData Received data
 * @param length Frame length
 */
void UART_Debug_SendSPIFrame(uint8_t *txData, uint8_t *rxData, uint16_t length)
{
    UART_Debug_PutString("#SPI_FRAME,");
    UART_Debug_PutUInt(length);
    UART_Debug_PutString(",TX:");

    for (uint16_t i = 0; i < length && i < 32; i++) {
        UART_Debug_PutHex8(txData[i]);
        if (i < length - 1 && i < 31) UART_Debug_PutChar(' ');
    }

    if (rxData != NULL) {
        UART_Debug_PutString(",RX:");
        for (uint16_t i = 0; i < length && i < 32; i++) {
            UART_Debug_PutHex8(rxData[i]);
            if (i < length - 1 && i < 31) UART_Debug_PutChar(' ');
        }
    }

    UART_Debug_NewLine();
}

/**
 * @brief Send QSPI frame data to PC for visualization
 * @param cmd Command byte
 * @param addr Address (24-bit)
 * @param data Data buffer
 * @param length Data length
 * @param isRead True for read operations, false for write
 */
void UART_Debug_SendQSPIFrame(uint8_t cmd, uint32_t addr, uint8_t *data, uint16_t length, bool isRead)
{
    /* Decode common commands */
    const char *cmdName;
    switch (cmd) {
        case 0x03: cmdName = "READ"; break;
        case 0x0B: cmdName = "FAST_READ"; break;
        case 0x6B: cmdName = "QUAD_READ"; break;
        case 0xEB: cmdName = "QUAD_IO_READ"; break;
        case 0x02: cmdName = "PAGE_PROG"; break;
        case 0x32: cmdName = "QUAD_PROG"; break;
        case 0x06: cmdName = "WREN"; break;
        case 0x04: cmdName = "WRDI"; break;
        case 0x05: cmdName = "RDSR"; break;
        case 0x9F: cmdName = "RDID"; break;
        case 0x20: cmdName = "SECTOR_ERASE"; break;
        case 0xC7: cmdName = "CHIP_ERASE"; break;
        default:   cmdName = "UNKNOWN"; break;
    }

    UART_Debug_PutString("#QSPI_FRAME,");
    UART_Debug_PutString(cmdName);
    UART_Debug_PutString(",CMD:0x");
    UART_Debug_PutHex8(cmd);
    UART_Debug_PutString(",ADDR:0x");
    UART_Debug_PutHex32(addr);
    UART_Debug_PutString(",LEN:");
    UART_Debug_PutUInt(length);
    UART_Debug_PutString(",");
    UART_Debug_PutString(isRead ? "READ" : "WRITE");

    if (data != NULL && length > 0 && length <= 16) {
        UART_Debug_PutString(",DATA:");
        for (uint16_t i = 0; i < length; i++) {
            UART_Debug_PutHex8(data[i]);
            if (i < length - 1) UART_Debug_PutChar(' ');
        }
    }

    UART_Debug_NewLine();
}

/* ============================================================================
 * Timing Functions
 * ============================================================================ */

/**
 * @brief Get current timestamp in microseconds
 * @return Timestamp value
 */
uint32_t UART_Debug_GetTimestamp(void)
{
    /* Return milliseconds * 1000 + timer count scaled to microseconds */
    uint32_t ms = systemTickMs;
    uint16_t timerCount = TMR1;
    uint32_t us = (timerCount * 1000UL) / PR1;

    return (ms * 1000UL) + us;
}

/**
 * @brief Print current timestamp
 */
void UART_Debug_PrintTimestamp(void)
{
    uint32_t ms = systemTickMs;
    UART_Debug_PutChar('[');
    UART_Debug_PutUInt(ms / 1000);      /* Seconds */
    UART_Debug_PutChar('.');

    /* Print milliseconds with leading zeros */
    uint32_t frac = ms % 1000;
    if (frac < 100) UART_Debug_PutChar('0');
    if (frac < 10) UART_Debug_PutChar('0');
    UART_Debug_PutUInt(frac);

    UART_Debug_PutString("] ");
}

/* ============================================================================
 * Interrupt Handlers
 * ============================================================================ */

/**
 * @brief Timer1 interrupt handler for system tick
 */
void __attribute__((interrupt, auto_psv)) _T1Interrupt(void)
{
    IFS0bits.T1IF = 0;  /* Clear interrupt flag */
    systemTickMs++;
}

/**
 * @brief UART1 TX interrupt handler (for buffered output)
 */
void __attribute__((interrupt, auto_psv)) _U1TXInterrupt(void)
{
    IFS0bits.U1TXIF = 0;  /* Clear interrupt flag */

    /* Send next character from buffer if available */
    while (!U1STAbits.UTXBF && txHead != txTail) {
        U1TXREG = txBuffer[txTail++];
        if (txTail >= UART_TX_BUFFER_SIZE) {
            txTail = 0;
        }
    }

    /* Disable TX interrupt if buffer is empty */
    if (txHead == txTail) {
        IEC0bits.U1TXIE = 0;
    }
}
