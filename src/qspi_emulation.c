/**
 * @file qspi_emulation.c
 * @brief QSPI Emulation Implementation using SPI, DMA, CLC and PTG
 *
 * Architecture Overview:
 * ----------------------
 * This implementation emulates QSPI using the following peripherals:
 *
 * 1. SPI Module: Provides the base clock and serialization logic
 *    - Used in standard mode for command/address phases
 *    - Clock output used as QSPI clock reference
 *
 * 2. DMA: Handles high-speed data transfer to/from buffers
 *    - Channel 0: TX data to SPI/CLC
 *    - Channel 1: RX data from SPI/CLC
 *    - Channel 2: Parallel data for quad mode
 *
 * 3. CLC (Configurable Logic Cell): Data path multiplexing
 *    - CLC1: IO0 output multiplexer (SPI SDO or parallel bit 0)
 *    - CLC2: IO1 output multiplexer (SPI SDI or parallel bit 1)
 *    - CLC3: IO2 output multiplexer (parallel bit 2)
 *    - CLC4: IO3 output multiplexer (parallel bit 3)
 *
 * 4. PTG (Peripheral Trigger Generator): Timing synchronization
 *    - Generates precise timing for quad data shifts
 *    - Synchronizes DMA transfers with clock edges
 *    - Controls CLC switching between modes
 */

#include "qspi_emulation.h"
#include "system_config.h"
#include <string.h>

/* ============================================================================
 * Static Variables
 * ============================================================================ */

/* QSPI Handle */
static QSPI_Handle_t qspiHandle;

/* DMA Buffers - aligned for DMA access */
static uint8_t DMA_BUFFER_ALIGN txDMABuffer[QSPI_DMA_BUFFER_SIZE];
static uint8_t DMA_BUFFER_ALIGN rxDMABuffer[QSPI_DMA_BUFFER_SIZE];

/* Nibble lookup table for quad mode byte-to-nibble conversion */
static const uint8_t nibbleTable[256][2] = {
    {0x0, 0x0}, {0x0, 0x1}, {0x0, 0x2}, {0x0, 0x3}, /* 0x00-0x03 */
    {0x0, 0x4}, {0x0, 0x5}, {0x0, 0x6}, {0x0, 0x7}, /* 0x04-0x07 */
    {0x0, 0x8}, {0x0, 0x9}, {0x0, 0xA}, {0x0, 0xB}, /* 0x08-0x0B */
    {0x0, 0xC}, {0x0, 0xD}, {0x0, 0xE}, {0x0, 0xF}, /* 0x0C-0x0F */
    /* ... Table continues for all 256 entries ... */
    /* High nibble = byte >> 4, Low nibble = byte & 0x0F */
};

/* ============================================================================
 * Initialization Functions
 * ============================================================================ */

/**
 * @brief Initialize the complete QSPI emulation subsystem
 * @param config Pointer to configuration structure
 */
void QSPI_Initialize(QSPI_Config_t *config)
{
    /* Store configuration */
    if (config != NULL) {
        memcpy(&qspiHandle.config, config, sizeof(QSPI_Config_t));
    } else {
        /* Default configuration */
        qspiHandle.config.clockFrequency = QSPI_CLK_FREQ_HZ;
        qspiHandle.config.mode = QSPI_MODE_STANDARD;
        qspiHandle.config.dmaEnabled = true;
        qspiHandle.config.clcEnabled = true;
        qspiHandle.config.ptgEnabled = true;
    }

    /* Initialize status */
    qspiHandle.status = QSPI_STATUS_IDLE;
    qspiHandle.txCount = 0;
    qspiHandle.rxCount = 0;
    qspiHandle.currentTransfer = NULL;

    /* Initialize GPIO pins */
    QSPI_GPIO_Initialize();

    /* Initialize SPI module */
    QSPI_SPI_Initialize(qspiHandle.config.clockFrequency);

    /* Initialize DMA if enabled */
    if (qspiHandle.config.dmaEnabled) {
        QSPI_DMA_Initialize();
    }

    /* Initialize CLC if enabled */
    if (qspiHandle.config.clcEnabled) {
        QSPI_CLC_Initialize();
    }

    /* Initialize PTG if enabled */
    if (qspiHandle.config.ptgEnabled) {
        QSPI_PTG_Initialize();
    }

    /* Deassert chip select */
    QSPI_CS_Deassert();
}

/**
 * @brief Initialize GPIO pins for QSPI emulation
 */
void QSPI_GPIO_Initialize(void)
{
    /* Configure QSPI data pins as outputs initially */
    QSPI_IO0_TRIS = 0;  /* Output */
    QSPI_IO1_TRIS = 0;  /* Output */
    QSPI_IO2_TRIS = 0;  /* Output */
    QSPI_IO3_TRIS = 0;  /* Output */

    /* Configure clock as output */
    QSPI_CLK_TRIS = 0;

    /* Configure chip select as output */
    QSPI_CS_TRIS = 0;

    /* Set initial states - all low, CS high (deasserted) */
    QSPI_IO0_LAT = 0;
    QSPI_IO1_LAT = 0;
    QSPI_IO2_LAT = 0;
    QSPI_IO3_LAT = 0;
    QSPI_CLK_LAT = 0;
    QSPI_CS_LAT = 1;    /* CS is active low */

    /* Configure analog/digital selection - all digital */
    ANSELBbits.ANSELB0 = 0;
    ANSELBbits.ANSELB1 = 0;
    ANSELBbits.ANSELB2 = 0;
    ANSELBbits.ANSELB3 = 0;
    ANSELBbits.ANSELB4 = 0;
    ANSELBbits.ANSELB5 = 0;
}

