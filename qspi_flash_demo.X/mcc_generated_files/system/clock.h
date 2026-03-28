/**
 * CLOCK Generated Driver Header File
 *
 * @file      clock.h
 * @brief     Clock configuration definitions
 * @skipline  Device : dsPIC33AK512MPS512
 */

#ifndef CLOCK_H
#define CLOCK_H

#include <stdint.h>

/**
 * @brief System clock frequency in Hz
 */
#define CLOCK_SystemFrequencyGet()      (200000000UL)

/**
 * @brief Peripheral clock frequency in Hz
 */
#define CLOCK_PeripheralFrequencyGet()  (100000000UL)

/**
 * @brief Instruction cycle frequency (Fcy = Fosc/2)
 */
#define FCY                             (100000000UL)

/**
 * @brief Initialize system clocks
 */
void CLOCK_Initialize(void);

#endif /* CLOCK_H */
