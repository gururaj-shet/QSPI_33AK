/**
 * @file clock.c
 * @brief Clock Configuration Implementation for dsPIC33AK512MPS512
 *
 * Configures system clock for 200 MHz operation using internal FRC + PLL
 */

#include "../clock.h"
#include <xc.h>

void CLOCK_Initialize(void)
{
    /*
     * Simple Clock Configuration using FRC (no PLL)
     *
     * FRC = 8 MHz internal oscillator
     * Fosc = 8 MHz
     * Fcy = Fosc/2 = 4 MHz
     *
     * This is simpler and more reliable for initial testing.
     * PLL can be enabled later for higher performance.
     */

    /* Use FRC as clock source - no PLL configuration needed */
    /* The device starts with FRC by default */
}

bool CLOCK_PLL1IsLocked(void)
{
    return (OSCCTRLbits.PLL1RDY == 1);
}
