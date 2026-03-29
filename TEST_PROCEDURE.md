# QSPI Emulation Test Procedure

## dsPIC33AK512MPS512 GP DIM on Explorer 16/32

### Overview

This document provides a comprehensive test procedure to validate the QSPI emulation implementation on the dsPIC33AK512MPS512 microcontroller. The implementation uses the following peripherals:

- **SPI Module**: Base clock and standard mode data serialization
- **DMA**: High-speed data transfer without CPU intervention
- **CLC (Configurable Logic Cell)**: Data path multiplexing for quad mode
- **PTG (Peripheral Trigger Generator)**: Precise timing synchronization

### Target Hardware
- **GP DIM**: EV74H48A (dsPIC33AK512MPS512 General Purpose Dual In-line Module)
- **Base Board**: EV80L65A (Explorer 16/32 Development Board)

---

## Test Equipment Required

### Hardware

| Item | Description | Part Number |
|------|-------------|-------------|
| dsPIC33AK512MPS512 GP DIM | Plug-in module | EV74H48A |
| Explorer 16/32 Development Board | Base board with USB-UART | EV80L65A |
| QSPI Flash Memory (optional) | SST26VF032B, W25Q32, or similar | - |
| PICkit 5 or ICD 5 | Programming/Debugging tool | PG164150 |
| USB Cable | Type-A to Micro-B | - |
| Jumper wires | For external flash connections | As needed |

### Software

- MPLAB X IDE v6.20 or later
- XC16 Compiler v2.10 or later
- Python 3.8+ (for PC Scope Simulator)
- pyserial, matplotlib, numpy (Python packages)

### PC Scope Simulator (No Physical Scope Required!)

This project includes a **PC-based Scope Simulator** that displays QSPI waveforms
captured by the firmware. No physical oscilloscope or logic analyzer is needed!

**Setup:**
```bash
cd pc_tools
pip install -r requirements.txt
python qspi_scope_simulator.py
```

Or simply double-click `run_scope.bat`

---

## Pin Connections

### Explorer 16/32 Board Connections

#### USB-UART Debug (Built-in)
The Explorer 16/32 has an integrated USB-UART bridge (MCP2221) connected to:
- **UART TX**: RC1 (RP49)
- **UART RX**: RC0 (RP48)

Simply connect a USB cable to connector **J11** on the Explorer 16/32.

#### LEDs (Explorer 16/32)
| LED | Port | Description |
|-----|------|-------------|
| D3  | RA0  | Status LED (heartbeat) |
| D4  | RA1  | Error indicator |
| D5  | RA2  | Activity pattern |
| D6  | RA3  | Activity pattern |
| D7  | RA4  | Activity pattern |
| D8  | RA5  | Activity pattern |
| D9  | RA6  | Test pass indicator |
| D10 | RA7  | Test fail indicator |

### QSPI Emulation Pin Mapping (PICtail Plus Site)

| Function | Pin | RP# | Description |
|----------|-----|-----|-------------|
| IO0/MOSI | RB0 | RP32 | Data line 0 (MOSI in standard mode) |
| IO1/MISO | RB1 | RP33 | Data line 1 (MISO in standard mode) |
| IO2      | RB2 | RP34 | Data line 2 (Quad mode only) |
| IO3      | RB3 | RP35 | Data line 3 (Quad mode only) |
| CLK      | RB4 | RP36 | SPI Clock output |
| CS       | RB5 | -    | Chip Select (GPIO, directly controlled) |

### Flash Memory Connections (Optional)

If testing with external QSPI flash, connect to PICtail Plus connector J5:

```
dsPIC33AK512MPS512          QSPI Flash
      RB0 (IO0) ------------ SI/IO0
      RB1 (IO1) ------------ SO/IO1
      RB2 (IO2) ------------ WP/IO2
      RB3 (IO3) ------------ HOLD/IO3
      RB4 (CLK) ------------ SCK
      RB5 (CS)  ------------ CS#
      VDD       ------------ VCC (3.3V)
      VSS       ------------ GND
```

