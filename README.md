# QSPI Flash Demo for dsPIC33AK512MPS512

## Overview

This demo application demonstrates **SPI flash memory communication** using **GPIO bit-bang emulation** on the dsPIC33AK512MPS512 microcontroller. The project reads data from an SST26VF016B 16Mbit SPI flash memory and includes a software-based logic analyzer for visualizing SPI waveforms.

### Key Features

- GPIO bit-bang SPI implementation (no hardware SPI peripheral used)
- JEDEC ID detection and device identification
- Standard SPI read operations from flash memory
- Software logic analyzer with Python GUI for waveform visualization
- UART debug output at 115200 baud

---

## Hardware Configuration

### Development Platform

| Component | Description |
|-----------|-------------|
| **Development Board** | dsPIC33 Curiosity Platform Development Board |
| **Processor Module** | dsPIC33AK512MPS512 General Purpose DIM (128-pin TQFP) |
| **Flash Memory** | SST26VF016B 16Mbit SPI Flash (on Curiosity Platform) |
| **Debug Interface** | PKOB4 (on-board debugger) |

### SPI Pin Connections

The SPI interface uses GPIO pins configured for bit-bang operation:

| Signal | Pin | Port | RP Number | Description |
|--------|-----|------|-----------|-------------|
| **SCK** | RE1 | PORTE.1 | RP66 | Serial Clock (output) |
| **CS#** | RD15 | PORTD.15 | RP64 | Chip Select, active low (output) |
| **MOSI/IO0** | RA12 | PORTA.12 | RP13 | Master Out / Data IO0 (output) |
| **MISO/IO1** | RA13 | PORTA.13 | RP14 | Master In / Data IO1 (input) |
| **WP#/IO2** | RE3 | PORTE.3 | RP68 | Write Protect (directly active) |
| **HOLD#/IO3** | RE0 | PORTE.0 | RP65 | Hold (directly active) |

### UART Debug Connection

| Signal | Pin | Description |
|--------|-----|-------------|
| **U1TX** | RH1 (RP114) | UART transmit to PC |
| **U1RX** | RD1 (RP50) | UART receive from PC |

**Baud Rate:** 115200, 8N1

---

## System Architecture

### Clock Configuration

```
External Crystal: 8 MHz
                    │
                    ▼
              ┌─────────────┐
              │   PLL2      │
              │  8MHz x 25  │
              └─────────────┘
                    │
                    ▼
            System Clock: 200 MHz
                    │
                    ▼
         Instruction Cycle: 100 MHz (Fcy)
```

### Peripherals Used

| Peripheral | Purpose |
|------------|---------|
| **GPIO (Ports A, D, E)** | SPI signal generation and sampling |
| **Timer1** | Millisecond delay generation |
| **UART1** | Debug output and user commands |

---

## SPI Bit-Bang Implementation

### Why Bit-Bang?

This demo uses GPIO bit-bang instead of the hardware SPI peripheral to:
1. Demonstrate low-level SPI protocol understanding
2. Provide flexibility for custom timing requirements
3. Enable precise control for logic analyzer capture
4. Serve as an educational reference for SPI communication

### SPI Mode 0 Protocol

The implementation uses **SPI Mode 0** (CPOL=0, CPHA=0):

```
        ┌───┐   ┌───┐   ┌───┐   ┌───┐   ┌───┐   ┌───┐   ┌───┐   ┌───┐
SCK  ───┘   └───┘   └───┘   └───┘   └───┘   └───┘   └───┘   └───┘   └───
        │       │       │       │       │       │       │       │
MOSI ───┼───────┼───────┼───────┼───────┼───────┼───────┼───────┼───────
      bit7    bit6    bit5    bit4    bit3    bit2    bit1    bit0
        │       │       │       │       │       │       │       │
        ▲       ▲       ▲       ▲       ▲       ▲       ▲       ▲
     Sample  Sample  Sample  Sample  Sample  Sample  Sample  Sample
      MISO    MISO    MISO    MISO    MISO    MISO    MISO    MISO
```

- **Clock Idle State:** LOW
- **Data Setup:** Before rising edge
- **Data Sample:** On rising edge
- **Data Hold:** After rising edge

### Timing Control

Clock timing is achieved using `Nop()` instructions:

```c
#define CLOCK_DELAY()   { \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); Nop(); \
    ... (64 Nops total) \
}
```

At 200 MHz system clock (5ns per instruction):
- 64 Nops = ~320ns delay
- Results in approximately **1 MHz SPI clock**

### Byte Transmission

```c
void QSPI_SendByte(uint8_t data)
{
    for (i = 0; i < 8; i++)
    {
        // Set MOSI based on MSB
        if (data & 0x80)
            QSPI_IO0_HIGH();
        else
            QSPI_IO0_LOW();

        data <<= 1;

        // Generate clock pulse
        CLOCK_DELAY();
        QSPI_SCK_HIGH();    // Rising edge - flash samples data
        CLOCK_DELAY();
        QSPI_SCK_LOW();     // Falling edge
    }
}
```

### Byte Reception

```c
uint8_t QSPI_ReceiveByte(void)
{
    uint8_t data = 0;

    for (i = 0; i < 8; i++)
    {
        data <<= 1;

        CLOCK_DELAY();
        QSPI_SCK_HIGH();    // Rising edge
        CLOCK_DELAY();

        // Sample MISO
        if (QSPI_IO1_READ())
            data |= 0x01;

        QSPI_SCK_LOW();     // Falling edge
    }

    return data;
}
```

---

## SST26VF016B Flash Memory

### Device Specifications

| Parameter | Value |
|-----------|-------|
| **Capacity** | 16 Mbit (2 MB) |
| **Organization** | 2,097,152 x 8 bits |
| **Page Size** | 256 bytes |
| **Sector Size** | 4 KB |
| **Block Size** | 64 KB |
| **Max SPI Clock** | 104 MHz (High-Speed Read) |
| **JEDEC ID** | BF 26 12 |

### Supported Commands (Used in Demo)

| Command | Opcode | Description |
|---------|--------|-------------|
| READ | 0x03 | Read data (up to 40 MHz) |
| RDID | 0x9F | Read JEDEC ID |
| RDSR | 0x05 | Read Status Register |
| RSTEN | 0x66 | Reset Enable |
| RST | 0x99 | Reset Memory |

### SPI Read Transaction

```
CS# ▔▔▔▔▔▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▁▔▔▔▔▔
         │                                                     │
         │  ┌─────────┐ ┌─────────────────────┐ ┌───────────┐ │
         │  │ Command │ │    24-bit Address   │ │   Data    │ │
         │  │  0x03   │ │ A23-A16 A15-A8 A7-A0│ │  bytes    │ │
         │  └─────────┘ └─────────────────────┘ └───────────┘ │
         │   8 clocks      24 clocks             N x 8 clocks │
         └────────────────────────────────────────────────────┘
```

---

## Code Structure

### Directory Layout

```
qspi_flash_demo.X/
├── main.c                              # Main application
├── mcc_generated_files/
│   ├── system/
│   │   ├── pins.h                      # GPIO pin definitions and macros
│   │   ├── src/
│   │   │   ├── pins.c                  # GPIO initialization
│   │   │   ├── clock.c                 # Clock configuration (200 MHz)
│   │   │   ├── system.c                # System initialization
│   │   │   ├── config_bits.c           # Device configuration
│   │   │   └── interrupt.c             # Interrupt management
│   │   └── system.h
│   ├── qspi_driver/
│   │   ├── qspi_flash.h                # Flash driver API and constants
│   │   ├── qspi_flash.c                # SPI bit-bang implementation
│   │   └── spi_capture.h               # Logic analyzer capture definitions
│   ├── uart/
│   │   ├── uart1.h                     # UART API
│   │   └── src/uart1.c                 # UART implementation
│   ├── timer/
│   │   ├── tmr1.h                      # Timer API
│   │   └── src/tmr1.c                  # Timer1 for delays
│   ├── dma/                            # DMA stubs (not used)
│   └── ptg/                            # PTG stubs (not used)
└── nbproject/                          # MPLAB X project files
```

### Key Source Files

#### main.c

Main application entry point and demo logic.