/**
 * @brief Initialize SPI module for QSPI clock and standard mode operation
 * @param clockFreq Desired SPI clock frequency in Hz
 */
void QSPI_SPI_Initialize(uint32_t clockFreq)
{
    /* Disable SPI module for configuration */
    SPI1CON1Lbits.SPIEN = 0;

    /* Clear SPI status */
    SPI1STATL = 0;

    /* SPI1CON1L Configuration:
     * - SPIEN = 0: Module disabled during config
     * - DISSCK = 0: Internal SPI clock enabled
     * - DISSDO = 0: SDO pin controlled by module
     * - MODE16 = 0: 8-bit mode
     * - MODE32 = 0: Not 32-bit mode
     * - SMP = 0: Input sampled at middle
     * - CKE = 1: Data changes on active to idle clock
     * - SSEN = 0: SS pin not used
     * - CKP = 0: Idle clock is low
     * - MSTEN = 1: Master mode
     */
    SPI1CON1L = 0x0000;
    SPI1CON1Lbits.CKE = 1;      /* Clock edge select */
    SPI1CON1Lbits.CKP = 0;      /* Clock polarity - idle low */
    SPI1CON1Lbits.MSTEN = 1;    /* Master mode */

    /* SPI1CON1H Configuration:
     * - APTS = 0: No audio protocol
     * - IGNROV = 0: Don't ignore receive overflow
     * - IGNTUR = 0: Don't ignore transmit underrun
     */
    SPI1CON1H = 0x0000;

    /* Calculate baud rate
     * SPI Clock = Fp / (2 * (BRG + 1))
     * BRG = (Fp / (2 * SPI_Clock)) - 1
     */
    uint16_t brg = (uint16_t)((FCY / (2 * clockFreq)) - 1);
    if (brg > 0x1FFF) brg = 0x1FFF;  /* Max 13-bit value */
    SPI1BRGL = brg;

    /* Configure SPI1CON2L for enhanced buffer mode */
    SPI1CON2L = 0x0000;

    /* Enable SPI module */
    SPI1CON1Lbits.SPIEN = 1;
}

/**
 * @brief Initialize DMA channels for QSPI transfers
 */
void QSPI_DMA_Initialize(void)
{
    /* ========== DMA Channel 0: SPI TX ========== */

    /* Disable channel for configuration */
    DMACH0bits.CHEN = 0;

    /* Configure DMA Channel 0 */
    DMACH0 = 0x0000;
    DMACH0bits.SIZE = 1;        /* Byte transfer */
    DMACH0bits.TRMODE = 0b01;   /* Repeated one-shot mode */
    DMACH0bits.SAMODE = 0b01;   /* Source address increment */
    DMACH0bits.DAMODE = 0b00;   /* Destination address fixed */
    DMACH0bits.RELOAD = 1;      /* Reload source/dest on completion */

    /* Source: TX DMA Buffer */
    DMASRC0 = (uint16_t)&txDMABuffer[0];

    /* Destination: SPI1 TX Buffer */
    DMADST0 = (uint16_t)&SPI1BUFL;

    /* Transfer count */
    DMACNT0 = 0;

    /* Trigger source: SPI1 TX */
    DMAINT0bits.CHSEL = 0x20;   /* SPI1 TX interrupt */

    /* Enable TX done interrupt */
    DMAINT0bits.DONEIE = 1;

    /* ========== DMA Channel 1: SPI RX ========== */

    /* Disable channel for configuration */
    DMACH1bits.CHEN = 0;

    /* Configure DMA Channel 1 */
    DMACH1 = 0x0000;
    DMACH1bits.SIZE = 1;        /* Byte transfer */
    DMACH1bits.TRMODE = 0b01;   /* Repeated one-shot mode */
    DMACH1bits.SAMODE = 0b00;   /* Source address fixed */
    DMACH1bits.DAMODE = 0b01;   /* Destination address increment */
    DMACH1bits.RELOAD = 1;      /* Reload source/dest on completion */

    /* Source: SPI1 RX Buffer */
    DMASRC1 = (uint16_t)&SPI1BUFL;

    /* Destination: RX DMA Buffer */
    DMADST1 = (uint16_t)&rxDMABuffer[0];

    /* Transfer count */
    DMACNT1 = 0;

    /* Trigger source: SPI1 RX */
    DMAINT1bits.CHSEL = 0x21;   /* SPI1 RX interrupt */

    /* Enable RX done interrupt */
    DMAINT1bits.DONEIE = 1;

    /* ========== DMA Channel 2: CLC Quad Data ========== */

    /* Disable channel for configuration */
    DMACH2bits.CHEN = 0;

    /* Configure DMA Channel 2 for quad mode data */
    DMACH2 = 0x0000;
    DMACH2bits.SIZE = 1;        /* Byte transfer */
    DMACH2bits.TRMODE = 0b01;   /* Repeated one-shot mode */
    DMACH2bits.SAMODE = 0b01;   /* Source address increment */
    DMACH2bits.DAMODE = 0b00;   /* Destination address fixed */
    DMACH2bits.RELOAD = 1;      /* Reload on completion */

    /* Source: TX DMA Buffer */
    DMASRC2 = (uint16_t)&txDMABuffer[0];

    /* Destination: LATB (for quad data output) */
    DMADST2 = (uint16_t)&LATB;

    /* Transfer count */
    DMACNT2 = 0;

    /* Trigger source: PTG trigger */
    DMAINT2bits.CHSEL = 0x4D;   /* PTG Trigger 0 */

    /* Enable interrupt on completion */
    DMAINT2bits.DONEIE = 1;

    /* Enable DMA module */
    DMACONbits.DMAEN = 1;
}