---

## PC Scope Simulator Setup

The PC Scope Simulator allows you to visualize QSPI waveforms without a physical oscilloscope.

### Installation

1. **Install Python 3.8+** from https://python.org

2. **Install dependencies:**
   ```bash
   cd pc_tools
   pip install -r requirements.txt
   ```

3. **Run the scope simulator:**
   ```bash
   python qspi_scope_simulator.py
   ```
   Or double-click `run_scope.bat`

### Using the Scope Simulator

1. Connect Explorer 16/32 to PC via USB (J11 connector)
2. Launch the scope simulator
3. Select the correct COM port (auto-detected if MCP2221)
4. Click "Connect"
5. Run tests on the board - waveforms will be captured and displayed

### Interactive Commands

From the serial terminal (or type in any terminal connected to the board):

| Key | Command |
|-----|---------|
| `r` | Re-run all tests |
| `w` | Run waveform demo |
| `i` | Read Flash JEDEC ID |
| `s` | Read Flash Status Register |
| `d` | Dump first 256 bytes of flash |
| `q` | Quad mode demo |
| `h` | Show help |

### Alternative: Simple Serial Terminal

If you just want to see the debug output without the graphical scope:
```bash
python serial_terminal.py COM3 115200
```

---

## Test Procedure

### Phase 1: Build Verification

#### Test 1.1: Project Compilation

**Objective**: Verify the project compiles without errors

**Steps**:
1. Open MPLAB X IDE
2. Open the QSPI_33AK project from `C:\Users\i69379\OneDrive - Microchip Technology Inc\Desktop\QSPI_33AK`
3. Select "Build Main Project" (F11)
4. Verify build completes successfully

**Expected Results**:
- BUILD SUCCESSFUL message
- No errors or warnings
- Output file `QSPI_33AK.hex` generated in dist folder

**Pass Criteria**: Zero compilation errors

---

### Phase 2: Hardware Initialization Tests

#### Test 2.1: System Clock Verification

**Objective**: Verify the system clock is configured correctly at 200 MHz

**Steps**:
1. Program the device
2. Set a breakpoint after `CLOCK_Initialize()`
3. Read OSCCON, CLKDIV, PLLFBD registers
4. Measure CLKO pin (if available) with oscilloscope

**Expected Results**:
- OSCCON.COSC = 0b011 (Primary with PLL)
- PLL locked (OSCCON.LOCK = 1)
- Fcy = 200 MHz (measure using timer or CLKO)

**Pass Criteria**: System clock within 1% of 200 MHz

---

#### Test 2.2: GPIO Pin Configuration

**Objective**: Verify QSPI pins are correctly configured

**Steps**:
1. Set breakpoint after `QSPI_GPIO_Initialize()`
2. Verify TRISB register values:
   - TRISB0-TRISB5 = 0 (outputs)
3. Verify ANSELB register values:
   - ANSELB0-ANSELB5 = 0 (digital)
4. Verify initial pin states:
   - LATB0-LATB4 = 0
   - LATB5 = 1 (CS deasserted)

**Expected Results**:
- All pins configured as digital outputs
- CS pin is high (deasserted)
- Data and clock pins are low

**Pass Criteria**: All pin configurations match expected values

---

### Phase 3: SPI Module Tests

#### Test 3.1: SPI Loopback Test

**Objective**: Verify basic SPI functionality (requires external loopback)

**Setup**:
1. Connect RB0 (SDO) to RB1 (SDI) with a jumper wire
2. Connect logic analyzer to RB0, RB1, RB4 (CLK), RB5 (CS)

**Steps**:
1. Run the application
2. Observe "Test 1: SPI Loopback" result in debug output
3. Capture waveform on logic analyzer

**Expected Results**:
- Transmitted data equals received data
- Clock frequency approximately 20 MHz
- CS active (low) during transfer
- Data valid on clock edges