| Function | Description |
|----------|-------------|
| `main()` | Initializes system, reads JEDEC ID, runs demos |
| `PrintBanner()` | Displays welcome message and pin configuration |
| `PrintJEDECID()` | Formats and prints JEDEC ID information |
| `PrintHexDump()` | Displays memory contents in hex dump format |
| `DemoStandardRead()` | Demonstrates reading 64 bytes from flash |
| `ScopeTestMode()` | Continuous reads for oscilloscope testing |
| `PrintPeriodicRead()` | Reads from addresses 0x00, 0x10, 0x20, 0x30 |
| `CheckUARTCommands()` | Handles user input commands |
| `HandleCaptureCommand()` | Triggers logic analyzer capture |

#### qspi_flash.c

SPI flash driver with bit-bang implementation.

| Function | Description |
|----------|-------------|
| `QSPI_Initialize()` | Configures GPIO pins, resets flash |
| `QSPI_Reset()` | Sends reset sequence to flash |
| `QSPI_ReadJEDECID()` | Reads manufacturer and device ID |
| `QSPI_ReadStatusRegister()` | Reads flash status register |
| `QSPI_IsBusy()` | Checks if flash is busy |
| `QSPI_WaitReady()` | Waits for flash to become ready |
| `QSPI_Read()` | Reads data from flash memory |
| `QSPI_SendByte()` | Transmits one byte (bit-bang) |
| `QSPI_ReceiveByte()` | Receives one byte (bit-bang) |
| `SPI_Capture_Init()` | Initializes capture buffer |
| `SPI_Capture_Start()` | Starts pin sampling |
| `SPI_Capture_Stop()` | Stops pin sampling |
| `SPI_Capture_Sample()` | Samples CS, SCK, MOSI, MISO states |
| `SPI_Capture_Read()` | Performs read while capturing pins |
| `SPI_Capture_SendToUART()` | Sends capture data to PC |

#### pins.c

GPIO configuration for QSPI interface.

| Function | Description |
|----------|-------------|
| `PINS_Initialize()` | Configures all GPIO directions and initial states |
| `PINS_QSPI_SingleModeEnable()` | Sets pins for standard SPI mode |
| `PINS_QSPI_QuadModeEnable()` | Sets all data pins as outputs |
| `PINS_QSPI_QuadReadMode()` | Sets all data pins as inputs |

#### uart1.c

UART driver for debug output.

| Function | Description |
|----------|-------------|
| `UART1_Initialize()` | Configures UART at 115200 baud |
| `UART1_Write()` | Transmits single byte |
| `UART1_WriteString()` | Transmits null-terminated string |
| `UART1_WriteHex8/16/32()` | Transmits values as hex strings |
| `UART1_IsRxReady()` | Checks if data available |
| `UART1_Read()` | Receives single byte |

#### tmr1.c

Timer driver for delays.

| Function | Description |
|----------|-------------|
| `TMR1_Initialize()` | Configures Timer1 for 1ms ticks |
| `DelayMs()` | Blocking millisecond delay |
| `DelayUs()` | Blocking microsecond delay |

---

## Software Logic Analyzer

### Overview

The demo includes a software-based logic analyzer that captures the actual GPIO pin states during SPI transactions and sends them to a PC for visualization.

### How It Works

1. **Capture Phase:** During an SPI read, the firmware samples all 4 pins (CS, SCK, MOSI, MISO) at each clock transition
2. **Storage:** Samples are stored in a 512-entry buffer
3. **Transfer:** Captured data is sent via UART in hex format
4. **Visualization:** Python GUI displays waveforms

### Capture Data Format

```
SPI_CAPTURE_START
SAMPLES:00E4
8888888C8E8C8E8C8A8E8A8E8A8E8A8E...
SPI_CAPTURE_END
```

Each hex digit encodes 4 pin states:
- Bit 3: CS
- Bit 2: SCK
- Bit 1: MOSI
- Bit 0: MISO

### Python GUI (spi_analyzer_gui.py)

Features:
- COM port selection and connection
- One-click capture triggering
- Real-time waveform display
- SPI byte decoding
- Serial log display

Requirements:
```bash
pip install pyserial matplotlib
```

Usage:
```bash
python spi_analyzer_gui.py
```

---

## How to Use This Demo

### Building and Programming

1. Open `qspi_flash_demo.X` in MPLAB X IDE
2. Select dsPIC33AK512MPS512 as target device
3. Build the project (Production > Build)
4. Connect Curiosity board via USB
5. Program the device (Production > Make and Program)

