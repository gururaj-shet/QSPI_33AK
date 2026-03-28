/**
 * CLOCK Generated Driver Source File
 *
 * @file      clock.c
 * @brief     Clock configuration for dsPIC33AK512MPS512
 *            System Clock: 200 MHz (from PLL2)
 * @skipline  Device : dsPIC33AK512MPS512
 */

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include "../clock.h"

#define PLL1FOUT_SOURCE         0x5U
#define PLL2VCODIV_SOURCE       0x8U

void CLOCK_Initialize(void)
{
    /*
     * System Clock Source: PLL2 Out output
     * System/Generator 1 frequency (Fosc): 200 MHz
     * Clock Generator 2 frequency: 8 MHz (for UART)
     */

    OSCCFGbits.POSCMD = 0x1U;

    OSCCTRLbits.POSCEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while(OSCCTRLbits.POSCRDY == 0U){};
#endif

    // Switch to FRC first to avoid over-clocking
    if((CLK1CONbits.COSC >= PLL1FOUT_SOURCE) && (CLK1CONbits.COSC <= PLL2VCODIV_SOURCE))
    {
        CLK1CONbits.NOSC = 1U;
        CLK1CONbits.OSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
        while(CLK1CONbits.OSWEN == 1U){};
#endif
    }

    // Configure PLL1 for 320 MHz
    PLL1CON = 0x9300UL;
    PLL1DIV = 0x100C829UL;
    PLL1CONbits.PLLSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while (PLL1CONbits.PLLSWEN == 1){};
#endif
    PLL1CONbits.FOUTSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while (PLL1CONbits.FOUTSWEN == 1U){};
#endif
    PLL1CONbits.OSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while(PLL1CONbits.OSWEN == 1U){};
    while(OSCCTRLbits.PLL1RDY == 0U){};
#endif

    VCO1DIV = 0x40000UL;
    PLL1CONbits.DIVSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while(PLL1CONbits.DIVSWEN == 1U){};
#endif
    PLL1CONbits.ON = 0U;

    // Configure PLL2 for 200 MHz system clock
    PLL2CON = 0x9100UL;
    PLL2DIV = 0x1007D29UL;
    PLL2CONbits.PLLSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while (PLL2CONbits.PLLSWEN == 1){};
#endif
    PLL2CONbits.FOUTSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while (PLL2CONbits.FOUTSWEN == 1U){};
#endif
    PLL2CONbits.OSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while(PLL2CONbits.OSWEN == 1U){};
    while(OSCCTRLbits.PLL2RDY == 0U){};
#endif

    VCO2DIV = 0x30000UL;
    PLL2CONbits.DIVSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while(PLL2CONbits.DIVSWEN == 1U){};
#endif
    PLL2CONbits.ON = 0U;

    // CLK1 = System clock from PLL2 = 200 MHz
    CLK1CON = 0x129680UL;
    CLK1DIV = 0x0UL;
    CLK1CONbits.OSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while(CLK1CONbits.OSWEN == 1U){};
#endif

    // CLK2 = 8 MHz from FRC (for UART)
    CLK2CON = 0x29181UL;
    CLK2CONbits.OSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while(CLK2CONbits.OSWEN == 1U){};
#endif

    // CLK3 = Backup FRC
    CLK3CON = 0x19282UL;
    CLK3CONbits.OSWEN = 1U;
#ifndef __MPLAB_DEBUGGER_SIMULATOR
    while(CLK3CONbits.OSWEN == 1U){};
#endif
}
