/**
 * @file system_config.c
 * @brief System Configuration Implementation for dsPIC33AK512MPS512
 */

#include "system_config.h"
#include "qspi_emulation.h"

/* ============================================================================
 * Configuration Bits
 * ============================================================================ */

/* FSEC - Security Configuration */
#pragma config BWRP = OFF           /* Boot Segment Write-Protect: Disabled */
#pragma config BSS = DISABLED       /* Boot Segment Code-Protect: Disabled */
#pragma config BSEN = OFF           /* Boot Segment Control: Disabled */
#pragma config GWRP = OFF           /* General Segment Write-Protect: Disabled */
#pragma config GSS = DISABLED       /* General Segment Code-Protect: Disabled */
#pragma config CWRP = OFF           /* Configuration Segment Write-Protect: Disabled */
#pragma config CSS = DISABLED       /* Configuration Segment Code-Protect: Disabled */
#pragma config APTS = DISABLED      /* Application Segment: Disabled */
#pragma config AINIT = USER         /* Application Init: User */

/* FBSLIM - Boot Segment Limit */
#pragma config BSLIM = 0x1FFF       /* Boot Segment Limit */

/* FOSCSEL - Oscillator Selection */
#pragma config FNOSC = FRC          /* Initial Oscillator: Fast RC (FRC) */
#pragma config IESO = ON            /* Two-speed Startup: Enabled */

/* FOSC - Oscillator Configuration */
#pragma config POSCMD = XT          /* Primary Oscillator Mode: XT Crystal */
#pragma config OSCIOFNC = ON        /* OSC2 Pin: Digital I/O */
#pragma config FCKSM = CSECMD       /* Clock Switching: Enabled, Fail-Safe Disabled */
#pragma config PLLKEN = ON          /* PLL Lock Enable: On */

/* FWDT - Watchdog Timer */
#pragma config RWDTPS = PS1048576   /* Run Mode WDT Postscaler */
#pragma config RCLKSEL = LPRC       /* Run Mode WDT Clock: LPRC */
#pragma config WINDIS = ON          /* WDT Window Mode: Disabled */
#pragma config WDTWIN = WIN25       /* WDT Window Size: 25% */
#pragma config SWDTPS = PS1048576   /* Sleep Mode WDT Postscaler */
#pragma config FWDTEN = OFF         /* WDT Enable: Disabled */

/* FPOR - Power-on Reset */
#pragma config BISTDIS = DISABLED   /* BIST Disable: Disabled */

/* FICD - In-Circuit Debugger */
#pragma config ICS = PGD1           /* ICD Communication Channel: PGD1/PGC1 */
#pragma config JTAGEN = OFF         /* JTAG Enable: Disabled */

/* FDMTIVTL/H - Dead Man Timer */
#pragma config DMTIVTL = 0xFFFF     /* DMT Interval Low */
#pragma config DMTIVTH = 0xFFFF     /* DMT Interval High */

/* FDMTCNTL/H - Dead Man Timer Count */
#pragma config DMTCNTL = 0xFFFF     /* DMT Count Low */
#pragma config DMTCNTH = 0xFFFF     /* DMT Count High */

/* FDMT - Dead Man Timer */
#pragma config DMTDIS = OFF         /* DMT Disable: Disabled */

/* FDEVOPT - Device Options */
#pragma config ALTI2C1 = OFF        /* Alternate I2C1 Pins: Disabled */
#pragma config ALTI2C2 = OFF        /* Alternate I2C2 Pins: Disabled */
#pragma config SMBEN = SMBUS        /* SMBus Enable: SMBus input */
#pragma config SPI2PIN = DEDICATED  /* SPI2 Pins: Dedicated */

/* FALTREG - Alternate Register */
#pragma config CTXT1 = OFF          /* Context 1: Disabled */
#pragma config CTXT2 = OFF          /* Context 2: Disabled */
#pragma config CTXT3 = OFF          /* Context 3: Disabled */
#pragma config CTXT4 = OFF          /* Context 4: Disabled */

/* ============================================================================
 * System Initialization
 * ============================================================================ */

/**
 * @brief Initialize the complete system
 */
void SYSTEM_Initialize(void)
{
    /* Initialize clock system */
    CLOCK_Initialize();

    /* Initialize peripheral pin select */
    PPS_Initialize();

    /* Initialize interrupt controller */
    INTERRUPT_Initialize();
}

/**
 * @brief Initialize clock system to 200 MHz
 *
 * Clock Configuration:
 * - Primary Oscillator: 8 MHz external crystal
 * - PLL input: 8 MHz / 2 = 4 MHz
 * - VCO frequency: 4 MHz * 100 = 400 MHz
 * - PLL output: 400 MHz / 2 = 200 MHz
 * - Fcy = 200 MHz / 2 = 100 MHz (for some calculations)
 */
