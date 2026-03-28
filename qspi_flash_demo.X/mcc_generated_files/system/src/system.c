/**
 * SYSTEM Generated Driver Source File
 *
 * @file      system.c
 * @brief     System initialization implementation
 * @skipline  Device : dsPIC33AK512MPS512
 */

#include "../system.h"
#include "../clock.h"
#include "../pins.h"
#include "../../uart/uart1.h"
#include "../../timer/tmr1.h"
#include "../../dma/dma.h"
#include "../../ptg/ptg.h"
#include "../interrupt.h"

void SYSTEM_Initialize(void)
{
    CLOCK_Initialize();
    PINS_Initialize();
    TMR1_Initialize();
    TMR1_Start();
    UART1_Initialize();
    DMA_Initialize();
    PTG_Initialize();
    INTERRUPT_GlobalEnable();
    INTERRUPT_Initialize();
}
