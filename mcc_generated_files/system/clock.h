/**
 * @file clock.h
 * @brief Clock Configuration for dsPIC33AK512MPS512
 */

#ifndef CLOCK_H
#define CLOCK_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/* System Clock Frequency (using FRC without PLL) */
#define CLOCK_SystemFrequencyGet()      (8000000UL)
#define CLOCK_PeripheralFrequencyGet()  (4000000UL)
#define CLOCK_InstructionFrequencyGet() (4000000UL)

/* FCY - Instruction Cycle Frequency (Fosc/2 = 8MHz/2 = 4MHz) */
#define FCY                             (4000000UL)

/**
 * @brief Initialize the system clock
 */
void CLOCK_Initialize(void);

/**
 * @brief Check if PLL is locked
 * @return true if locked, false otherwise
 */
bool CLOCK_PLL1IsLocked(void);

#endif /* CLOCK_H */
