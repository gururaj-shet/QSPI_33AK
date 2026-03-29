#!/usr/bin/env python3
"""
QSPI Scope Simulator for dsPIC33AK512MPS512
============================================

This tool receives waveform data from the UART and displays it as an
oscilloscope-like view. It can visualize QSPI signals (CLK, CS, IO0-IO3)
captured by the dsPIC firmware.

Requirements:
    pip install pyserial matplotlib numpy

Usage:
    python qspi_scope_simulator.py [COM_PORT] [BAUD_RATE]

    Example:
        python qspi_scope_simulator.py COM3 115200

Author: Microchip Technology Inc.
"""

import sys
import time
import threading
import queue
from collections import deque
from dataclasses import dataclass
from typing import List, Optional, Tuple

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    print("ERROR: pyserial not installed. Run: pip install pyserial")
    sys.exit(1)

try:
    import matplotlib.pyplot as plt
    import matplotlib.animation as animation
    from matplotlib.widgets import Button, TextBox
    import numpy as np
except ImportError:
    print("ERROR: matplotlib/numpy not installed. Run: pip install matplotlib numpy")
    sys.exit(1)


@dataclass
class WaveformSample:
    """Single waveform sample point."""
    timestamp: int      # Microseconds
    clk: int           # Clock state (0/1)
    cs: int            # Chip select state (0/1, 1=active)
    io0: int           # IO0 state
    io1: int           # IO1 state
    io2: int           # IO2 state
    io3: int           # IO3 state


