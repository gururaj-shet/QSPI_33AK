/**
 * INTERRUPT Generated Driver Source File
 *
 * @file      interrupt.c
 * @brief     Interrupt configuration implementation
 * @skipline  Device : dsPIC33AK512MPS512
 */

#include <xc.h>
#include "../interrupt.h"

void INTERRUPT_Initialize(void)
{
    // T1: Timer 1 interrupt
    // Priority: 4
    IPC6bits.T1IP = 4;
}