**Logic Analyzer Verification**:
```
CLK:  ___|---|___|---|___|---|___|---|___
SDO:  ---<D7><D6><D5><D4><D3><D2><D1><D0>
SDI:  ---<D7><D6><D5><D4><D3><D2><D1><D0>
CS:   ---|_________________________________|---
```

**Pass Criteria**:
- All transmitted bytes received correctly
- Waveform timing matches SPI Mode 0 (CPOL=0, CPHA=0)

---

#### Test 3.2: SPI Clock Frequency Verification

**Objective**: Verify SPI clock frequency is accurate

**Steps**:
1. Configure SPI for 20 MHz operation
2. Measure clock frequency with oscilloscope
3. Repeat for 10 MHz and 5 MHz configurations

**Expected Results**:
| Target Frequency | Measured Frequency | Tolerance |
|-----------------|-------------------|-----------|
| 20 MHz | 20 MHz 100 kHz | 0.5% |
| 10 MHz | 10 MHz 50 kHz | 0.5% |
| 5 MHz | 5 MHz 25 kHz | 0.5% |

**Pass Criteria**: Clock frequency within 0.5% of target

---

### Phase 4: DMA Transfer Tests

#### Test 4.1: DMA TX Channel Test

**Objective**: Verify DMA transmit channel functionality

**Steps**:
1. Fill TX buffer with incrementing pattern (0x00-0xFF)
2. Configure DMA for 256-byte transfer
3. Start DMA and wait for completion
4. Verify DMAINT0.DONEF flag is set and cleared

**Expected Results**:
- DMA transfer completes without timeout
- All 256 bytes transferred on SPI bus
- Interrupt flag handled correctly

**Pass Criteria**: DMA TX completes successfully for 256 bytes

---

#### Test 4.2: DMA RX Channel Test

**Objective**: Verify DMA receive channel functionality

**Steps**:
1. Configure DMA RX for 256-byte receive
2. Perform SPI transfer with external device or loopback
3. Verify received data in RX buffer
4. Check DMAINT1.DONEF flag handling

**Expected Results**:
- All received bytes stored in RX buffer
- No buffer overflow
- Correct byte ordering

**Pass Criteria**: DMA RX captures all transferred bytes

---

#### Test 4.3: DMA Performance Test

**Objective**: Measure DMA transfer throughput

**Steps**:
1. Start timer before DMA transfer
2. Transfer 4096 bytes using DMA
3. Stop timer after transfer completes
4. Calculate throughput

**Expected Results**:
- Transfer time: ~1.64 ms at 20 MHz (4096 bytes / 2.5 MB/s)
- CPU utilization during transfer: < 5%

**Pass Criteria**:
- DMA achieves > 2 MB/s throughput
- CPU remains available during transfer

---

### Phase 5: CLC Data Path Tests

#### Test 5.1: CLC Standard Mode Passthrough

**Objective**: Verify CLC passes SPI signals in standard mode

**Steps**:
1. Set QSPI mode to STANDARD
2. Transmit test pattern (0xA5)
3. Monitor CLC outputs on logic analyzer
4. Verify CLC1 output matches SPI SDO

**Expected Results**:
- CLC1 output identical to SPI SDO
- No additional delay or distortion
- Clean signal edges

**Pass Criteria**: CLC output matches SPI output within 1 clock cycle

---

#### Test 5.2: CLC Quad Mode Output

**Objective**: Verify CLC multiplexes GPIO for quad mode

**Steps**:
1. Set QSPI mode to QUAD
2. Output nibble pattern (0x5, 0xA)
3. Monitor all 4 CLC outputs on logic analyzer
4. Verify parallel data output

