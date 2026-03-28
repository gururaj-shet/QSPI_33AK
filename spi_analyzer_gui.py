#!/usr/bin/env python3
"""
SPI Logic Analyzer GUI

Interactive GUI to capture and display SPI waveforms from dsPIC33.
Click buttons to trigger captures - no keyboard input needed.

Requires: pip install pyserial matplotlib
"""

import tkinter as tk
from tkinter import ttk, scrolledtext, messagebox
import serial
import serial.tools.list_ports
import matplotlib.pyplot as plt
from matplotlib.backends.backend_tkagg import FigureCanvasTkAgg
from matplotlib.figure import Figure
import numpy as np
import threading
import time
import queue


class SPIAnalyzerGUI:
    def __init__(self, root):
        self.root = root
        self.root.title("SPI Logic Analyzer - dsPIC33 QSPI Demo")
        self.root.geometry("1200x800")

        self.serial = None
        self.running = False
        self.read_thread = None
        self.data_queue = queue.Queue()
        self.samples = []

        self.setup_ui()
        self.refresh_ports()

        # Start UI update loop
        self.root.after(100, self.process_queue)

    def setup_ui(self):
        # Top frame for connection controls
        conn_frame = ttk.LabelFrame(self.root, text="Connection", padding=10)
        conn_frame.pack(fill=tk.X, padx=10, pady=5)

        ttk.Label(conn_frame, text="COM Port:").pack(side=tk.LEFT, padx=5)

        self.port_var = tk.StringVar()
        self.port_combo = ttk.Combobox(conn_frame, textvariable=self.port_var, width=15)
        self.port_combo.pack(side=tk.LEFT, padx=5)

        ttk.Button(conn_frame, text="Refresh", command=self.refresh_ports).pack(side=tk.LEFT, padx=5)

        self.connect_btn = ttk.Button(conn_frame, text="Connect", command=self.toggle_connection)
        self.connect_btn.pack(side=tk.LEFT, padx=5)

        self.status_label = ttk.Label(conn_frame, text="Disconnected", foreground="red")
        self.status_label.pack(side=tk.LEFT, padx=20)

        # Command buttons frame
        cmd_frame = ttk.LabelFrame(self.root, text="Commands", padding=10)
        cmd_frame.pack(fill=tk.X, padx=10, pady=5)

        self.capture_btn = ttk.Button(cmd_frame, text="Capture SPI (c)",
                                       command=self.do_capture, state=tk.DISABLED)
        self.capture_btn.pack(side=tk.LEFT, padx=10)

        self.read_btn = ttk.Button(cmd_frame, text="Read Flash (r)",
                                    command=self.do_read, state=tk.DISABLED)
        self.read_btn.pack(side=tk.LEFT, padx=10)

        self.help_btn = ttk.Button(cmd_frame, text="Help (h)",
                                    command=self.do_help, state=tk.DISABLED)
        self.help_btn.pack(side=tk.LEFT, padx=10)

        ttk.Button(cmd_frame, text="Clear Log", command=self.clear_log).pack(side=tk.RIGHT, padx=10)

        # Main content area with paned window
        paned = ttk.PanedWindow(self.root, orient=tk.VERTICAL)
        paned.pack(fill=tk.BOTH, expand=True, padx=10, pady=5)

        # Waveform display frame
        wave_frame = ttk.LabelFrame(paned, text="SPI Waveforms", padding=5)
        paned.add(wave_frame, weight=3)

        # Create matplotlib figure
        self.fig = Figure(figsize=(12, 5), dpi=100)
        self.axes = [self.fig.add_subplot(4, 1, i+1) for i in range(4)]

        self.canvas = FigureCanvasTkAgg(self.fig, master=wave_frame)
        self.canvas.get_tk_widget().pack(fill=tk.BOTH, expand=True)

        self.init_plot()

        # Serial output log frame
        log_frame = ttk.LabelFrame(paned, text="Serial Output", padding=5)
        paned.add(log_frame, weight=1)

        self.log_text = scrolledtext.ScrolledText(log_frame, height=10, font=('Consolas', 9))
        self.log_text.pack(fill=tk.BOTH, expand=True)

        # Decoded data frame
        decode_frame = ttk.LabelFrame(self.root, text="Decoded SPI Transaction", padding=5)
        decode_frame.pack(fill=tk.X, padx=10, pady=5)

        self.decode_text = tk.Text(decode_frame, height=4, font=('Consolas', 9))
        self.decode_text.pack(fill=tk.X)

    def init_plot(self):
        """Initialize empty waveform plot"""
        signal_names = ['CS# (Active Low)', 'SCK (Clock)', 'MOSI (Data Out)', 'MISO (Data In)']
        colors = ['red', 'blue', 'green', 'orange']

        for ax, name, color in zip(self.axes, signal_names, colors):
            ax.set_ylabel(name, fontsize=8)
            ax.set_ylim(-0.1, 1.3)
            ax.set_yticks([0, 1])
            ax.set_yticklabels(['0', '1'])
            ax.grid(True, alpha=0.3)
            ax.set_xlim(0, 100)

        self.axes[-1].set_xlabel('Sample Number')
        self.fig.tight_layout()
        self.canvas.draw()

    def refresh_ports(self):
        """Refresh available COM ports"""
        ports = [p.device for p in serial.tools.list_ports.comports()]
        self.port_combo['values'] = ports
        if ports:
            self.port_combo.current(0)

    def toggle_connection(self):
        """Connect or disconnect from serial port"""
        if self.serial and self.serial.is_open:
            self.disconnect()
        else:
            self.connect()

    def connect(self):
        """Connect to selected COM port"""
        port = self.port_var.get()
        if not port:
            messagebox.showerror("Error", "Please select a COM port")
            return

        try:
            self.serial = serial.Serial(port, 115200, timeout=0.1)
            self.running = True
            self.read_thread = threading.Thread(target=self.serial_reader, daemon=True)
            self.read_thread.start()

            self.status_label.config(text=f"Connected to {port}", foreground="green")
            self.connect_btn.config(text="Disconnect")
            self.capture_btn.config(state=tk.NORMAL)
            self.read_btn.config(state=tk.NORMAL)
            self.help_btn.config(state=tk.NORMAL)

            self.log("Connected to " + port + "\n")

        except Exception as e:
            messagebox.showerror("Connection Error", str(e))

    def disconnect(self):
        """Disconnect from serial port"""
        self.running = False
        if self.read_thread:
            self.read_thread.join(timeout=1)
        if self.serial:
            self.serial.close()
            self.serial = None

        self.status_label.config(text="Disconnected", foreground="red")
        self.connect_btn.config(text="Connect")
        self.capture_btn.config(state=tk.DISABLED)
        self.read_btn.config(state=tk.DISABLED)
        self.help_btn.config(state=tk.DISABLED)

        self.log("Disconnected\n")

    def serial_reader(self):
        """Background thread to read serial data"""
        buffer = ""

        while self.running:
            try:
                if self.serial and self.serial.in_waiting:
                    data = self.serial.read(self.serial.in_waiting).decode('utf-8', errors='ignore')
                    buffer += data
                    self.data_queue.put(('log', data))

                    # Check for capture data
                    if "SPI_CAPTURE_START" in buffer and "SPI_CAPTURE_END" in buffer:
                        start = buffer.find("SPI_CAPTURE_START")
                        end = buffer.find("SPI_CAPTURE_END") + len("SPI_CAPTURE_END")
                        capture_data = buffer[start:end]
                        buffer = buffer[end:]
                        self.data_queue.put(('capture', capture_data))

                time.sleep(0.01)
            except Exception as e:
                self.data_queue.put(('log', f"Error: {e}\n"))
                break

    def process_queue(self):
        """Process data from serial reader thread"""
        try:
            while True:
                msg_type, data = self.data_queue.get_nowait()
                if msg_type == 'log':
                    self.log(data)
                elif msg_type == 'capture':
                    self.parse_and_plot(data)
        except queue.Empty:
            pass

        self.root.after(100, self.process_queue)

    def log(self, text):
        """Add text to log window"""
        self.log_text.insert(tk.END, text)
        self.log_text.see(tk.END)

    def clear_log(self):
        """Clear the log window"""
        self.log_text.delete(1.0, tk.END)

    def send_command(self, cmd):
        """Send a command character to dsPIC"""
        if self.serial and self.serial.is_open:
            self.serial.write(cmd.encode())

    def do_capture(self):
        """Trigger SPI capture"""
        self.log("\n>>> Sending capture command...\n")
        self.send_command('c')

    def do_read(self):
        """Trigger flash read"""
        self.log("\n>>> Sending read command...\n")
        self.send_command('r')

    def do_help(self):
        """Request help"""
        self.send_command('h')

    def parse_and_plot(self, capture_data):
        """Parse capture data and update waveform plot"""
        self.samples = []

        # Extract sample count
        sample_count = 0
        for line in capture_data.split('\n'):
            line = line.strip()
            if line.startswith("SAMPLES:"):
                try:
                    sample_count = int(line[8:], 16)
                except:
                    pass

        # Parse hex digits
        for char in capture_data:
            if char in '0123456789ABCDEFabcdef':
                value = int(char, 16)
                sample = {
                    'cs':   (value >> 3) & 1,
                    'sck':  (value >> 2) & 1,
                    'mosi': (value >> 1) & 1,
                    'miso': value & 1
                }
                self.samples.append(sample)

        if not self.samples:
            return

        self.log(f"\n>>> Captured {len(self.samples)} samples\n")

        # Update plot
        self.update_plot()

        # Decode transaction
        self.decode_transaction()

    def update_plot(self):
        """Update waveform display"""
        if not self.samples:
            return

        num_samples = len(self.samples)
        x = np.arange(num_samples)

        # Extract signals (invert CS for display)
        signals = [
            [1 - s['cs'] for s in self.samples],   # CS inverted
            [s['sck'] for s in self.samples],
            [s['mosi'] for s in self.samples],
            [s['miso'] for s in self.samples]
        ]

        colors = ['red', 'blue', 'green', 'orange']
        signal_names = ['CS# (Active Low)', 'SCK (Clock)', 'MOSI (Data Out)', 'MISO (Data In)']

        for ax, data, color, name in zip(self.axes, signals, colors, signal_names):
            ax.clear()
            ax.fill_between(x, 0, data, step='post', alpha=0.3, color=color)
            ax.step(x, data, where='post', linewidth=1, color=color)
            ax.set_ylabel(name, fontsize=8)
            ax.set_ylim(-0.1, 1.3)
            ax.set_yticks([0, 1])
            ax.set_yticklabels(['0', '1'])
            ax.grid(True, alpha=0.3)
            ax.set_xlim(0, num_samples)

        self.axes[-1].set_xlabel(f'Sample Number (Total: {num_samples})')
        self.fig.tight_layout()
        self.canvas.draw()

    def decode_transaction(self):
        """Decode SPI transaction bytes"""
        if not self.samples:
            return

        self.decode_text.delete(1.0, tk.END)

        # Find bytes by detecting clock edges
        decoded = []
        bit_count = 0
        current_mosi = 0
        current_miso = 0
        prev_sck = 0
        in_transaction = False

        for s in self.samples:
            # Detect CS assertion
            if s['cs'] == 0 and not in_transaction:
                in_transaction = True
                bit_count = 0
                current_mosi = 0
                current_miso = 0

            if not in_transaction:
                continue

            # Detect rising clock edge
            if s['sck'] == 1 and prev_sck == 0:
                current_mosi = (current_mosi << 1) | s['mosi']
                current_miso = (current_miso << 1) | s['miso']
                bit_count += 1

                if bit_count == 8:
                    decoded.append((current_mosi, current_miso))
                    bit_count = 0
                    current_mosi = 0
                    current_miso = 0

            # Detect CS deassert
            if s['cs'] == 1 and in_transaction:
                in_transaction = False

            prev_sck = s['sck']

        # Display decoded bytes
        result = f"Decoded {len(decoded)} bytes:  "
        for i, (mosi, miso) in enumerate(decoded):
            if i == 0:
                desc = f"CMD=0x{mosi:02X}"
                if mosi == 0x03:
                    desc += "(READ)"
                elif mosi == 0x9F:
                    desc += "(JEDEC_ID)"
            elif i <= 3:
                desc = f"ADDR[{i-1}]=0x{mosi:02X}"
            else:
                desc = f"DATA[{i-4}]=0x{miso:02X}"
            result += desc + "  "

        self.decode_text.insert(tk.END, result)

    def on_closing(self):
        """Handle window close"""
        self.disconnect()
        self.root.destroy()


def main():
    root = tk.Tk()
    app = SPIAnalyzerGUI(root)
    root.protocol("WM_DELETE_WINDOW", app.on_closing)
    root.mainloop()


if __name__ == "__main__":
    main()
