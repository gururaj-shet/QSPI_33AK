/**
 * @file tmr1.h
 * @brief Timer1 Driver for dsPIC33AK512MPS512
 *
 * Provides timing services for QSPI emulation and general delays
 */

#ifndef TMR1_H
#define TMR1_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/* ============================================================================
 * Timer Configuration
 * ============================================================================ */

#define TMR1_INTERRUPT_PRIORITY     1

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/**
 * @brief Initialize Timer1 module
 */
void TMR1_Initialize(void);

/**
 * @brief Start Timer1
 */
void TMR1_Start(void);

/**
 * @brief Stop Timer1
 */
void TMR1_Stop(void);

/**
 * @brief Read Timer1 counter value
 * @return Current counter value
 */
uint32_t TMR1_CounterGet(void);

/**
 * @brief Set Timer1 counter value
 * @param value Counter value to set
 */
void TMR1_CounterSet(uint32_t value);

/**
 * @brief Set Timer1 period
 * @param period Period value
 */
void TMR1_PeriodSet(uint32_t period);

/**
 * @brief Get Timer1 period
 * @return Current period value
 */
uint32_t TMR1_PeriodGet(void);

/**
 * @brief Check if Timer1 has elapsed (period match)
 * @return true if period matched
 */
bool TMR1_PeriodHasElapsed(void);

/**
 * @brief Clear Timer1 interrupt flag
 */
void TMR1_InterruptFlagClear(void);

/**
 * @brief Enable Timer1 interrupt
 */
void TMR1_InterruptEnable(void);

/**
 * @brief Disable Timer1 interrupt
 */
void TMR1_InterruptDisable(void);

/**
 * @brief Blocking delay in microseconds
 * @param us Microseconds to delay
 */
void TMR1_DelayUs(uint32_t us);

/**
 * @brief Blocking delay in milliseconds
 * @param ms Milliseconds to delay
 */
void TMR1_DelayMs(uint32_t ms);

#endif /* TMR1_H */
