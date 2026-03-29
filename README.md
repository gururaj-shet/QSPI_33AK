# QSPI Emulation for dsPIC33AK512MPS512

This project demonstrates QSPI (Quad SPI) emulation on the dsPIC33AK512MPS512 microcontroller using GPIO bit-banging.

## Hardware Requirements

- **Development Board:** Explorer 16/32 Development Board (EV80L65A)
- **Processor Module:** dsPIC33AK512MPS512 GP DIM (EV74H48A)
- **Optional:** External QSPI Flash memory for testing

## Pin Configuration

| Function | Pin | Port |
|----------|-----|------|
| QSPI IO0 (MOSI) | RB0 | Port B bit 0 |
| QSPI IO1 (MISO) | RB1 | Port B bit 1 |
| QSPI IO2 | RB2 | Port B bit 2 |
| QSPI IO3 | RB3 | Port B bit 3 |
| QSPI CLK | RB4 | Port B bit 4 |
| QSPI CS# | RB5 | Port B bit 5 |
| UART1 TX | RC1 (RP49) | Port C bit 1 |
| UART1 RX | RC0 (RP48) | Port C bit 0 |
| LED D3 | RA0 | Port A bit 0 |
| LED D4 | RA1 | Port A bit 1 |

## Building the Project

### Prerequisites