### Running the Demo

1. **Connect Terminal:**
   - Open serial terminal (PuTTY, Tera Term, etc.)
   - Select the Curiosity board's COM port
   - Configure: 115200 baud, 8N1

2. **Observe Output:**
   ```
   ================================================
     SPI Flash Demo - dsPIC33AK512MPS512
     Curiosity Platform Development Board
   ================================================

   SPI Interface (GPIO bit-bang):
     - SCK: RE1, CS: RD15
     - MOSI: RA12, MISO: RA13

   Initializing SPI Flash...
   SPI Flash initialized successfully.

   Reading JEDEC ID...
   JEDEC ID: BF 26 12
     Manufacturer: 0xBF (Microchip/SST)
     Device Type:  0x26
     Capacity:     0x12
   Device identified: SST26VF016B (16Mbit SPI Flash)

   === Standard SPI Read Demo ===
   Reading 0040 bytes from address 0x00000000...

   00000000: XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX XX  |................|
   ...
   ```

3. **Interactive Commands:**

   | Key | Action |
   |-----|--------|
   | `c` | Capture SPI transaction for logic analyzer |
   | `r` | Read flash immediately |
   | `h` | Show help |

### Using the Logic Analyzer GUI

1. Close the serial terminal (release COM port)
2. Run the Python GUI:
   ```bash
   cd path/to/QSPI_33AK
   python spi_analyzer_gui.py
   ```
3. Select COM port and click **Connect**
4. Click **Capture SPI (c)** to trigger a capture
5. View the waveforms showing CS, SCK, MOSI, MISO signals
6. Check the decoded bytes at the bottom

---

## Verification and Testing

### Expected JEDEC ID

```
JEDEC ID: BF 26 12
  Manufacturer: 0xBF (Microchip/SST)
  Device Type:  0x26 (26VF family)
  Capacity:     0x12 (16 Mbit)
```

### Verifying SPI Communication

1. **Consistent Reads:** Multiple reads from the same address should return identical data
2. **Non-Zero Data:** Flash should contain actual data (not all 0xFF or 0x00)
3. **Logic Analyzer:** Waveforms should show:
   - CS going LOW during transaction
   - SCK pulses (8 per byte)
   - MOSI showing 0x03 (READ command) followed by address
   - MISO showing data from flash

### Oscilloscope Verification

