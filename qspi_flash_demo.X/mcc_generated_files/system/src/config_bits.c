/**
 * CONFIGURATION_BITS Generated Driver Source File
 *
 * @file      config_bits.c
 * @brief     Device Configuration Bits for dsPIC33AK512MPS512
 * @skipline  Device : dsPIC33AK512MPS512
 */

/*
 * Copyright (c) 2025 Microchip Technology Inc. and its subsidiaries.
 * Subject to your compliance with these terms, you may use Microchip
 * software and any derivatives exclusively with Microchip products.
 */

// Configuration bits: selected for QSPI Flash Demo

// FCP
#pragma config FCP_CP = OFF
#pragma config FCP_CRC = OFF
#pragma config FCP_WPUCA = OFF

// FICD
#pragma config FICD_JTAGEN = OFF
#pragma config FICD_NOBTSWP = OFF

// FDEVOPT
#pragma config FDEVOPT_ALTI2C1 = OFF
#pragma config FDEVOPT_ALTI2C2 = OFF
#pragma config FDEVOPT_ALTI2C3 = OFF
#pragma config FDEVOPT_BISTDIS = OFF
#pragma config FDEVOPT_SPI2PIN = OFF

// FWDT
#pragma config FWDT_WINDIS = ON
#pragma config FWDT_SWDTMPS = PS2147483648
#pragma config FWDT_RCLKSEL = BFRC256
#pragma config FWDT_RWDTPS = PS2147483648
#pragma config FWDT_WDTWIN = WIN25
#pragma config FWDT_WDTEN = SW
#pragma config FWDT_WDTRSTEN = ON
#pragma config FWDT_WDTNVMSTL = ON

// FPR0CTRL - FPR7CTRL: Protection disabled
#pragma config FPR0CTRL_RDIS = ON
#pragma config FPR0CTRL_ERAO = ON
#pragma config FPR0CTRL_EX = ON
#pragma config FPR0CTRL_RD = ON
#pragma config FPR0CTRL_WR = ON
#pragma config FPR0CTRL_CRC = ON
#pragma config FPR0CTRL_RTYPE = FIRMWARE
#pragma config FPR0CTRL_PSEL = BOTH
#pragma config FPR0ST_START = 0x7ff
#pragma config FPR0END_END = 0x7ff

#pragma config FPR1CTRL_RDIS = ON
#pragma config FPR1CTRL_ERAO = ON
#pragma config FPR1CTRL_EX = ON
#pragma config FPR1CTRL_RD = ON
#pragma config FPR1CTRL_WR = ON
#pragma config FPR1CTRL_CRC = ON
#pragma config FPR1CTRL_RTYPE = FIRMWARE
#pragma config FPR1CTRL_PSEL = BOTH
#pragma config FPR1ST_START = 0x7ff
#pragma config FPR1END_END = 0x7ff

#pragma config FPR2CTRL_RDIS = ON
#pragma config FPR2CTRL_ERAO = ON
#pragma config FPR2CTRL_EX = ON
#pragma config FPR2CTRL_RD = ON
#pragma config FPR2CTRL_WR = ON
#pragma config FPR2CTRL_CRC = ON
#pragma config FPR2CTRL_RTYPE = FIRMWARE
#pragma config FPR2CTRL_PSEL = BOTH
#pragma config FPR2ST_START = 0x7ff
#pragma config FPR2END_END = 0x7ff

#pragma config FPR3CTRL_RDIS = ON
#pragma config FPR3CTRL_ERAO = ON
#pragma config FPR3CTRL_EX = ON
#pragma config FPR3CTRL_RD = ON
#pragma config FPR3CTRL_WR = ON
#pragma config FPR3CTRL_CRC = ON
#pragma config FPR3CTRL_RTYPE = FIRMWARE
#pragma config FPR3CTRL_PSEL = BOTH
#pragma config FPR3ST_START = 0x7ff
#pragma config FPR3END_END = 0x7ff

#pragma config FPR4CTRL_RDIS = ON
#pragma config FPR4CTRL_ERAO = ON
#pragma config FPR4CTRL_EX = ON
#pragma config FPR4CTRL_RD = ON
#pragma config FPR4CTRL_WR = ON
#pragma config FPR4CTRL_CRC = ON
#pragma config FPR4CTRL_RTYPE = FIRMWARE
#pragma config FPR4CTRL_PSEL = BOTH
#pragma config FPR4ST_START = 0x7ff
#pragma config FPR4END_END = 0x7ff

#pragma config FPR5CTRL_RDIS = ON
#pragma config FPR5CTRL_ERAO = ON
#pragma config FPR5CTRL_EX = ON
#pragma config FPR5CTRL_RD = ON
#pragma config FPR5CTRL_WR = ON
#pragma config FPR5CTRL_CRC = ON
#pragma config FPR5CTRL_RTYPE = FIRMWARE
#pragma config FPR5CTRL_PSEL = BOTH
#pragma config FPR5ST_START = 0x7ff
#pragma config FPR5END_END = 0x7ff

#pragma config FPR6CTRL_RDIS = ON
#pragma config FPR6CTRL_ERAO = ON
#pragma config FPR6CTRL_EX = ON
#pragma config FPR6CTRL_RD = ON
#pragma config FPR6CTRL_WR = ON
#pragma config FPR6CTRL_CRC = ON
#pragma config FPR6CTRL_RTYPE = FIRMWARE
#pragma config FPR6CTRL_PSEL = BOTH
#pragma config FPR6ST_START = 0x7ff
#pragma config FPR6END_END = 0x7ff

#pragma config FPR7CTRL_RDIS = ON
#pragma config FPR7CTRL_ERAO = ON
#pragma config FPR7CTRL_EX = ON
#pragma config FPR7CTRL_RD = ON
#pragma config FPR7CTRL_WR = ON
#pragma config FPR7CTRL_CRC = ON
#pragma config FPR7CTRL_RTYPE = FIRMWARE
#pragma config FPR7CTRL_PSEL = BOTH
#pragma config FPR7ST_START = 0x7ff
#pragma config FPR7END_END = 0x7ff

// FIRT
#pragma config FIRT_IRT = OFF

// FSECDBG
#pragma config FSECDBG_SECDBG = OFF

// FPED
#pragma config FPED_ICSPPED = OFF

// FEPUCB
#pragma config FEPUCB_EPUCB = 0xffffffff

// FWPUCB
#pragma config FWPUCB_WPUCB = 0xffffffff

// FBOOT
#pragma config FBOOT_BTMODE = SINGLE
#pragma config FBOOT_PROG = OFF
