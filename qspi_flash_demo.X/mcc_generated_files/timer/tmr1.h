/**
 * TMR1 Generated Driver Header File
 *
 * @file      tmr1.h
 * @brief     Timer1 for system tick
 * @skipline  Device : dsPIC33AK512MPS512
 */

#ifndef TMR1_H
#define TMR1_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize Timer1 for 1ms tick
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
 * @brief Delay in milliseconds
 * @param ms Number of milliseconds to delay
 */
void TMR1_DelayMs(uint32_t ms);

/**
 * @brief Delay in microseconds (blocking)
 * @param us Number of microseconds to delay
 */
void TMR1_DelayUs(uint32_t us);

/**
 * @brief Register timeout callback
 * @param callback Function to call on timeout
 */
void TMR1_TimeoutCallbackRegister(void (*callback)(void));

/**
 * @brief Default tick callback (increments systemTick)
 */
void TMR1_TickCallback(void);

/**
 * @brief Convenience macros for delay functions
 */
#define DelayMs(x)  TMR1_DelayMs(x)
#define DelayUs(x)  TMR1_DelayUs(x)

#endif /* TMR1_H */