class QSPIScopeSimulator:
    """
    QSPI Oscilloscope Simulator

    Receives waveform data from UART and displays it graphically.
    """

    def __init__(self, port: str = None, baudrate: int = 115200):
        self.port = port
        self.baudrate = baudrate
        self.serial = None
        self.running = False
        self.connected = False

        # Data storage
        self.samples: List[WaveformSample] = []
        self.rx_queue = queue.Queue()
        self.line_buffer = ""

        # UART output log
        self.uart_log = deque(maxlen=1000)

        # Capture state
        self.capturing = False
        self.capture_buffer: List[WaveformSample] = []

        # Plot settings
        self.time_scale = 100  # microseconds per division
        self.trigger_level = 0.5
        self.trigger_channel = 'cs'

        # Initialize matplotlib
        self.setup_plot()

    def setup_plot(self):
        """Initialize the matplotlib figure and axes."""
        # Create figure with dark theme
        plt.style.use('dark_background')
        self.fig = plt.figure(figsize=(14, 10))
        self.fig.canvas.manager.set_window_title('QSPI Scope Simulator - dsPIC33AK512MPS512')

        # Create gridspec for layout
        gs = self.fig.add_gridspec(8, 12, hspace=0.3, wspace=0.3)

        # Waveform display area (6 channels)
        self.ax_clk = self.fig.add_subplot(gs[0, :10])
        self.ax_cs = self.fig.add_subplot(gs[1, :10], sharex=self.ax_clk)
        self.ax_io0 = self.fig.add_subplot(gs[2, :10], sharex=self.ax_clk)
        self.ax_io1 = self.fig.add_subplot(gs[3, :10], sharex=self.ax_clk)
        self.ax_io2 = self.fig.add_subplot(gs[4, :10], sharex=self.ax_clk)
        self.ax_io3 = self.fig.add_subplot(gs[5, :10], sharex=self.ax_clk)

        # UART log area
        self.ax_log = self.fig.add_subplot(gs[6:, :])

        # Control panel area
        self.ax_ctrl = self.fig.add_subplot(gs[:6, 10:])

        # Setup channel axes
        self.channel_axes = [
            (self.ax_clk, 'CLK', '#00FF00'),   # Green
            (self.ax_cs, 'CS#', '#FFFF00'),    # Yellow
            (self.ax_io0, 'IO0', '#00FFFF'),   # Cyan
            (self.ax_io1, 'IO1', '#FF00FF'),   # Magenta
            (self.ax_io2, 'IO2', '#FF8000'),   # Orange
            (self.ax_io3, 'IO3', '#00FF80'),   # Teal
        ]

        for ax, label, color in self.channel_axes:
            ax.set_ylabel(label, color=color, fontsize=10, fontweight='bold')
            ax.set_ylim(-0.2, 1.4)
            ax.set_yticks([0, 1])
            ax.grid(True, alpha=0.3, linestyle='--')
            ax.set_facecolor('#1a1a1a')
            ax.tick_params(axis='y', colors=color)
            if ax != self.ax_io3:
                ax.tick_params(labelbottom=False)

        self.ax_io3.set_xlabel('Time (μs)', fontsize=10)
        self.ax_clk.set_title('QSPI Waveform Viewer', fontsize=12, fontweight='bold')

        # Setup UART log
        self.ax_log.set_title('UART Log', fontsize=10)
        self.ax_log.axis('off')
        self.log_text = self.ax_log.text(0.01, 0.99, '', transform=self.ax_log.transAxes,
                                          fontfamily='monospace', fontsize=8,
                                          verticalalignment='top', color='#00FF00')

        # Setup control panel
        self.ax_ctrl.axis('off')
        self.ax_ctrl.set_title('Controls', fontsize=10)

        # Create control buttons
        self.create_controls()

        # Initialize plot lines
        self.lines = []
        for ax, label, color in self.channel_axes:
            line, = ax.plot([], [], color=color, linewidth=1.5, drawstyle='steps-post')
            self.lines.append(line)

        # Status text
        self.status_text = self.fig.text(0.02, 0.98, 'Disconnected',
                                          transform=self.fig.transFigure,
                                          fontsize=10, color='red',
                                          verticalalignment='top')

    def create_controls(self):
        """Create control panel buttons and inputs."""
        # Button positions
        btn_width = 0.08
        btn_height = 0.03
        btn_x = 0.85

        # Connect button
        ax_connect = self.fig.add_axes([btn_x, 0.85, btn_width, btn_height])
        self.btn_connect = Button(ax_connect, 'Connect', color='#333333', hovercolor='#555555')
        self.btn_connect.on_clicked(self.on_connect_click)

        # Clear button
        ax_clear = self.fig.add_axes([btn_x, 0.80, btn_width, btn_height])
        self.btn_clear = Button(ax_clear, 'Clear', color='#333333', hovercolor='#555555')
        self.btn_clear.on_clicked(self.on_clear_click)

        # Save button
        ax_save = self.fig.add_axes([btn_x, 0.75, btn_width, btn_height])
        self.btn_save = Button(ax_save, 'Save', color='#333333', hovercolor='#555555')
        self.btn_save.on_clicked(self.on_save_click)

        # Zoom In button
        ax_zoomin = self.fig.add_axes([btn_x, 0.70, btn_width/2-0.005, btn_height])
        self.btn_zoomin = Button(ax_zoomin, '+', color='#333333', hovercolor='#555555')
        self.btn_zoomin.on_clicked(self.on_zoomin_click)

        # Zoom Out button
        ax_zoomout = self.fig.add_axes([btn_x + btn_width/2 + 0.005, 0.70, btn_width/2-0.005, btn_height])
        self.btn_zoomout = Button(ax_zoomout, '-', color='#333333', hovercolor='#555555')
        self.btn_zoomout.on_clicked(self.on_zoomout_click)

        # Port selection text box
        ax_port = self.fig.add_axes([btn_x, 0.62, btn_width, btn_height])
        self.txt_port = TextBox(ax_port, '', initial=self.port or 'COM3',
                                color='#333333', hovercolor='#444444')

        # Label for port
        self.fig.text(btn_x, 0.66, 'COM Port:', fontsize=8, color='white')

        # Protocol info display
        self.fig.text(btn_x, 0.55, 'Protocol:', fontsize=8, color='white')
        self.protocol_text = self.fig.text(btn_x, 0.52, 'QSPI (Quad SPI)',
                                            fontsize=8, color='#00FFFF')

        # Statistics display
        self.fig.text(btn_x, 0.45, 'Statistics:', fontsize=8, color='white')
        self.stats_text = self.fig.text(btn_x, 0.40, 'Samples: 0\nRate: -- S/s',
                                         fontsize=8, color='#AAAAAA')

    def on_connect_click(self, event):
        """Handle connect button click."""
        if self.connected:
            self.disconnect()
            self.btn_connect.label.set_text('Connect')
        else:
            port = self.txt_port.text
            if self.connect(port):
                self.btn_connect.label.set_text('Disconnect')

    def on_clear_click(self, event):
        """Handle clear button click."""
        self.samples.clear()
        self.capture_buffer.clear()
        self.update_plot()

    def on_save_click(self, event):
        """Handle save button click."""
        self.save_waveform()

    def on_zoomin_click(self, event):
        """Handle zoom in button click."""
        self.time_scale = max(10, self.time_scale // 2)
        self.update_plot()

    def on_zoomout_click(self, event):
        """Handle zoom out button click."""
        self.time_scale = min(10000, self.time_scale * 2)
        self.update_plot()

    def connect(self, port: str) -> bool:
        """Connect to the specified serial port."""
        try:
            self.serial = serial.Serial(port, self.baudrate, timeout=0.1)
            self.connected = True
            self.running = True
            self.port = port

            # Start receive thread
            self.rx_thread = threading.Thread(target=self.receive_thread, daemon=True)
            self.rx_thread.start()

            self.status_text.set_text(f'Connected: {port} @ {self.baudrate}')
            self.status_text.set_color('green')

            self.log_message(f"Connected to {port}")
            return True

        except Exception as e:
            self.log_message(f"Connection error: {e}")
            self.status_text.set_text(f'Error: {e}')
            self.status_text.set_color('red')
            return False

    def disconnect(self):
        """Disconnect from serial port."""
        self.running = False
        self.connected = False

        if self.serial:
            self.serial.close()
            self.serial = None

        self.status_text.set_text('Disconnected')
        self.status_text.set_color('red')
        self.log_message("Disconnected")

    def receive_thread(self):
        """Background thread to receive serial data."""
        while self.running:
            try:
                if self.serial and self.serial.in_waiting:
                    data = self.serial.read(self.serial.in_waiting)
                    text = data.decode('utf-8', errors='ignore')
                    self.rx_queue.put(text)
            except Exception as e:
                self.log_message(f"RX Error: {e}")
            time.sleep(0.01)

    def process_rx_data(self):
        """Process received serial data."""
        while not self.rx_queue.empty():
            text = self.rx_queue.get()
            self.line_buffer += text

            # Process complete lines
            while '\n' in self.line_buffer:
                line, self.line_buffer = self.line_buffer.split('\n', 1)
                line = line.strip()

                if line:
                    self.process_line(line)

    def process_line(self, line: str):
        """Process a complete line of data."""
        # Log all lines
        self.log_message(line)

        # Check for waveform data
        if line.startswith('#WAVEFORM_START'):
            self.capturing = True
            self.capture_buffer.clear()
            self.log_message(">>> Waveform capture started")

        elif line.startswith('#WAVEFORM_END'):
            self.capturing = False
            self.samples = self.capture_buffer.copy()
            self.log_message(f">>> Waveform capture ended: {len(self.samples)} samples")
            self.update_plot()

        elif line.startswith('TIME_US,'):
            # Header line, ignore
            pass

        elif self.capturing and ',' in line:
            # Parse waveform sample
            try:
                parts = line.split(',')
                if len(parts) >= 7:
                    sample = WaveformSample(
                        timestamp=int(parts[0]),
                        clk=int(parts[1]),
                        cs=int(parts[2]),
                        io0=int(parts[3]),
                        io1=int(parts[4]),
                        io2=int(parts[5]),
                        io3=int(parts[6])
                    )
                    self.capture_buffer.append(sample)
            except ValueError:
                pass  # Ignore invalid lines

        elif line.startswith('#SPI_FRAME') or line.startswith('#QSPI_FRAME'):
            # Protocol decoder output
            self.log_message(f">>> {line}")

    def log_message(self, msg: str):
        """Add message to UART log."""
        timestamp = time.strftime('%H:%M:%S')
        self.uart_log.append(f"[{timestamp}] {msg}")

    def update_plot(self):
        """Update the waveform plot with current data."""
        if not self.samples:
            # Clear all lines
            for line in self.lines:
                line.set_data([], [])
            return

        # Extract data
        timestamps = [s.timestamp for s in self.samples]
        clk_data = [s.clk for s in self.samples]
        cs_data = [s.cs for s in self.samples]
        io0_data = [s.io0 for s in self.samples]
        io1_data = [s.io1 for s in self.samples]
        io2_data = [s.io2 for s in self.samples]
        io3_data = [s.io3 for s in self.samples]

        # Update lines
        self.lines[0].set_data(timestamps, clk_data)
        self.lines[1].set_data(timestamps, cs_data)
        self.lines[2].set_data(timestamps, io0_data)
        self.lines[3].set_data(timestamps, io1_data)
        self.lines[4].set_data(timestamps, io2_data)
        self.lines[5].set_data(timestamps, io3_data)

        # Auto-scale X axis
        if timestamps:
            t_min = min(timestamps)
            t_max = max(timestamps)
            margin = (t_max - t_min) * 0.05 or 10
            for ax, _, _ in self.channel_axes:
                ax.set_xlim(t_min - margin, t_max + margin)

        # Update statistics
        if len(self.samples) > 1:
            duration = self.samples[-1].timestamp - self.samples[0].timestamp
            rate = len(self.samples) / (duration / 1e6) if duration > 0 else 0
            self.stats_text.set_text(f'Samples: {len(self.samples)}\nDuration: {duration} μs\nRate: {rate:.0f} S/s')

    def update_log_display(self):
        """Update the UART log display."""
        # Show last 15 lines
        log_lines = list(self.uart_log)[-15:]
        log_text = '\n'.join(log_lines)
        self.log_text.set_text(log_text)

    def save_waveform(self):
        """Save waveform data to CSV file."""
        if not self.samples:
            self.log_message("No waveform data to save")
            return

        filename = f"qspi_waveform_{time.strftime('%Y%m%d_%H%M%S')}.csv"

        try:
            with open(filename, 'w') as f:
                f.write("TIME_US,CLK,CS,IO0,IO1,IO2,IO3\n")
                for s in self.samples:
                    f.write(f"{s.timestamp},{s.clk},{s.cs},{s.io0},{s.io1},{s.io2},{s.io3}\n")
            self.log_message(f"Saved waveform to {filename}")
        except Exception as e:
            self.log_message(f"Save error: {e}")

    def animate(self, frame):
        """Animation callback."""
        self.process_rx_data()
        self.update_log_display()
        return self.lines

    def run(self):
        """Start the scope simulator."""
        # Setup animation
        self.anim = animation.FuncAnimation(
            self.fig, self.animate, interval=50, blit=False, cache_frame_data=False
        )

        # Show the plot
        plt.tight_layout()
        plt.show()

        # Cleanup on exit
        if self.connected:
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
    print("  QSPI Scope Simulator for dsPIC33AK512MPS512")
    print("  Explorer 16/32 Development Board")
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
        # Try to auto-detect Explorer 16/32 (MCP2221)
        for p in ports:
            if 'MCP2221' in p.description or 'USB' in p.description:
                port = p.device
                print(f"\nAuto-detected: {port}")
                break

    if not port:
        port = 'COM3'  # Default
        print(f"\nUsing default port: {port}")

    print(f"Baud rate: {baudrate}")
    print("\nStarting scope simulator...")
    print("Press 'Connect' button to connect to the board.")
    print("-" * 60)

    # Create and run simulator
    scope = QSPIScopeSimulator(port=port, baudrate=baudrate)
    scope.run()


if __name__ == '__main__':
    main()