1. **XC-DSC Compiler** - Download from [Microchip website](https://www.microchip.com/mplab/compilers)
2. **dsPIC33AK-MP DFP** - Device Family Pack (installed via MPLAB X or pack manager)

### Using Build Script (Windows)

```batch
build.bat
```

### Using Makefile

```bash
make all
```

### Using MPLAB X IDE

1. Open MPLAB X IDE
2. Create new project for dsPIC33AK512MPS512
3. Add all source files from `mcc_generated_files/` and `main.c`
4. Build (F11)

## Project Structure

```
QSPI_33AK/
├── main.c                          # Main application
├── Makefile                        # Build makefile
├── build.bat                       # Windows build script
├── mcc_generated_files/
│   ├── system/
│   │   ├── clock.h                # Clock definitions
│   │   ├── pins.h                 # Pin definitions
│   │   ├── system.h               # System header
│   │   └── src/
│   │       ├── config_bits.c      # Configuration bits
│   │       ├── clock.c            # Clock initialization
│   │       ├── pins.c             # Pin initialization
│   │       └── system.c           # System initialization
│   ├── uart/
│   │   ├── uart1.h                # UART1 header
│   │   └── src/
│   │       └── uart1.c            # UART1 driver
│   ├── timer/
│   │   ├── tmr1.h                 # Timer1 header
│   │   └── src/
│   │       └── tmr1.c             # Timer1 driver
│   └── qspi/
│       ├── qspi_emu.h             # QSPI emulation header
│       └── src/
│           └── qspi_emu.c         # QSPI emulation driver
├── pc_tools/
│   ├── requirements.txt           # Python dependencies
│   ├── serial_terminal.py         # Serial terminal
│   └── qspi_scope_simulator.py    # Scope simulator GUI
└── dist/                          # Output directory
    ├── QSPI_33AK.hex             # Programmable HEX file
    └── QSPI_33AK.elf             # Debug ELF file
```

## Usage

### Serial Terminal

Connect to the board via USB-UART (115200 baud) and use the interactive menu:

```
=== QSPI Demo Menu ===
1 - Run full QSPI demo
2 - Run self-test
3 - Read JEDEC ID
4 - Read status register
5 - Generate scope patterns
6 - Print debug info
R - Reset system
? - Show this menu
```

### PC Tools

#### Serial Terminal

```bash
cd pc_tools
pip install -r requirements.txt
python serial_terminal.py COM3 115200
```

#### Scope Simulator

```bash
python qspi_scope_simulator.py COM3 115200
```

## QSPI Modes Supported

- **Standard SPI (1-bit):** Traditional SPI with MOSI/MISO
- **Dual SPI (2-bit):** Uses IO0 and IO1 for bidirectional data
- **Quad SPI (4-bit):** Uses all four IO lines for maximum throughput

## How QSPI Emulation Works

The dsPIC33AK512MPS512 does not have a dedicated QSPI hardware peripheral. This project emulates QSPI functionality using two different approaches:

### 1. GPIO Bit-Banging (Primary Method)

Located in `mcc_generated_files/qspi/src/qspi_emu.c`, this approach manually toggles GPIO pins to generate the QSPI protocol signals.

**Standard SPI Mode (1-bit):**

```
For each bit (MSB first):
  1. Set IO0 (MOSI) to the TX data bit
  2. Wait for setup time
  3. Set CLK HIGH (rising edge - slave samples data)
  4. Read IO1 (MISO) into RX data
  5. Wait for hold time
  6. Set CLK LOW (falling edge)
```

**Quad Mode (4-bit):**

In quad mode, data is transferred 4 bits (one nibble) per clock cycle using all four IO lines:

```
For each nibble:
  1. Set IO0-IO3 to the 4-bit nibble value
  2. Generate clock pulse (HIGH then LOW)

One byte = 2 clock cycles (high nibble, then low nibble)
```

**Timing Control:**

The clock frequency is controlled by a calculated delay loop:
```c
clockDelayCycles = FCY / (2 * desiredFrequency)
```
At 100 MHz Fcy, for a 1 MHz QSPI clock, each half-period is 50 instruction cycles.

### 2. Peripheral-Assisted Emulation (Advanced Method)

Located in `src/qspi_emulation.c`, this approach achieves higher performance by combining multiple dsPIC33AK peripherals:

| Peripheral | Role |
|------------|------|
| **SPI Module** | Clock generation and serialization for command/address phases |
| **DMA** | High-speed data transfer without CPU overhead |
| **CLC** | Multiplexes data paths between SPI output and GPIO for mode switching |
| **PTG** | Precise timing synchronization for quad mode data shifts |

**Architecture:**

```
                    Standard Mode              Quad Mode
                    ─────────────              ─────────
                         │                         │
                         ▼                         ▼
                    ┌─────────┐              ┌─────────┐
TX Data ──────────▶│   SPI   │              │   DMA   │
                    │ Module  │              │ Channel │
                    └────┬────┘              └────┬────┘
                         │                        │
                         ▼                        ▼
                    ┌─────────────────────────────────┐
                    │     CLC (Data Path Multiplexer) │
                    │  Selects SPI or GPIO based on   │
                    │         current mode            │
                    └───────────────┬─────────────────┘
                                    │
                                    ▼
                              ┌───────────┐
                              │ IO0 - IO3 │ ──▶ To Flash
                              │    CLK    │
                              │    CS#    │
                              └───────────┘
```

**PTG Timing Sequence for Quad Mode:**

```
Step 0: Wait for software trigger
Step 1: Set CLK HIGH
Step 2: Delay (setup time)
Step 3: Trigger DMA to load next nibble onto IO pins
Step 4: Delay (hold time)
Step 5: Set CLK LOW
Step 6: Loop until transfer complete
```

### Comparison

| Aspect | Bit-Banging | Peripheral-Assisted |
|--------|-------------|---------------------|
| Max Speed | ~1-10 MHz | Higher (limited by DMA/PTG) |
| CPU Load | High (busy loop) | Low (hardware handles transfers) |
| Code Complexity | Simple | More complex peripheral setup |
| Portability | Works on any MCU | Requires specific peripherals |

## Supported Flash Commands

| Command | Code | Description |
|---------|------|-------------|
| Read JEDEC ID | 0x9F | Read manufacturer and device ID |
| Read Status | 0x05 | Read status register |
| Write Enable | 0x06 | Enable write operations |
| Read Data | 0x03 | Standard read |
| Fast Read | 0x0B | Fast read with dummy cycles |
| Quad Read | 0x6B | Quad output fast read |
| Page Program | 0x02 | Write up to 256 bytes |
| Sector Erase | 0x20 | Erase 4KB sector |
| Chip Erase | 0xC7 | Erase entire chip |

## Clock Configuration

- **System Clock (Fosc):** 200 MHz
- **Instruction Clock (Fcy):** 100 MHz
- **PLL Source:** Internal FRC (8 MHz)

## License

Copyright (c) Microchip Technology Inc. All rights reserved.