/**
 * @brief Initialize CLC modules for QSPI data path multiplexing
 *
 * CLC Configuration for Quad Mode:
 * - CLC1: Multiplexes between SPI SDO and direct GPIO for IO0
 * - CLC2: Multiplexes between SPI SDI and direct GPIO for IO1
 * - CLC3: Controls IO2 output
 * - CLC4: Controls IO3 output
 */
void QSPI_CLC_Initialize(void)
{
    /* ========== CLC1: IO0 Data Path ========== */

    /* Disable CLC1 for configuration */
    CLC1CONLbits.LCEN = 0;

    /* Select data inputs for CLC1 */
    CLC1SEL0bits.DS1 = 0b000000;    /* Input 1: SPI1 SDO */
    CLC1SEL0bits.DS2 = 0b001001;    /* Input 2: PORTB bit 0 (direct GPIO) */
    CLC1SEL1bits.DS3 = 0b011111;    /* Input 3: Mode select (from software) */
    CLC1SEL1bits.DS4 = 0b000000;    /* Input 4: Not used */

    /* Configure CLC1 gate logic
     * Using 2-input AND-OR configuration for multiplexer:
     * Output = (IN1 & !MODE) | (IN2 & MODE)
     * When MODE=0: Output = SPI SDO (standard mode)
     * When MODE=1: Output = GPIO (quad mode)
     */
    CLC1GLSL = 0x0000;
    CLC1GLSH = 0x0000;

    /* Gate 1: IN1 AND NOT(IN3) - SPI SDO when mode=0 */
    CLC1GLS0bits.G1D1T = 1;     /* IN1 true */
    CLC1GLS0bits.G1D3N = 1;     /* IN3 inverted */

    /* Gate 2: IN2 AND IN3 - GPIO when mode=1 */
    CLC1GLS1bits.G2D2T = 1;     /* IN2 true */
    CLC1GLS1bits.G2D3T = 1;     /* IN3 true */

    /* Configure CLC1 as OR of gates 1 and 2 */
    CLC1CONLbits.LCMODE = 0b001;    /* AND-OR mode */
    CLC1CONLbits.LCPOL = 0;         /* Output not inverted */

    /* Enable CLC1 output */
    CLC1CONLbits.LCOE = 1;

    /* Enable CLC1 */
    CLC1CONLbits.LCEN = 1;

    /* ========== CLC2: IO1 Data Path ========== */

    CLC2CONLbits.LCEN = 0;

    CLC2SEL0bits.DS1 = 0b000001;    /* Input 1: SPI1 SDI */
    CLC2SEL0bits.DS2 = 0b001010;    /* Input 2: PORTB bit 1 */
    CLC2SEL1bits.DS3 = 0b011111;    /* Input 3: Mode select */
    CLC2SEL1bits.DS4 = 0b000000;

    CLC2GLSL = 0x0000;
    CLC2GLSH = 0x0000;
    CLC2GLS0bits.G1D1T = 1;
    CLC2GLS0bits.G1D3N = 1;
    CLC2GLS1bits.G2D2T = 1;
    CLC2GLS1bits.G2D3T = 1;

    CLC2CONLbits.LCMODE = 0b001;
    CLC2CONLbits.LCPOL = 0;
    CLC2CONLbits.LCOE = 1;
    CLC2CONLbits.LCEN = 1;

    /* ========== CLC3: IO2 Data Path (Quad mode only) ========== */

    CLC3CONLbits.LCEN = 0;

    CLC3SEL0bits.DS1 = 0b001011;    /* Input 1: PORTB bit 2 */
    CLC3SEL0bits.DS2 = 0b011111;    /* Input 2: Mode select */
    CLC3SEL1bits.DS3 = 0b000000;
    CLC3SEL1bits.DS4 = 0b000000;

    /* Output = IN1 AND IN2 (only output when in quad mode) */
    CLC3GLSL = 0x0000;
    CLC3GLSH = 0x0000;
    CLC3GLS0bits.G1D1T = 1;
    CLC3GLS0bits.G1D2T = 1;

    CLC3CONLbits.LCMODE = 0b010;    /* 4-input AND mode */
    CLC3CONLbits.LCPOL = 0;
    CLC3CONLbits.LCOE = 1;
    CLC3CONLbits.LCEN = 1;

    /* ========== CLC4: IO3 Data Path (Quad mode only) ========== */

    CLC4CONLbits.LCEN = 0;

    CLC4SEL0bits.DS1 = 0b001100;    /* Input 1: PORTB bit 3 */
    CLC4SEL0bits.DS2 = 0b011111;    /* Input 2: Mode select */
    CLC4SEL1bits.DS3 = 0b000000;
    CLC4SEL1bits.DS4 = 0b000000;

    CLC4GLSL = 0x0000;
    CLC4GLSH = 0x0000;
    CLC4GLS0bits.G1D1T = 1;
    CLC4GLS0bits.G1D2T = 1;

    CLC4CONLbits.LCMODE = 0b010;
    CLC4CONLbits.LCPOL = 0;
    CLC4CONLbits.LCOE = 1;
    CLC4CONLbits.LCEN = 1;
}