For hardware verification, probe these pins:
- **RE1 (SCK):** Should show clock pulses during transactions
- **RD15 (CS#):** Goes LOW during transactions, trigger on falling edge
- **RA12 (MOSI):** Data sent to flash
- **RA13 (MISO):** Data received from flash

---

## Testing with Real Oscilloscope

### Equipment Required

- Digital oscilloscope (2+ channels recommended, 4 channels ideal)
- Oscilloscope probes with ground clips
- Access to test points on Curiosity Platform board

### Probe Connection Points

| Channel | Signal | Pin | What to Observe |
|---------|--------|-----|-----------------|
| CH1 (Yellow) | CS# | RD15 | Transaction start/end trigger |
| CH2 (Blue) | SCK | RE1 | Clock pulses |
| CH3 (Purple) | MOSI | RA12 | Data to flash |
| CH4 (Green) | MISO | RA13 | Data from flash |

### Recommended Oscilloscope Settings

```
Timebase:     10 µs/div (to see full byte)
              or 1 µs/div (to see individual bits)

Voltage:      1 V/div (3.3V logic levels)

Trigger:      CH1 (CS#) - Falling Edge
              Level: 1.5V

Coupling:     DC coupling on all channels
```

### Test Procedure

**Step 1: Setup Trigger**
1. Connect CH1 probe to CS# (RD15)
2. Set trigger to falling edge at 1.5V
3. Set trigger mode to "Normal" (not Auto)

**Step 2: Capture Single Transaction**
1. Press 'r' on terminal to trigger a read
2. Scope should capture the SPI transaction
3. You should see CS# go LOW and stay LOW during transaction

**Step 3: Analyze Waveforms**

Expected waveform for READ command (0x03) from address 0x000000:

```
Time:    0µs    10µs   20µs   30µs   40µs   50µs   60µs   70µs
         │      │      │      │      │      │      │      │
    3.3V ┤▔▔▔▔▔▔┐                                          ┌▔▔▔▔
CS#      │      │                                          │
    0V   ┤      └──────────────────────────────────────────┘
         │
    3.3V ┤      ┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐┌┐
SCK      │      │││││││││││││││││││││││││││││││││││││││││││││
    0V   ┤▔▔▔▔▔▔┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└┘└
         │      │ 8 clks│ 8 clks│ 8 clks│ 8 clks│  data...
         │      │ CMD   │ ADDR2 │ ADDR1 │ ADDR0 │
    3.3V ┤      │     ┌─┐
MOSI     │      └─────┘ └───────────────────────────────────
    0V   ┤▔▔▔▔▔▔      ▲ ▲
         │            │ │
         │          bit1 bit0 of 0x03 (READ cmd = 00000011)
         │
    3.3V ┤                              ┌─┐ ┌─┐   ┌───┐
MISO     │      ────────────────────────┘ └─┘ └───┘   └─────
    0V   ┤      (don't care during cmd) │  actual data bits
```

### What to Verify

| Check | Expected | Problem If Not |
|-------|----------|----------------|
| CS# goes LOW | Sharp falling edge | GPIO not configured as output |
| CS# stays LOW | Constant during transaction | CS toggling incorrectly |
| SCK pulses | 8 pulses per byte | Clock not generating |
| SCK frequency | ~1 MHz | Timing incorrect |
| MOSI first byte | 0x03 pattern (00000011) | Wrong command sent |
| MISO has data | Varying pattern after address | Flash not responding |

### Measuring SPI Clock Frequency

1. Zoom to show 2-3 SCK pulses
2. Use cursor measurement between rising edges
3. Calculate: Frequency = 1 / Period

**Expected:** ~1 MHz (period ~1 µs)

### Decoding SPI Data Manually

To decode a byte from the waveform:

1. Find the 8 clock pulses for that byte
2. At each rising edge of SCK, note if MOSI (or MISO) is HIGH (1) or LOW (0)
3. Write down the 8 bits from first to last (MSB first)
4. Convert binary to hex

**Example:** Reading MOSI during command byte
```
Clock:  1  2  3  4  5  6  7  8
MOSI:   0  0  0  0  0  0  1  1
        ─────────────────────────
Binary: 0b00000011 = 0x03 (READ command) ✓
```

### Advanced: Using Scope's SPI Decoder

Many modern oscilloscopes have built-in SPI protocol decoders:

1. Enable SPI decode (usually under "Serial" or "Protocol" menu)
2. Assign channels:
   - Clock: CH2 (SCK)
   - MOSI: CH3
   - MISO: CH4
   - CS: CH1 (optional)
3. Set SPI parameters:
   - Bit Order: MSB First
   - Clock Polarity: Low (CPOL=0)
   - Clock Phase: First Edge (CPHA=0)
   - Word Size: 8 bits

The decoder will show hex values for each byte transferred.

### Continuous Capture Mode

The demo includes a "Scope Test Mode" that runs for 10 seconds:

1. Start the demo fresh (reset the board)
2. Wait for "Starting continuous reads NOW..."
3. Set scope trigger and capture multiple transactions
4. Verify consistent timing across transactions

---

## Troubleshooting

| Symptom | Possible Cause | Solution |
|---------|----------------|----------|
| No UART output | Wrong COM port or baud rate | Verify 115200 baud, correct port |
| JEDEC ID: FF FF FF | SPI not working | Check pin connections, verify TRISE settings |
| JEDEC ID: 00 00 00 | Flash not responding | Verify CS pin is toggling |
| All data reads 0xFF | Flash is erased | Normal for blank flash |
| Inconsistent reads | Timing issues | Increase CLOCK_DELAY Nop count |
| GUI not showing waveforms | COM port still in use | Close terminal before running GUI |

---

## References

- [SST26VF016B Datasheet](https://www.microchip.com/wwwproducts/en/SST26VF016B)
- [dsPIC33AK512MPS512 Datasheet](https://www.microchip.com/wwwproducts/en/dsPIC33AK512MPS512)
- [dsPIC33 Curiosity Platform User's Guide](https://www.microchip.com/development-tools)

---

## License

This demo code is provided for educational and evaluation purposes.

Copyright (c) 2024 Microchip Technology Inc.
