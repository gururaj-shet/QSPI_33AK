/**
 * @file system.h
 * @brief System Configuration for dsPIC33AK512MPS512
 *
 * Main system header that includes all peripheral drivers
 */

#ifndef SYSTEM_H
#define SYSTEM_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

/* Include all peripheral headers */
#include "clock.h"
#include "pins.h"
#include "../timer/tmr1.h"
#include "../uart/uart1.h"

/* ============================================================================
 * System Configuration
 * ============================================================================ */

#define SYSTEM_VERSION_MAJOR    1
#define SYSTEM_VERSION_MINOR    0
#define SYSTEM_VERSION_PATCH    0

/* ============================================================================
 * Function Prototypes
 * ============================================================================ */

/**
 * @brief Initialize all system peripherals
 *
 * Initializes clock, pins, timers, UART, and other peripherals
 * in the correct order.
 */
void SYSTEM_Initialize(void);

/**
 * @brief Get system tick count
 * @return Current tick count (milliseconds since startup)
 */
uint32_t SYSTEM_GetTick(void);

/**
 * @brief Delay for specified milliseconds
 * @param ms Milliseconds to delay
 */
void SYSTEM_DelayMs(uint32_t ms);

/**
 * @brief Delay for specified microseconds
 * @param us Microseconds to delay
 */
void SYSTEM_DelayUs(uint32_t us);

/**
 * @brief Enable global interrupts
 */
static inline void SYSTEM_InterruptEnable(void)
{
    __builtin_enable_interrupts();
}

/**
 * @brief Disable global interrupts
 */
static inline void SYSTEM_InterruptDisable(void)
{
    __builtin_disable_interrupts();
}

/**
 * @brief Software reset
 */
static inline void SYSTEM_Reset(void)
{
    __asm__ volatile ("reset");
}

#endif /* SYSTEM_H */