/**
 * @brief Initialize PTG for timing synchronization in quad mode
 *
 * PTG Sequence for Quad Transfer:
 * Step 0: Wait for trigger
 * Step 1: Generate clock rising edge
 * Step 2: Delay (setup time)
 * Step 3: Trigger DMA to load next nibble
 * Step 4: Delay (hold time)
 * Step 5: Generate clock falling edge
 * Step 6: Loop or stop based on counter
 */
void QSPI_PTG_Initialize(void)
{
    /* Disable PTG for configuration */
    PTGCONbits.PTGEN = 0;

    /* Configure PTG clock
     * PTG Clock = Fcy / (PTGDIV + 1)
     */
    PTGCONbits.PTGDIV = PTG_CLK_DIV - 1;

    /* Configure PTG in step mode */
    PTGCONbits.PTGSTRT = 0;     /* Don't start yet */
    PTGCONbits.PTGWDT = 0;      /* Disable watchdog */
    PTGCONbits.PTGSIDL = 0;     /* Continue in idle mode */

    /* Configure PTG step queue */
    PTGQUE0 = 0x0000;
    PTGQUE1 = 0x0000;
    PTGQUE2 = 0x0000;
    PTGQUE3 = 0x0000;

    /* Step 0: PTGCTRL - Wait for software trigger (PTGSWT) */
    PTGQUE0bits.STEP0 = 0b00001;    /* PTGCTRL: Wait for PTGSWT */

    /* Step 1: PTGHI - Set clock pin high */
    PTGQUE0bits.STEP1 = 0b01001;    /* PTGHI: Set PTGPIO[0] high */

    /* Step 2: PTGWDT - Delay for setup time */
    PTGQUE1bits.STEP2 = 0b00100;    /* PTGWDT: Timer delay */

    /* Step 3: PTGTRIG - Trigger DMA for data */
    PTGQUE1bits.STEP3 = 0b10000;    /* PTGTRIG: Generate trigger 0 */

    /* Step 4: PTGWDT - Delay for hold time */
    PTGQUE2bits.STEP4 = 0b00100;    /* PTGWDT: Timer delay */

    /* Step 5: PTGLO - Set clock pin low */
    PTGQUE2bits.STEP5 = 0b01000;    /* PTGLO: Set PTGPIO[0] low */

    /* Step 6: PTGCTRL - Loop back or stop */
    PTGQUE3bits.STEP6 = 0b00011;    /* PTGCTRL: Jump to step 1 if counter > 0 */

    /* Step 7: PTGCTRL - Stop */
    PTGQUE3bits.STEP7 = 0b00010;    /* PTGCTRL: Stop and generate IRQ */

    /* Configure PTG counters */
    PTGT0LIM = PTG_STEP_DELAY;      /* Timer 0 limit for delays */
    PTGC0LIM = 0;                   /* Counter 0 limit (set before transfer) */

    /* Configure PTG interrupt */
    IFS6bits.PTGIF = 0;             /* Clear interrupt flag */
    IEC6bits.PTGIE = 1;             /* Enable PTG interrupt */

    /* Enable PTG */
    PTGCONbits.PTGEN = 1;
}

/* ============================================================================
 * Configuration Functions
 * ============================================================================ */

/**
 * @brief Set QSPI transfer mode
 * @param mode QSPI_MODE_STANDARD, QSPI_MODE_DUAL, or QSPI_MODE_QUAD
 */
void QSPI_SetMode(QSPI_Mode_t mode)
{
    qspiHandle.config.mode = mode;

    switch (mode) {
        case QSPI_MODE_STANDARD:
            /* Standard SPI mode - use SPI module directly */
            /* Enable SPI SDO/SDI, disable quad GPIO */
            SPI1CON1Lbits.DISSDO = 0;   /* Enable SDO */
            break;

        case QSPI_MODE_DUAL:
            /* Dual mode - bidirectional on IO0 and IO1 */
            /* This mode uses SPI with some modifications */
            break;

        case QSPI_MODE_QUAD:
            /* Quad mode - use all 4 data lines */
            /* Disable SPI SDO, use GPIO/CLC instead */
            SPI1CON1Lbits.DISSDO = 1;   /* Disable SDO */
            break;
    }
}

/**
 * @brief Set QSPI data direction for bidirectional pins
 * @param direction QSPI_DIR_OUTPUT or QSPI_DIR_INPUT
 */
void QSPI_SetDirection(QSPI_Direction_t direction)
{
    if (direction == QSPI_DIR_OUTPUT) {
        /* Configure all data pins as outputs */
        QSPI_IO0_TRIS = 0;
        QSPI_IO1_TRIS = 0;
        QSPI_IO2_TRIS = 0;
        QSPI_IO3_TRIS = 0;
    } else {
        /* Configure data pins as inputs for read operations */
        QSPI_IO0_TRIS = 1;
        QSPI_IO1_TRIS = 1;
        QSPI_IO2_TRIS = 1;
        QSPI_IO3_TRIS = 1;
    }
}