**Expected Results**:
```
For nibble 0x5 (0101):
  IO0 (CLC1): 1
  IO1 (CLC2): 0
  IO2 (CLC3): 1
  IO3 (CLC4): 0

For nibble 0xA (1010):
  IO0 (CLC1): 0
  IO1 (CLC2): 1
  IO2 (CLC3): 0
  IO3 (CLC4): 1
```

**Pass Criteria**: All 4 data lines output correct nibble values

---

#### Test 5.3: CLC Mode Switching

**Objective**: Verify seamless switching between standard and quad modes

**Steps**:
1. Perform standard mode transfer
2. Switch to quad mode
3. Perform quad transfer
4. Switch back to standard mode
5. Perform another standard transfer

**Expected Results**:
- No glitches during mode transitions
- Data integrity maintained
- CLC gates switch correctly

**Pass Criteria**: Mode transitions complete without errors

---

### Phase 6: PTG Timing Tests

#### Test 6.1: PTG Clock Generation

**Objective**: Verify PTG generates correct timing signals

**Steps**:
1. Configure PTG for quad mode timing
2. Start PTG sequence
3. Measure generated clock on oscilloscope
4. Verify clock frequency matches configuration

**Expected Results**:
- Clock duty cycle: 50% 5%
- Clock jitter: < 5 ns
- Proper synchronization with data

**Pass Criteria**: PTG clock within 5% of target frequency

---

#### Test 6.2: PTG Trigger Generation

**Objective**: Verify PTG triggers DMA correctly

**Steps**:
1. Configure PTG to trigger DMA Channel 2
2. Set up DMA to transfer nibbles to LATB
3. Run PTG sequence for 8 nibbles (1 byte)
4. Verify all nibbles transferred

**Expected Results**:
- DMA triggered on each PTG clock cycle
- Correct number of transfers (2 nibbles per byte)
- Data correctly appears on IO0-IO3

**Pass Criteria**: PTG-triggered DMA completes successfully

---

#### Test 6.3: PTG Interrupt Generation

**Objective**: Verify PTG interrupt signals sequence completion

**Steps**:
1. Configure PTG for 16-nibble sequence
2. Enable PTG interrupt
3. Start sequence and wait for interrupt
4. Verify interrupt flag set

**Expected Results**:
- Interrupt occurs at sequence end
- ISR executes correctly
- PTGIF flag cleared in ISR

**Pass Criteria**: PTG interrupt occurs exactly at sequence end

---

### Phase 7: Flash Memory Integration Tests

> **Note**: These tests require an external QSPI flash memory connected to the dsPIC.

#### Test 7.1: JEDEC ID Read

**Objective**: Verify flash identification

**Steps**:
1. Send JEDEC ID command (0x9F)
2. Read 3-byte response
3. Verify against flash datasheet

**Expected Results**:
| Flash Device | Manufacturer ID | Memory Type | Capacity |
|-------------|----------------|-------------|----------|
| SST26VF032B | 0xBF | 0x26 | 0x42 |
| W25Q32JV | 0xEF | 0x40 | 0x16 |

**Pass Criteria**: JEDEC ID matches connected flash device

---

#### Test 7.2: Standard Read Test

**Objective**: Verify standard SPI read operation

**Steps**:
1. Send Read command (0x03) with address 0x000000
2. Clock out 256 dummy bytes
3. Capture received data

**Expected Results**:
- Read operation completes successfully
- Data matches flash contents (verify with programmer)

**Pass Criteria**: Data read matches programmed flash content

---

#### Test 7.3: Quad Read Test

**Objective**: Verify quad mode read operation

**Steps**:
1. Send Quad I/O Read command (0xEB)
2. Send address in quad mode (6 clock cycles)
3. Send dummy cycles (4 clocks)
4. Receive data in quad mode

**Expected Results**:
- Quad read 4x faster than standard read
- Data integrity maintained
- All 4 data lines active during read

