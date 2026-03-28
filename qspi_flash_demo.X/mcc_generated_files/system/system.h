/**
 * SYSTEM Generated Driver Header File
 *
 * @file      system.h
 * @brief     System initialization header
 * @skipline  Device : dsPIC33AK512MPS512
 */

#ifndef SYSTEM_H
#define SYSTEM_H

#include <xc.h>
#include <stdint.h>
#include <stdbool.h>
#include "clock.h"
#include "pins.h"
#include "interrupt.h"

/**
 * @brief Initialize all system peripherals
 */
void SYSTEM_Initialize(void);

#endif /* SYSTEM_H */