void CLOCK_Initialize(void)
{
    /* Configure PLL for 200 MHz operation */

    /* Unlock OSCCON register */
    __builtin_write_OSCCONH(0x78);  /* NOSC = Primary Oscillator with PLL */
    __builtin_write_OSCCONL(OSCCON | 0x01);  /* Request oscillator switch */

    /* Wait for clock switch to complete */
    while (OSCCONbits.COSC != 0b011);

    /* Wait for PLL lock */
    while (OSCCONbits.LOCK != 1);

    /* Configure PLL prescaler, feedback divider, and postscaler */
    CLKDIVbits.PLLPRE = PLL_PRE_DIV;    /* PLL prescaler */
    PLLFBDbits.PLLFBDIV = PLL_FB_DIV;   /* PLL feedback divider */
    PLLDIVbits.POST1DIV = PLL_POST_DIV; /* PLL postscaler 1 */
    PLLDIVbits.POST2DIV = 1;            /* PLL postscaler 2 */

    /* Enable auxiliary PLL if needed for peripherals */
    ACLKCON1bits.APLLPRE = 1;           /* APLL prescaler */
    APLLFBDbits.APLLFBDIV = 100;        /* APLL feedback divider */
    ACLKCON1bits.APLLEN = 1;            /* Enable APLL */

    /* Wait for APLL lock */
    while (ACLKCON1bits.APLLCK != 1);
}

/**
 * @brief Initialize Peripheral Pin Select (PPS)
 */
void PPS_Initialize(void)
{
    /* Unlock PPS registers */
    __builtin_write_RPCON(0x0000);  /* Unlock PPS */

    /* ========== SPI1 Pin Mapping ========== */

    /* Map SPI1 clock output to RP4 (RB4) */
    RPOR2bits.RP4R = 0b000110;      /* SCK1 output */

    /* Map SPI1 data output to RP0 (RB0) - only used in standard mode */
    RPOR0bits.RP0R = 0b000101;      /* SDO1 output */

    /* Map SPI1 data input from RP1 (RB1) */
    RPINR20bits.SDI1R = 1;          /* SDI1 input from RP1 */

    /* ========== CLC Output Mapping ========== */

    /* Map CLC outputs to pins for quad mode
     * These are directly mapped to IO0-IO3 pins */
    RPOR0bits.RP0R = 0b011000;      /* CLC1OUT to RP0 (RB0/IO0) */
    RPOR0bits.RP1R = 0b011001;      /* CLC2OUT to RP1 (RB1/IO1) */
    RPOR1bits.RP2R = 0b011010;      /* CLC3OUT to RP2 (RB2/IO2) */
    RPOR1bits.RP3R = 0b011011;      /* CLC4OUT to RP3 (RB3/IO3) */

    /* ========== PTG Output Mapping ========== */

    /* Map PTG output for clock generation */
    RPOR2bits.RP4R = 0b100000;      /* PTG0 output to RP4 (RB4/CLK) */

    /* Lock PPS registers */
    __builtin_write_RPCON(0x0800);  /* Lock PPS */
}

/**
 * @brief Initialize Interrupt Controller
 */
void INTERRUPT_Initialize(void)
{
    /* Configure interrupt priorities */

    /* DMA Channel 0 (SPI TX) - High priority */
    IPC0bits.DMA0IP = 5;

    /* DMA Channel 1 (SPI RX) - High priority */
    IPC1bits.DMA1IP = 5;

    /* DMA Channel 2 (CLC) - High priority */
    IPC2bits.DMA2IP = 5;

    /* PTG Interrupt - High priority */
    IPC25bits.PTGIP = 6;

    /* SPI1 Interrupt - Medium priority */
    IPC2bits.SPI1TXIP = 4;
    IPC2bits.SPI1RXIP = 4;

    /* Clear all interrupt flags */
    IFS0bits.DMA0IF = 0;
    IFS0bits.DMA1IF = 0;
    IFS0bits.DMA2IF = 0;
    IFS6bits.PTGIF = 0;
    IFS0bits.SPI1TXIF = 0;
    IFS0bits.SPI1RXIF = 0;

    /* Enable interrupts */
    IEC0bits.DMA0IE = 1;
    IEC0bits.DMA1IE = 1;
    IEC0bits.DMA2IE = 1;
    IEC6bits.PTGIE = 1;

    /* Enable global interrupts */
    INTCON2bits.GIE = 1;
}

/* ============================================================================
 * Delay Functions
 * ============================================================================ */

/**
 * @brief Microsecond delay using loop
 * @param us Number of microseconds to delay
 */
void DELAY_Microseconds(uint16_t us)
{
    /* Approximate delay based on instruction cycles */
    /* At 200 MHz Fcy, each instruction is 5 ns */
    /* ~200 instructions per microsecond */
    while (us--) {
        __builtin_nop(); __builtin_nop(); __builtin_nop(); __builtin_nop();
        __builtin_nop(); __builtin_nop(); __builtin_nop(); __builtin_nop();
        __builtin_nop(); __builtin_nop(); __builtin_nop(); __builtin_nop();
        __builtin_nop(); __builtin_nop(); __builtin_nop(); __builtin_nop();
        /* Add more NOPs or use a loop counter for accuracy */
        uint16_t i;
        for (i = 0; i < 45; i++) {
            __builtin_nop();
        }
    }
}

/**
 * @brief Millisecond delay
 * @param ms Number of milliseconds to delay
 */
void DELAY_Milliseconds(uint16_t ms)
{
    while (ms--) {
        DELAY_Microseconds(1000);
    }
}
