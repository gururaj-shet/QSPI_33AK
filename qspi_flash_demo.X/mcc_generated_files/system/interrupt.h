/**
 * INTERRUPT Generated Driver Header File
 *
 * @file      interrupt.h
 * @brief     Interrupt configuration
 * @skipline  Device : dsPIC33AK512MPS512
 */

#ifndef INTERRUPT_H
#define INTERRUPT_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Enable global interrupts
 */
inline static void INTERRUPT_GlobalEnable(void)
{
    __builtin_enable_interrupts();
}

/**
 * @brief Disable global interrupts
 */
inline static void INTERRUPT_GlobalDisable(void)
{
    __builtin_disable_interrupts();
}

/**
 * @brief Initialize interrupt controller
 */
void INTERRUPT_Initialize(void);

#endif /* INTERRUPT_H */
