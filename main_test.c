/**
 * @file main_test.c
 * @brief Simple LED blink test for dsPIC33AK512MPS512
 *
 * Minimal test - just blinks LED without complex initialization
 */

#include <xc.h>
#include <stdint.h>

/* Simple delay using NOPs */
void delay(uint32_t count)
{
    volatile uint32_t i;
    for (i = 0; i < count; i++)
    {
        __asm__ volatile ("nop");
    }
}

int main(void)
{
    /* Disable analog on Port C */
    ANSELC = 0x0000UL;

    /* Configure RC8 as output (LED0 on DIM) */
    TRISC &= ~(1UL << 8);

    /* Turn LED on initially */
    LATC |= (1UL << 8);

    /* Simple blink loop - no PLL, no peripherals */
    while (1)
    {
        /* Toggle LED */
        LATC ^= (1UL << 8);

        /* Simple delay */
        delay(500000);
    }

    return 0;
}