/**
 * @brief Set QSPI clock frequency
 * @param frequency Desired frequency in Hz
 */
void QSPI_SetClockFrequency(uint32_t frequency)
{
    qspiHandle.config.clockFrequency = frequency;

    /* Disable SPI to change baud rate */
    SPI1CON1Lbits.SPIEN = 0;

    /* Calculate new baud rate generator value */
    uint16_t brg = (uint16_t)((FCY / (2 * frequency)) - 1);
    if (brg > 0x1FFF) brg = 0x1FFF;
    SPI1BRGL = brg;

    /* Re-enable SPI */
    SPI1CON1Lbits.SPIEN = 1;
}

/* ============================================================================
 * Chip Select Control
 * ============================================================================ */

/**
 * @brief Assert chip select (active low)
 */
void QSPI_CS_Assert(void)
{
    QSPI_CS_LAT = 0;
    __builtin_nop();
    __builtin_nop();
}

/**
 * @brief Deassert chip select
 */
void QSPI_CS_Deassert(void)
{
    __builtin_nop();
    __builtin_nop();
    QSPI_CS_LAT = 1;
}

/* ============================================================================
 * Low-Level Transfer Functions
 * ============================================================================ */

/**
 * @brief Transfer a single byte in standard SPI mode
 * @param data Byte to transmit
 * @return Received byte
 */
uint8_t QSPI_TransferByte(uint8_t data)
{
    /* Wait for TX buffer to be ready */
    while (SPI1STATLbits.SPITBF);

    /* Write data to transmit */
    SPI1BUFL = data;

    /* Wait for transfer to complete */
    while (!SPI1STATLbits.SPIRBF);

    /* Return received data */
    return (uint8_t)SPI1BUFL;
}

/**
 * @brief Transfer a nibble (4 bits) in quad mode output
 * @param nibble 4-bit value to output on IO0-IO3
 */
void QSPI_TransferQuadNibble(uint8_t nibble)
{
    /* Output nibble on IO0-IO3 */
    QSPI_IO0_LAT = (nibble >> 0) & 0x01;
    QSPI_IO1_LAT = (nibble >> 1) & 0x01;
    QSPI_IO2_LAT = (nibble >> 2) & 0x01;
    QSPI_IO3_LAT = (nibble >> 3) & 0x01;

    /* Generate clock pulse */
    QSPI_CLK_LAT = 1;
    __builtin_nop();
    __builtin_nop();
    __builtin_nop();
    __builtin_nop();
    QSPI_CLK_LAT = 0;
}

/**
 * @brief Receive a nibble (4 bits) in quad mode input
 * @return 4-bit value read from IO0-IO3
 */
uint8_t QSPI_ReceiveQuadNibble(void)
{
    uint8_t nibble;

    /* Generate clock pulse and sample on rising edge */
    QSPI_CLK_LAT = 1;
    __builtin_nop();
    __builtin_nop();

    /* Read nibble from IO0-IO3 */
    nibble = (QSPI_IO0_PORT << 0) |
             (QSPI_IO1_PORT << 1) |
             (QSPI_IO2_PORT << 2) |
             (QSPI_IO3_PORT << 3);

    __builtin_nop();
    __builtin_nop();
    QSPI_CLK_LAT = 0;

    return nibble;
}

/**
 * @brief Transfer a byte in quad mode (2 nibbles)
 * @param data Byte to transmit
 */
static void QSPI_TransferQuadByte(uint8_t data)
{
    /* Send high nibble first, then low nibble */
    QSPI_TransferQuadNibble((data >> 4) & 0x0F);
    QSPI_TransferQuadNibble(data & 0x0F);
}

/**
 * @brief Receive a byte in quad mode (2 nibbles)
 * @return Received byte
 */
static uint8_t QSPI_ReceiveQuadByte(void)
{
    uint8_t highNibble, lowNibble;

    /* Receive high nibble first, then low nibble */
    highNibble = QSPI_ReceiveQuadNibble();
    lowNibble = QSPI_ReceiveQuadNibble();

    return (highNibble << 4) | lowNibble;
}

/* ============================================================================
 * Transfer Functions
 * ============================================================================ */

/**
 * @brief Perform a blocking QSPI transfer
 * @param transfer Pointer to transfer descriptor
 * @return Transfer status
 */
QSPI_Status_t QSPI_TransferBlocking(QSPI_Transfer_t *transfer)
{
    uint16_t i;

    if (transfer == NULL) {
        return QSPI_STATUS_ERROR;
    }

    qspiHandle.status = QSPI_STATUS_BUSY;
    qspiHandle.currentTransfer = transfer;

    /* Assert chip select */
    QSPI_CS_Assert();

    if (transfer->mode == QSPI_MODE_STANDARD) {
        /* Standard SPI transfer */
        for (i = 0; i < transfer->length; i++) {
            uint8_t txData = (transfer->txBuffer != NULL) ? transfer->txBuffer[i] : 0xFF;
            uint8_t rxData = QSPI_TransferByte(txData);
            if (transfer->rxBuffer != NULL) {
                transfer->rxBuffer[i] = rxData;
            }
        }
    }
    else if (transfer->mode == QSPI_MODE_QUAD) {
        /* Quad mode transfer */
        QSPI_SetDirection(transfer->direction);

        if (transfer->direction == QSPI_DIR_OUTPUT) {
            /* Quad output mode */
            for (i = 0; i < transfer->length; i++) {
                uint8_t data = (transfer->txBuffer != NULL) ? transfer->txBuffer[i] : 0xFF;
                QSPI_TransferQuadByte(data);
            }
        } else {
            /* Quad input mode */
            for (i = 0; i < transfer->length; i++) {
                uint8_t data = QSPI_ReceiveQuadByte();
                if (transfer->rxBuffer != NULL) {
                    transfer->rxBuffer[i] = data;
                }
            }
        }
    }

    /* Deassert chip select */
    QSPI_CS_Deassert();

    qspiHandle.status = QSPI_STATUS_COMPLETE;
    return QSPI_STATUS_COMPLETE;
}

