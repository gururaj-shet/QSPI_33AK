#!/usr/bin/env python3
"""
Simple Serial Terminal for QSPI Debug Output
=============================================

A lightweight terminal to view UART debug output from the dsPIC33AK512MPS512.

Requirements:
    pip install pyserial

Usage:
    python serial_terminal.py [COM_PORT] [BAUD_RATE]

    Example:
        python serial_terminal.py COM3 115200

Keys:
    Ctrl+C - Exit
    r - Send 'r' to re-run tests
    w - Send 'w' for waveform demo
    i - Send 'i' to read JEDEC ID
    s - Send 's' to read status
    d - Send 'd' to dump flash
    q - Send 'q' for quad mode demo
    h - Send 'h' for help

Author: Microchip Technology Inc.
"""

import sys
import time
import threading
import os

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    print("ERROR: pyserial not installed. Run: pip install pyserial")
    sys.exit(1)

# For non-blocking keyboard input on Windows
if os.name == 'nt':
    import msvcrt
else:
    import select
    import tty
    import termios


class SerialTerminal:
    """Simple serial terminal."""

    def __init__(self, port: str, baudrate: int = 115200):
        self.port = port
        self.baudrate = baudrate
        self.serial = None
        self.running = False
        self.waveform_lines = []
        self.capture_mode = False

    def connect(self) -> bool:
        """Connect to serial port."""
        try:
            self.serial = serial.Serial(self.port, self.baudrate, timeout=0.1)
            print(f"Connected to {self.port} at {self.baudrate} baud")
            print("-" * 60)
            return True
        except Exception as e:
            print(f"Error connecting to {self.port}: {e}")
            return False

    def disconnect(self):
        """Disconnect from serial port."""
        if self.serial:
            self.serial.close()
            self.serial = None

    def receive_thread(self):
        """Thread to receive and display serial data."""
        while self.running:
            try:
                if self.serial and self.serial.in_waiting:
                    data = self.serial.read(self.serial.in_waiting)
                    text = data.decode('utf-8', errors='ignore')

                    # Process each line
                    for line in text.split('\n'):
                        line = line.strip()
                        if line:
                            self.process_line(line)
                            print(line)

            except Exception as e:
                print(f"\nRX Error: {e}")
                break

            time.sleep(0.01)

    def process_line(self, line: str):
        """Process a received line."""
        # Check for waveform data
        if line.startswith('#WAVEFORM_START'):
            self.capture_mode = True
            self.waveform_lines = []
            print("\n>>> Capturing waveform data...")

        elif line.startswith('#WAVEFORM_END'):
            self.capture_mode = False
            print(f">>> Captured {len(self.waveform_lines)} samples")

            # Save to file
            if self.waveform_lines:
                filename = f"waveform_{int(time.time())}.csv"
                with open(filename, 'w') as f:
                    f.write("TIME_US,CLK,CS,IO0,IO1,IO2,IO3\n")
                    f.write('\n'.join(self.waveform_lines))
                print(f">>> Saved to {filename}")

        elif self.capture_mode and ',' in line and not line.startswith('#'):
            self.waveform_lines.append(line)

    def send_char(self, char: str):
        """Send a character to the serial port."""
        if self.serial:
            self.serial.write(char.encode())
            print(f"\n>>> Sent: '{char}'")

    def run(self):
        """Run the terminal."""
        if not self.connect():
            return

        self.running = True

        # Start receive thread
        rx_thread = threading.Thread(target=self.receive_thread, daemon=True)
        rx_thread.start()

        print("\nCommands: r=rerun, w=waveform, i=JEDEC ID, s=status, d=dump, q=quad, h=help")
        print("Press Ctrl+C to exit\n")

        try:
            while self.running:
                # Check for keyboard input
                if os.name == 'nt':
                    if msvcrt.kbhit():
                        char = msvcrt.getch().decode('utf-8', errors='ignore')
                        if char in 'rwisdqhRWISDQH':
                            self.send_char(char.lower())
                else:
                    # Unix/Linux
                    if select.select([sys.stdin], [], [], 0.1)[0]:
                        char = sys.stdin.read(1)
                        if char in 'rwisdqhRWISDQH':
                            self.send_char(char.lower())

                time.sleep(0.05)

        except KeyboardInterrupt:
            print("\n\nExiting...")

        finally:
            self.running = False
            self.disconnect()


def list_ports():
    """List available COM ports."""
    ports = serial.tools.list_ports.comports()
    print("\nAvailable COM ports:")
    print("-" * 50)
    for port in ports:
        print(f"  {port.device}: {port.description}")
    print("-" * 50)
    return ports


def main():
    """Main entry point."""
    print("=" * 60)
    print("  QSPI Debug Terminal")
    print("  dsPIC33AK512MPS512 on Explorer 16/32")
    print("=" * 60)

    # List available ports
    ports = list_ports()

    # Parse command line arguments
    port = None
    baudrate = 115200

    if len(sys.argv) > 1:
        port = sys.argv[1]
    if len(sys.argv) > 2:
        baudrate = int(sys.argv[2])

    if not port and ports:
        # Try to auto-detect
        for p in ports:
            if 'MCP2221' in p.description or 'USB' in p.description:
                port = p.device
                print(f"\nAuto-detected: {port}")
                break

    if not port:
        if ports:
            port = ports[0].device
        else:
            port = 'COM3'
        print(f"Using port: {port}")

    # Create and run terminal
    terminal = SerialTerminal(port, baudrate)
    terminal.run()


if __name__ == '__main__':
    main()
