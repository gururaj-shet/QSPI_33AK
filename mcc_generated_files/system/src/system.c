/**
 * @file system.c
 * @brief System Configuration Implementation for dsPIC33AK512MPS512
 */

#include "../system.h"
#include <xc.h>

/* System tick counter (incremented by Timer1 ISR if enabled) */
static volatile uint32_t systemTick = 0;

/* ============================================================================
 * System Implementation
 * ============================================================================ */

void SYSTEM_Initialize(void)
{
    /* Disable interrupts during initialization */
    __builtin_disable_interrupts();

    /* Initialize clock system first (200 MHz operation) */
    CLOCK_Initialize();

    /* Initialize pin configurations */
    PINS_Initialize();

    /* Initialize Timer1 for delays and system tick */
    TMR1_Initialize();

    /* Initialize UART1 for debug output */
    UART1_Initialize();

    /* Print startup message */
    UART1_WriteString("\r\n");
    UART1_WriteString("================================\r\n");
    UART1_WriteString("dsPIC33AK512MPS512 QSPI Demo\r\n");
    UART1_WriteString("System Clock: 200 MHz\r\n");
    UART1_WriteString("Peripheral Clock: 100 MHz\r\n");
    UART1_WriteString("UART Baud: 115200\r\n");
    UART1_WriteString("================================\r\n");

    /* Enable interrupts */
    __builtin_enable_interrupts();
}

uint32_t SYSTEM_GetTick(void)
{
    return systemTick;
}

void SYSTEM_DelayMs(uint32_t ms)
{
    TMR1_DelayMs(ms);
}

void SYSTEM_DelayUs(uint32_t us)
{
    TMR1_DelayUs(us);
}

/* System tick increment (call from Timer1 ISR if using tick-based timing) */
void SYSTEM_TickIncrement(void)
{
    systemTick++;
}