/**
 * @brief Perform a DMA-based QSPI transfer
 * @param transfer Pointer to transfer descriptor
 * @return Transfer status
 */
QSPI_Status_t QSPI_TransferDMA(QSPI_Transfer_t *transfer)
{
    if (transfer == NULL || transfer->length > QSPI_DMA_BUFFER_SIZE) {
        return QSPI_STATUS_ERROR;
    }

    qspiHandle.status = QSPI_STATUS_BUSY;
    qspiHandle.currentTransfer = transfer;

    /* Copy TX data to DMA buffer if provided */
    if (transfer->txBuffer != NULL) {
        memcpy(txDMABuffer, transfer->txBuffer, transfer->length);
    } else {
        memset(txDMABuffer, 0xFF, transfer->length);
    }

    /* Assert chip select */
    QSPI_CS_Assert();

    if (transfer->mode == QSPI_MODE_STANDARD) {
        /* Configure DMA for standard SPI transfer */

        /* Setup TX DMA */
        DMASRC0 = (uint16_t)&txDMABuffer[0];
        DMADST0 = (uint16_t)&SPI1BUFL;
        DMACNT0 = transfer->length;

        /* Setup RX DMA */
        DMASRC1 = (uint16_t)&SPI1BUFL;
        DMADST1 = (uint16_t)&rxDMABuffer[0];
        DMACNT1 = transfer->length;

        /* Enable DMA channels */
        DMACH1bits.CHEN = 1;    /* Enable RX first */
        DMACH0bits.CHEN = 1;    /* Then TX to start transfer */

        /* Wait for transfer to complete */
        while (!DMAINT0bits.DONEF || !DMAINT1bits.DONEF);

        /* Clear done flags */
        DMAINT0bits.DONEF = 0;
        DMAINT1bits.DONEF = 0;

        /* Disable channels */
        DMACH0bits.CHEN = 0;
        DMACH1bits.CHEN = 0;
    }
    else if (transfer->mode == QSPI_MODE_QUAD) {
        /* For quad mode, use PTG-triggered DMA */
        QSPI_SetDirection(transfer->direction);

        if (transfer->direction == QSPI_DIR_OUTPUT) {
            /* Prepare nibble data in DMA buffer */
            /* Each byte becomes 2 nibbles */
            uint16_t nibbleCount = transfer->length * 2;

            /* Configure DMA channel 2 for PTG-triggered output */
            DMASRC2 = (uint16_t)&txDMABuffer[0];
            DMADST2 = (uint16_t)&LATB;
            DMACNT2 = nibbleCount;

            /* Set PTG counter for number of clock cycles */
            PTGC0LIM = nibbleCount;

            /* Enable DMA channel */
            DMACH2bits.CHEN = 1;

            /* Start PTG sequence */
            PTGCONbits.PTGSWT = 1;

            /* Wait for completion (PTG will generate interrupt) */
            while (!DMAINT2bits.DONEF);

            /* Clear done flag */
            DMAINT2bits.DONEF = 0;
            DMACH2bits.CHEN = 0;
        }
    }

    /* Deassert chip select */
    QSPI_CS_Deassert();

    /* Copy RX data from DMA buffer */
    if (transfer->rxBuffer != NULL) {
        memcpy(transfer->rxBuffer, rxDMABuffer, transfer->length);
    }

    qspiHandle.status = QSPI_STATUS_COMPLETE;
    return QSPI_STATUS_COMPLETE;
}

/**
 * @brief Generic QSPI transfer (selects blocking or DMA based on config)
 * @param transfer Pointer to transfer descriptor
 * @return Transfer status
 */
QSPI_Status_t QSPI_Transfer(QSPI_Transfer_t *transfer)
{
    if (qspiHandle.config.dmaEnabled && transfer->length > 4) {
        return QSPI_TransferDMA(transfer);
    } else {
        return QSPI_TransferBlocking(transfer);
    }
}

/* ============================================================================
 * High-Level Flash Operations
 * ============================================================================ */

/**
 * @brief Read JEDEC ID from flash device
 * @return 24-bit JEDEC ID (Manufacturer | Memory Type | Capacity)
 */