**Logic Analyzer Capture**:
```
Phase     | Clocks | IO0  | IO1  | IO2  | IO3  |
----------|--------|------|------|------|------|
Command   |   8    | CMD  | Hi-Z | Hi-Z | Hi-Z |
Address   |   6    | A[0] | A[1] | A[2] | A[3] |
Mode/Dummy|   6    | X    | X    | X    | X    |
Data      |   N*2  | D[0] | D[1] | D[2] | D[3] |
```

**Pass Criteria**: Quad read data matches standard read data

---

#### Test 7.4: Page Program Test

**Objective**: Verify flash write operation

**Steps**:
1. Erase sector at test address
2. Fill buffer with test pattern
3. Send Write Enable (0x06)
4. Send Page Program (0x02) with data
5. Wait for completion (poll status)
6. Read back and verify

**Expected Results**:
- Write completes within specified time (< 3ms typical)
- Read-back data matches written data
- No verification errors

**Pass Criteria**: 100% of written bytes verified correctly

---

#### Test 7.5: Quad Page Program Test

**Objective**: Verify quad mode write operation

**Steps**:
1. Erase sector
2. Fill buffer with different pattern
3. Enable write
4. Send Quad Page Program (0x32)
5. Send data in quad mode
6. Verify with standard read

**Expected Results**:
- Quad write completes faster than standard
- Data integrity maintained
- Flash status register shows completion

**Pass Criteria**: Quad-written data verifies correctly

---

#### Test 7.6: Sector Erase Test

**Objective**: Verify sector erase operation

**Steps**:
1. Write known pattern to sector
2. Verify write completed
3. Send Sector Erase (0x20)
4. Wait for completion (poll status, may take 45ms)
5. Read sector and verify all 0xFF

**Expected Results**:
- Erase completes within spec (< 400ms max)
- All bytes in sector = 0xFF
- Adjacent sectors unaffected

**Pass Criteria**: Entire sector erased to 0xFF

---

### Phase 8: Performance Benchmarks

#### Test 8.1: Standard Mode Throughput

**Objective**: Measure maximum standard SPI throughput

**Steps**:
1. Transfer 64KB in standard mode
2. Measure total transfer time
3. Calculate throughput

**Expected Results**:
- At 20 MHz clock: ~2.5 MB/s theoretical
- Actual: > 2.0 MB/s with DMA

**Pass Criteria**: > 80% of theoretical throughput

---

#### Test 8.2: Quad Mode Throughput

**Objective**: Measure quad mode throughput improvement

**Steps**:
1. Transfer 64KB in quad mode
2. Measure total transfer time
3. Compare to standard mode

**Expected Results**:
- Quad mode: > 8 MB/s theoretical
- Actual: > 6 MB/s with overhead
- ~3-4x improvement over standard mode

**Pass Criteria**: Quad mode > 3x faster than standard

---

#### Test 8.3: CPU Utilization

**Objective**: Verify DMA offloads CPU

**Steps**:
1. Start large DMA transfer
2. Measure CPU cycles available for other tasks
3. Compare to polling-based transfer

**Expected Results**:
- DMA mode: < 10% CPU utilization during transfer
- Polling mode: > 90% CPU utilization

**Pass Criteria**: DMA reduces CPU utilization by > 80%

---

### Phase 9: Stress Tests

#### Test 9.1: Continuous Operation

**Objective**: Verify stability over extended operation

**Steps**:
1. Run continuous read/write cycles
2. Monitor for errors over 1 hour
3. Check for memory leaks or state corruption

**Expected Results**:
- Zero errors after 1 hour
- No memory leaks
- Consistent timing

**Pass Criteria**: Zero errors in 10,000+ operations

---

#### Test 9.2: Mode Switching Stress

**Objective**: Verify reliability of mode transitions

**Steps**:
1. Rapidly alternate between standard and quad modes
2. Perform 1000 mode switches
3. Verify data integrity after each switch

**Expected Results**:
- All mode switches successful
- No data corruption
- No peripheral lockup

**Pass Criteria**: 100% successful mode switches

---

