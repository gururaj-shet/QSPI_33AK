/**
 * PTG Generated Driver Header File
 *
 * @file      ptg.h
 * @brief     Peripheral Trigger Generator for QSPI Clock
 * @skipline  Device : dsPIC33AK512MPS512
 *
 * The PTG is used to generate precise QSPI clock pulses that can be
 * synchronized with DMA transfers. The PTG runs independently of the
 * CPU and can toggle GPIO pins at precise intervals.
 */

#ifndef PTG_H
#define PTG_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>

/**
 * @brief Initialize PTG for QSPI clock generation
 */
void PTG_Initialize(void);

/**
 * @brief Start PTG clock generation
 * @param numClocks Number of clock pulses to generate
 */
void PTG_StartClocks(uint16_t numClocks);

/**
 * @brief Stop PTG clock generation
 */
void PTG_Stop(void);

/**
 * @brief Check if PTG is busy generating clocks
 * @return true if PTG is running
 */
bool PTG_IsBusy(void);

/**
 * @brief Set clock frequency
 * @param divider Clock divider (higher = slower clock)
 */
void PTG_SetClockDivider(uint16_t divider);

/**
 * @brief Generate a single clock pulse (for bit-bang mode)
 */
void PTG_PulseClock(void);

#endif /* PTG_H */