uint32_t QSPI_ReadID(void)
{
    uint8_t txBuf[4] = {QSPI_CMD_READ_ID, 0, 0, 0};
    uint8_t rxBuf[4];
    uint32_t jedecId;

    QSPI_Transfer_t transfer = {
        .txBuffer = txBuf,
        .rxBuffer = rxBuf,
        .length = 4,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    QSPI_Transfer(&transfer);

    jedecId = ((uint32_t)rxBuf[1] << 16) |
              ((uint32_t)rxBuf[2] << 8) |
              ((uint32_t)rxBuf[3]);

    return jedecId;
}

/**
 * @brief Read status register
 * @return Status register value
 */
uint8_t QSPI_ReadStatus(void)
{
    uint8_t txBuf[2] = {QSPI_CMD_READ_STATUS, 0};
    uint8_t rxBuf[2];

    QSPI_Transfer_t transfer = {
        .txBuffer = txBuf,
        .rxBuffer = rxBuf,
        .length = 2,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    QSPI_Transfer(&transfer);

    return rxBuf[1];
}

/**
 * @brief Send Write Enable command
 */
void QSPI_WriteEnable(void)
{
    uint8_t cmd = QSPI_CMD_WRITE_ENABLE;

    QSPI_Transfer_t transfer = {
        .txBuffer = &cmd,
        .rxBuffer = NULL,
        .length = 1,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    QSPI_Transfer(&transfer);
}

/**
 * @brief Send Write Disable command
 */
void QSPI_WriteDisable(void)
{
    uint8_t cmd = QSPI_CMD_WRITE_DISABLE;

    QSPI_Transfer_t transfer = {
        .txBuffer = &cmd,
        .rxBuffer = NULL,
        .length = 1,
        .mode = QSPI_MODE_STANDARD,
        .direction = QSPI_DIR_OUTPUT,
        .useAddress = false,
        .address = 0
    };

    QSPI_Transfer(&transfer);
}

/**
 * @brief Wait for flash device to become ready
 */
void QSPI_WaitReady(void)
{
    while (QSPI_ReadStatus() & 0x01) {
        /* Wait for WIP (Write In Progress) bit to clear */
    }
}

/**
 * @brief Read data from flash using standard SPI mode
 * @param address Start address
 * @param buffer Pointer to receive buffer
 * @param length Number of bytes to read
 * @return Transfer status
 */
QSPI_Status_t QSPI_Read(uint32_t address, uint8_t *buffer, uint16_t length)
{
    uint8_t cmdBuf[4];

    /* Prepare command with address */
    cmdBuf[0] = QSPI_CMD_READ;
    cmdBuf[1] = (address >> 16) & 0xFF;
    cmdBuf[2] = (address >> 8) & 0xFF;
    cmdBuf[3] = address & 0xFF;

    /* Assert CS */
    QSPI_CS_Assert();

    /* Send command and address in standard mode */
    for (int i = 0; i < 4; i++) {
        QSPI_TransferByte(cmdBuf[i]);
    }

    /* Read data in standard mode */
    for (uint16_t i = 0; i < length; i++) {
        buffer[i] = QSPI_TransferByte(0xFF);
    }

    /* Deassert CS */
    QSPI_CS_Deassert();

    return QSPI_STATUS_COMPLETE;
}

/**
 * @brief Read data from flash using Quad I/O mode
 * @param address Start address
 * @param buffer Pointer to receive buffer
 * @param length Number of bytes to read
 * @return Transfer status
 */
QSPI_Status_t QSPI_QuadRead(uint32_t address, uint8_t *buffer, uint16_t length)
{
    uint8_t cmdBuf[4];

    /* Prepare command */
    cmdBuf[0] = QSPI_CMD_QUAD_IO_READ;
    cmdBuf[1] = (address >> 16) & 0xFF;
    cmdBuf[2] = (address >> 8) & 0xFF;
    cmdBuf[3] = address & 0xFF;

    /* Assert CS */
    QSPI_CS_Assert();

    /* Send command in standard mode */
    QSPI_TransferByte(cmdBuf[0]);

    /* Switch to quad mode for address and data */
    QSPI_SetMode(QSPI_MODE_QUAD);
    QSPI_SetDirection(QSPI_DIR_OUTPUT);

    /* Send address in quad mode (6 clocks for 24-bit address) */
    QSPI_TransferQuadNibble((address >> 20) & 0x0F);
    QSPI_TransferQuadNibble((address >> 16) & 0x0F);
    QSPI_TransferQuadNibble((address >> 12) & 0x0F);
    QSPI_TransferQuadNibble((address >> 8) & 0x0F);
    QSPI_TransferQuadNibble((address >> 4) & 0x0F);
    QSPI_TransferQuadNibble(address & 0x0F);

    /* Send mode byte (continuous read) */
    QSPI_TransferQuadNibble(0x00);
    QSPI_TransferQuadNibble(0x00);

    /* Dummy cycles (typically 4 clocks) */
    QSPI_TransferQuadNibble(0x00);
    QSPI_TransferQuadNibble(0x00);
    QSPI_TransferQuadNibble(0x00);
    QSPI_TransferQuadNibble(0x00);

    /* Switch to input for data read */
    QSPI_SetDirection(QSPI_DIR_INPUT);

    /* Read data in quad mode */
    for (uint16_t i = 0; i < length; i++) {
        buffer[i] = QSPI_ReceiveQuadByte();
    }

    /* Return to standard mode */
    QSPI_SetMode(QSPI_MODE_STANDARD);

    /* Deassert CS */
    QSPI_CS_Deassert();

    return QSPI_STATUS_COMPLETE;
}

/**
 * @brief Program a page using standard SPI mode
 * @param address Start address (must be page-aligned)
 * @param data Pointer to data buffer
 * @param length Number of bytes to program (max 256)
 * @return Transfer status
 */
QSPI_Status_t QSPI_PageProgram(uint32_t address, uint8_t *data, uint16_t length)
{
    uint8_t cmdBuf[4];

    /* Enable write operations */
    QSPI_WriteEnable();

    /* Prepare command with address */
    cmdBuf[0] = QSPI_CMD_PAGE_PROGRAM;
    cmdBuf[1] = (address >> 16) & 0xFF;
    cmdBuf[2] = (address >> 8) & 0xFF;
    cmdBuf[3] = address & 0xFF;

    /* Assert CS */
    QSPI_CS_Assert();

    /* Send command and address */
    for (int i = 0; i < 4; i++) {
        QSPI_TransferByte(cmdBuf[i]);
    }

    /* Send data */
    for (uint16_t i = 0; i < length; i++) {
        QSPI_TransferByte(data[i]);
    }

    /* Deassert CS */
    QSPI_CS_Deassert();

    /* Wait for programming to complete */
    QSPI_WaitReady();

    return QSPI_STATUS_COMPLETE;
}

/**
 * @brief Program a page using Quad mode
 * @param address Start address (must be page-aligned)
 * @param data Pointer to data buffer
 * @param length Number of bytes to program (max 256)
 * @return Transfer status
 */
QSPI_Status_t QSPI_QuadPageProgram(uint32_t address, uint8_t *data, uint16_t length)
{
    uint8_t cmdBuf[4];

    /* Enable write operations */
    QSPI_WriteEnable();

    /* Prepare command with address */
    cmdBuf[0] = QSPI_CMD_QUAD_PROGRAM;
    cmdBuf[1] = (address >> 16) & 0xFF;
    cmdBuf[2] = (address >> 8) & 0xFF;
    cmdBuf[3] = address & 0xFF;

    /* Assert CS */
    QSPI_CS_Assert();

    /* Send command and address in standard mode */
    for (int i = 0; i < 4; i++) {
        QSPI_TransferByte(cmdBuf[i]);
    }

    /* Switch to quad mode for data */
    QSPI_SetMode(QSPI_MODE_QUAD);
    QSPI_SetDirection(QSPI_DIR_OUTPUT);

    /* Send data in quad mode */
    for (uint16_t i = 0; i < length; i++) {
        QSPI_TransferQuadByte(data[i]);
    }

    /* Return to standard mode */
    QSPI_SetMode(QSPI_MODE_STANDARD);

    /* Deassert CS */
    QSPI_CS_Deassert();

    /* Wait for programming to complete */
    QSPI_WaitReady();

    return QSPI_STATUS_COMPLETE;
}

/**
 * @brief Erase a 4KB sector
 * @param address Address within the sector to erase
 * @return Transfer status
 */
QSPI_Status_t QSPI_SectorErase(uint32_t address)
{
    uint8_t cmdBuf[4];

    /* Enable write operations */
    QSPI_WriteEnable();

    /* Prepare command with address */
    cmdBuf[0] = QSPI_CMD_SECTOR_ERASE;
    cmdBuf[1] = (address >> 16) & 0xFF;
    cmdBuf[2] = (address >> 8) & 0xFF;
    cmdBuf[3] = address & 0xFF;

    /* Assert CS */
    QSPI_CS_Assert();

    /* Send command and address */
    for (int i = 0; i < 4; i++) {
        QSPI_TransferByte(cmdBuf[i]);
    }

    /* Deassert CS */
    QSPI_CS_Deassert();

    /* Wait for erase to complete */
    QSPI_WaitReady();

    return QSPI_STATUS_COMPLETE;
}

/* ============================================================================
 * Status Functions
 * ============================================================================ */

/**
 * @brief Get current QSPI status
 * @return Current status
 */
QSPI_Status_t QSPI_GetStatus(void)
{
    return qspiHandle.status;
}

/**
 * @brief Check if QSPI is busy
 * @return true if busy, false otherwise
 */
bool QSPI_IsBusy(void)
{
    return (qspiHandle.status == QSPI_STATUS_BUSY);
}

/* ============================================================================
 * Interrupt Handlers
 * ============================================================================ */

/**
 * @brief DMA TX Channel Interrupt Handler
 */
void __attribute__((interrupt, auto_psv)) _DMA0Interrupt(void)
{
    IFS0bits.DMA0IF = 0;    /* Clear interrupt flag */

    if (DMAINT0bits.DONEF) {
        qspiHandle.txCount = qspiHandle.currentTransfer->length;
        DMAINT0bits.DONEF = 0;
    }
}

/**
 * @brief DMA RX Channel Interrupt Handler
 */
void __attribute__((interrupt, auto_psv)) _DMA1Interrupt(void)
{
    IFS0bits.DMA1IF = 0;    /* Clear interrupt flag */

    if (DMAINT1bits.DONEF) {
        qspiHandle.rxCount = qspiHandle.currentTransfer->length;
        DMAINT1bits.DONEF = 0;
    }
}

/**
 * @brief PTG Interrupt Handler
 */
void __attribute__((interrupt, auto_psv)) _PTGInterrupt(void)
{
    IFS6bits.PTGIF = 0;     /* Clear interrupt flag */

    /* PTG sequence completed */
    qspiHandle.status = QSPI_STATUS_COMPLETE;
}
