/**
 * TMR1 Generated Driver Source File
 *
 * @file      tmr1.c
 * @brief     Timer1 implementation for system tick
 * @skipline  Device : dsPIC33AK512MPS512
 */

#include <xc.h>
#include <stddef.h>
#include "../tmr1.h"

static void (*TMR1_TimeoutCallback)(void) = NULL;
static volatile uint32_t systemTick = 0;

void TMR1_Initialize(void)
{
    // Stop timer, clear all config
    T1CON = 0x0UL;

    // Clear counter
    TMR1 = 0x0UL;

    // Period for 1ms at 100MHz (no prescaler)
    // PR1 = 100,000,000 / 1000 - 1 = 99999
    PR1 = 0x1869FUL;

    // Register our callback
    TMR1_TimeoutCallbackRegister(&TMR1_TickCallback);

    // Clear interrupt flag
    IFS1bits.T1IF = 0;

    // Enable the interrupt
    IEC1bits.T1IE = 1;

    // Set interrupt priority
    IPC6bits.T1IP = 4;
}

void TMR1_Start(void)
{
    TMR1 = 0;
    T1CONbits.ON = 1;
}

void TMR1_Stop(void)
{
    T1CONbits.ON = 0;
}

void TMR1_DelayMs(uint32_t ms)
{
    uint32_t startTick = systemTick;
    while ((systemTick - startTick) < ms)
    {
        // Wait
    }
}

void TMR1_DelayUs(uint32_t us)
{
    // Simple busy-wait delay for microseconds
    // At 100MHz, each instruction cycle is 10ns
    // This is approximate
    uint32_t cycles = (us * 100) / 10;  // Adjust for overhead
    while (cycles--)
    {
        Nop();
    }
}

void TMR1_TimeoutCallbackRegister(void (*callback)(void))
{
    TMR1_TimeoutCallback = callback;
}

void TMR1_TickCallback(void)
{
    systemTick++;
}

void __attribute__((interrupt, no_auto_psv)) _T1Interrupt(void)
{
    IFS1bits.T1IF = 0;

    if (TMR1_TimeoutCallback != NULL)
    {
        TMR1_TimeoutCallback();
    }
}
