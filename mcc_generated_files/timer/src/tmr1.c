/**
 * @file tmr1.c
 * @brief Timer1 Driver Implementation for dsPIC33AK512MPS512
 *
 * Uses dsPIC33AK register naming: T1CON, TMR1, PR1
 */

#include "../tmr1.h"
#include "../../system/clock.h"
#include <xc.h>

/* ============================================================================
 * Timer1 Implementation
 * ============================================================================ */

void TMR1_Initialize(void)
{
    /* Disable Timer1 for configuration */
    T1CONbits.ON = 0;

    /* Clear timer counter */
    TMR1 = 0x0UL;

    /* Configure T1CON register
     *
     * T1CON bits for dsPIC33AK:
     * - ON: Timer enable
     * - SIDL: Stop in idle mode
     * - TECS: Timer external clock select
     * - TGATE: Gated time accumulation enable
     * - TCKPS: Timer prescaler (0=1:1, 1=1:8, 2=1:64, 3=1:256)
     * - TSYNC: Timer synchronization
     * - TCS: Timer clock source (0=internal Fcy, 1=external)
     */
    T1CON = 0x0UL;

    /* Configure for internal clock with 1:1 prescaler */
    T1CONbits.TCS = 0;      /* Internal clock (Fcy = 100 MHz) */
    T1CONbits.TCKPS = 0;    /* 1:1 prescaler */
    T1CONbits.SIDL = 0;     /* Continue in idle mode */

    /* Set default period (1 ms at 100 MHz with 1:1 prescaler) */
    /* Period = Fcy / (Prescaler * Frequency) - 1 */
    /* For 1 kHz (1 ms): PR1 = 100,000,000 / (1 * 1000) - 1 = 99,999 */
    PR1 = 99999UL;

    /* Clear interrupt flag */
    IFS1bits.T1IF = 0;

    /* Set interrupt priority */
    IPC6bits.T1IP = TMR1_INTERRUPT_PRIORITY;

    /* Disable interrupt by default */
    IEC1bits.T1IE = 0;
}

void TMR1_Start(void)
{
    /* Clear counter */
    TMR1 = 0x0UL;

    /* Clear interrupt flag */
    IFS1bits.T1IF = 0;

    /* Enable Timer1 */
    T1CONbits.ON = 1;
}

void TMR1_Stop(void)
{
    /* Disable Timer1 */
    T1CONbits.ON = 0;
}

uint32_t TMR1_CounterGet(void)
{
    return TMR1;
}

void TMR1_CounterSet(uint32_t value)
{
    TMR1 = value;
}

void TMR1_PeriodSet(uint32_t period)
{
    PR1 = period;
}

uint32_t TMR1_PeriodGet(void)
{
    return PR1;
}

bool TMR1_PeriodHasElapsed(void)
{
    return (IFS1bits.T1IF == 1);
}

void TMR1_InterruptFlagClear(void)
{
    IFS1bits.T1IF = 0;
}

void TMR1_InterruptEnable(void)
{
    IEC1bits.T1IE = 1;
}

void TMR1_InterruptDisable(void)
{
    IEC1bits.T1IE = 0;
}

void TMR1_DelayUs(uint32_t us)
{
    /* For delays, use Timer1 in polling mode
     * At 100 MHz Fcy with 1:1 prescaler, 1 tick = 10 ns
     * For 1 us, need 100 ticks
     */
    uint32_t ticks = us * 100UL;

    /* Handle overflow by breaking into smaller chunks */
    while (ticks > 0)
    {
        uint32_t chunk = (ticks > 0xFFFFUL) ? 0xFFFFUL : ticks;

        /* Stop timer */
        T1CONbits.ON = 0;

        /* Set period */
        PR1 = chunk;

        /* Clear counter and flag */
        TMR1 = 0;
        IFS1bits.T1IF = 0;

        /* Start timer */
        T1CONbits.ON = 1;

        /* Wait for period match */
        while (IFS1bits.T1IF == 0);

        /* Stop timer */
        T1CONbits.ON = 0;

        ticks -= chunk;
    }
}

void TMR1_DelayMs(uint32_t ms)
{
    while (ms > 0)
    {
        TMR1_DelayUs(1000);
        ms--;
    }
}

/* Timer1 Interrupt Service Routine */
void __attribute__((interrupt, auto_psv)) _T1Interrupt(void)
{
    /* Clear interrupt flag */
    IFS1bits.T1IF = 0;

    /* User callback can be added here */
}
