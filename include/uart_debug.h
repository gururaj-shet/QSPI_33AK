/**
 * @file uart_debug.h
 * @brief UART Debug Output for dsPIC33AK512MPS512 on Explorer 16/32 Board
 *
 * This module provides debug output via UART1 which connects to the
 * USB-UART bridge (MCP2221) on the Explorer 16/32 development board.
 *
 * Board: EV74H48A (dsPIC33AK512MPS512 GP DIM) on EV80L65A (Explorer 16/32)
 */

#ifndef UART_DEBUG_H
#define UART_DEBUG_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdarg.h>

/* ============================================================================
 * UART Configuration for Explorer 16/32
 * ============================================================================ */

/* UART1 is connected to USB-UART bridge on Explorer 16/32 */
#define DEBUG_UART_MODULE       1

/* Default baud rate - adjust as needed */
#define DEBUG_UART_BAUD         115200UL

/* UART Pin Mapping for dsPIC33AK512MPS512 GP DIM on Explorer 16/32 */
/* U1TX: RC1 (RP49) - Pin 49 on 100-pin device */
/* U1RX: RC0 (RP48) - Pin 48 on 100-pin device */
#define UART_TX_TRIS            TRISCbits.TRISC1
#define UART_RX_TRIS            TRISCbits.TRISC0
#define UART_TX_RP              49      /* RP49 = RC1 */
#define UART_RX_RP              48      /* RP48 = RC0 */

/* Alternative UART pins if needed (directly on board header) */
/* U1TX: RF3 (RP99) */
/* U1RX: RF2 (RP98) */
#define UART_TX_ALT_TRIS        TRISFbits.TRISF3
#define UART_RX_ALT_TRIS        TRISFbits.TRISF2
#define UART_TX_ALT_RP          99      /* RP99 = RF3 */
#define UART_RX_ALT_RP          98      /* RP98 = RF2 */

/* Buffer sizes */
#define UART_TX_BUFFER_SIZE     512
#define UART_RX_BUFFER_SIZE     64

/* Debug output enable/disable */
#define DEBUG_ENABLED           1
#define DEBUG_TIMESTAMP         1       /* Include timestamps in output */
#define DEBUG_WAVEFORM_CAPTURE  1       /* Enable waveform capture mode */

/* ============================================================================
 * Debug Message Levels
 * ============================================================================ */

typedef enum {
    DEBUG_LEVEL_ERROR   = 0,    /* Error messages only */
    DEBUG_LEVEL_WARN    = 1,    /* Warnings and errors */
    DEBUG_LEVEL_INFO    = 2,    /* Informational messages */
    DEBUG_LEVEL_DEBUG   = 3,    /* Debug messages */
    DEBUG_LEVEL_TRACE   = 4     /* Detailed trace messages */
} DebugLevel_t;

/* Current debug level - set at compile time or runtime */
#ifndef DEBUG_LEVEL
#define DEBUG_LEVEL             DEBUG_LEVEL_INFO
#endif

/* ============================================================================
 * Waveform Capture Structure (for PC visualization)
 * ============================================================================ */

/* Maximum capture points */
#define WAVEFORM_MAX_SAMPLES    1024

/* Waveform sample structure */
typedef struct {
    uint32_t timestamp;         /* Timestamp in microseconds */
    uint8_t io0 : 1;           /* IO0 state */
    uint8_t io1 : 1;           /* IO1 state */
    uint8_t io2 : 1;           /* IO2 state */
    uint8_t io3 : 1;           /* IO3 state */
    uint8_t clk : 1;           /* Clock state */
    uint8_t cs  : 1;           /* Chip select state */
    uint8_t reserved : 2;
} WaveformSample_t;

/* Waveform capture buffer */
typedef struct {
    WaveformSample_t samples[WAVEFORM_MAX_SAMPLES];
    uint16_t writeIndex;
    uint16_t sampleCount;
    bool capturing;
    uint32_t startTime;
} WaveformCapture_t;

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/* Initialization */
void UART_Debug_Initialize(uint32_t baudRate);
void UART_Debug_SetLevel(DebugLevel_t level);

/* Basic output functions */
void UART_Debug_PutChar(char c);
void UART_Debug_PutString(const char *str);
void UART_Debug_PutHex8(uint8_t value);
void UART_Debug_PutHex16(uint16_t value);
void UART_Debug_PutHex32(uint32_t value);
void UART_Debug_PutInt(int32_t value);
void UART_Debug_PutUInt(uint32_t value);
void UART_Debug_NewLine(void);

/* Formatted output (printf-style) */
void UART_Debug_Printf(const char *format, ...);

/* Level-based debug macros */
#if DEBUG_ENABLED
    #define DEBUG_ERROR(...)    if (DEBUG_LEVEL >= DEBUG_LEVEL_ERROR) { UART_Debug_Printf("[ERR] " __VA_ARGS__); }
    #define DEBUG_WARN(...)     if (DEBUG_LEVEL >= DEBUG_LEVEL_WARN)  { UART_Debug_Printf("[WRN] " __VA_ARGS__); }
    #define DEBUG_INFO(...)     if (DEBUG_LEVEL >= DEBUG_LEVEL_INFO)  { UART_Debug_Printf("[INF] " __VA_ARGS__); }
    #define DEBUG_DBG(...)      if (DEBUG_LEVEL >= DEBUG_LEVEL_DEBUG) { UART_Debug_Printf("[DBG] " __VA_ARGS__); }
    #define DEBUG_TRACE(...)    if (DEBUG_LEVEL >= DEBUG_LEVEL_TRACE) { UART_Debug_Printf("[TRC] " __VA_ARGS__); }
#else
    #define DEBUG_ERROR(...)
    #define DEBUG_WARN(...)
    #define DEBUG_INFO(...)
    #define DEBUG_DBG(...)
    #define DEBUG_TRACE(...)
#endif

/* Hex dump functions */
void UART_Debug_HexDump(const uint8_t *data, uint16_t length);
void UART_Debug_HexDumpAddr(uint32_t address, const uint8_t *data, uint16_t length);

/* Waveform capture functions (for PC visualization) */
void Waveform_StartCapture(void);
void Waveform_StopCapture(void);
void Waveform_AddSample(void);
void Waveform_SendToPC(void);
void Waveform_Clear(void);

/* Protocol decoder output (for PC GUI) */
void UART_Debug_SendSPIFrame(uint8_t *txData, uint8_t *rxData, uint16_t length);
void UART_Debug_SendQSPIFrame(uint8_t cmd, uint32_t addr, uint8_t *data, uint16_t length, bool isRead);

/* Timing functions */
uint32_t UART_Debug_GetTimestamp(void);
void UART_Debug_PrintTimestamp(void);

#endif /* UART_DEBUG_H */
