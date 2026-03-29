/**
 * @file config_bits.c
 * @brief Configuration Bits for dsPIC33AK512MPS512
 *
 * MCC Generated File - Modified for QSPI Emulation Project
 */

// Configuration bits for dsPIC33AK512MPS512

// FBOOT - Boot Configuration
#pragma config BTMODE = SINGLE          // Boot Mode - Single Boot

// FICD - In-Circuit Debug Configuration
#pragma config JTAGEN = OFF             // JTAG Enable - JTAG Disabled
#pragma config NOBTSWP = OFF            // No Boot Swap

// FCP - Code Protection
#pragma config CP = OFF                 // Code Protection - Disabled

// FDEVOPT - Device Options
#pragma config ALTI2C1 = OFF            // Alternate I2C1 Pins - Disabled
#pragma config SPI2PIN = OFF            // SPI2 Pins - Default

// FWDT - Watchdog Timer
#pragma config WDTEN = SW               // WDT Enable - Software controlled
#pragma config WDTRSTEN = ON            // WDT Reset Enable - Enabled

// FCFGPRA0 - Config Protection Region A (if needed)
// #pragma config CPRA0 = OFF

/**
 * End of configuration bits
 */