#### Test 9.3: Temperature Variation (Optional)

**Objective**: Verify operation across temperature range

**Steps**:
1. Test at room temperature (25C)
2. Test at elevated temperature (60C)
3. Test at low temperature (0C)

**Expected Results**:
- Operation stable across range
- Timing margins maintained
- No functional failures

**Pass Criteria**: Full functionality at 0C to 60C

---

## Test Results Summary

| Test ID | Test Name | Status | Notes |
|---------|-----------|--------|-------|
| 1.1 | Project Compilation | | |
| 2.1 | System Clock | | |
| 2.2 | GPIO Configuration | | |
| 3.1 | SPI Loopback | | |
| 3.2 | SPI Clock Frequency | | |
| 4.1 | DMA TX Channel | | |
| 4.2 | DMA RX Channel | | |
| 4.3 | DMA Performance | | |
| 5.1 | CLC Standard Mode | | |
| 5.2 | CLC Quad Mode | | |
| 5.3 | CLC Mode Switching | | |
| 6.1 | PTG Clock Generation | | |
| 6.2 | PTG Trigger Generation | | |
| 6.3 | PTG Interrupt | | |
| 7.1 | JEDEC ID Read | | |
| 7.2 | Standard Read | | |
| 7.3 | Quad Read | | |
| 7.4 | Page Program | | |
| 7.5 | Quad Page Program | | |
| 7.6 | Sector Erase | | |
| 8.1 | Standard Throughput | | |
| 8.2 | Quad Throughput | | |
| 8.3 | CPU Utilization | | |
| 9.1 | Continuous Operation | | |
| 9.2 | Mode Switching Stress | | |
| 9.3 | Temperature Variation | | |

---

## Troubleshooting Guide

### Common Issues

#### Issue: SPI Clock Not Present
**Symptoms**: No activity on CLK line
**Solutions**:
1. Verify SPI module enabled (SPI1CON1L.SPIEN = 1)
2. Check PPS configuration for SCK output
3. Verify baud rate generator value > 0

#### Issue: No Data on IO Lines
**Symptoms**: CLK active but no data
**Solutions**:
1. Verify TRIS bits configured as outputs
2. Check ANSEL bits set for digital mode
3. Verify CLC modules enabled

#### Issue: DMA Transfer Not Starting
**Symptoms**: DMA channel enabled but no transfers
**Solutions**:
1. Verify DMA trigger source correctly configured
2. Check DMACNT value > 0
3. Ensure source/destination addresses valid

#### Issue: Quad Mode Data Corruption
**Symptoms**: Incorrect data in quad mode
**Solutions**:
1. Verify all 4 IO lines connected
2. Check CLC gate configuration
3. Ensure proper timing with PTG

#### Issue: Flash Not Responding
**Symptoms**: All 0xFF or 0x00 from flash
**Solutions**:
1. Verify power supply to flash (3.3V)
2. Check CS line toggling correctly
3. Verify flash is out of power-down mode

---

## Revision History

| Version | Date | Author | Changes |
|---------|------|--------|---------|
| 1.0 | 2024 | - | Initial release |

---

## Appendix A: Register Quick Reference

### SPI1 Registers
- SPI1CON1L: Control register (enable, mode, master)
- SPI1BRGL: Baud rate generator
- SPI1BUFL: Data buffer (TX/RX)
- SPI1STATL: Status register

### DMA Registers
- DMACHx: Channel configuration
- DMASRCx: Source address
- DMADSTx: Destination address
- DMACNTx: Transfer count
- DMAINTx: Interrupt control

### CLC Registers
- CLCxCONL: Control (enable, mode, output enable)
- CLCxSEL0/1: Data source selection
- CLCxGLS0-3: Gate logic configuration

### PTG Registers
- PTGCON: Control (enable, start, clock divider)
- PTGQUEx: Step queue configuration
- PTGTxLIM: Timer limits
- PTGCxLIM: Counter limits
