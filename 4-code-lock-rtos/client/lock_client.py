#!/usr/bin/env python3
"""GUI client for Lab 4 code lock. Run: python3 lock_client.py PORT."""
import argparse
from datetime import datetime
from pathlib import Path
import tkinter as tk
from tkinter import messagebox, ttk
import serial

BAUD = 9600


class LockClient:
    def __init__(self, root, port, log_path):
        self.root = root
        self.root.title('SDK-1.1M · Code lock · Lab 4')
        self.root.configure(bg='#f4f4f4')
        style = ttk.Style(root)
        style.theme_use('clam')
        style.configure('Lock.TFrame', background='#f4f4f4')
        style.configure('Lock.TLabel', background='#f4f4f4', foreground='#202020')
        style.configure('Lock.TEntry', fieldbackground='#ffffff', foreground='#202020')
        self.port = serial.Serial(port, BAUD, timeout=0)
        self.log = open(log_path, 'a', encoding='utf-8', buffering=1)
        self.rx = bytearray()
        self.pending_code = ""
        self.pending_new = ""
        self.status = tk.StringVar(value='Connecting...')
        self.entered = tk.StringVar(value='')
        self.new_code = tk.StringVar(value='')
        ttk.Label(root, text='CODE LOCK', font=('Helvetica', 20, 'bold'), style='Lock.TLabel').pack(padx=20, pady=8)
        ttk.Label(root, textvariable=self.status, font=('Helvetica', 13), style='Lock.TLabel').pack(pady=4)
        row = ttk.Frame(root, style='Lock.TFrame'); row.pack(padx=12, pady=8)
        ttk.Label(row, text='Access code:', style='Lock.TLabel').pack(side='left')
        self.entry = ttk.Entry(row, textvariable=self.entered, width=15, show='*', style='Lock.TEntry')
        self.entry.pack(side='left', padx=5)
        self.entry.bind('<Return>', lambda _: self.submit_code())
        tk.Button(row, text='Unlock', command=self.submit_code).pack(side='left')
        row2 = ttk.Frame(root, style='Lock.TFrame'); row2.pack(padx=12, pady=8)
        ttk.Label(row2, text='New code:', style='Lock.TLabel').pack(side='left')
        ttk.Entry(row2, textvariable=self.new_code, width=15, show='*', style='Lock.TEntry').pack(side='left', padx=5)
        tk.Button(row2, text='Change code', command=self.change_code).pack(side='left')
        tk.Button(root, text='Status / ping', command=lambda: self.send('STATUS')).pack(pady=4)
        self.output = tk.Text(root, height=12, width=56, state='disabled', bg='white', fg='black')
        self.output.pack(padx=12, pady=8)
        self.root.protocol('WM_DELETE_WINDOW', self.close)
        self.send('PING')
        self.root.after(30, self.poll)

    def record(self, direction, value):
        self.log.write(f'{datetime.now().astimezone().isoformat(timespec="milliseconds")} {direction} {value}\n')
        self.output.configure(state='normal')
        self.output.insert('end', f'{direction} {value}\n')
        self.output.see('end')
        self.output.configure(state='disabled')

    def send(self, line):
        self.port.write((line + '\n').encode('ascii'))
        self.record('TX', line)

    def submit_code(self):
        value = self.entered.get().upper()
        if not 1 <= len(value) <= 8 or not value.isascii() or not value.isalnum():
            messagebox.showerror('Code', 'Enter 1-8 Latin letters or digits')
            return
        self.pending_code = value
        self.send('KEY ' + self.pending_code[0])
        self.pending_code = self.pending_code[1:]
        self.entered.set('')

    def change_code(self):
        value = self.new_code.get().upper()
        if not 1 <= len(value) <= 8 or not value.isascii() or not value.isalnum():
            messagebox.showerror('Code', 'Enter 1-8 Latin letters or digits')
            return
        self.pending_new = value
        self.send('BEGIN')
        self.new_code.set('')

    def poll(self):
        try:
            count = self.port.in_waiting
            if count:
                self.rx.extend(self.port.read(count))
            while b'\n' in self.rx:
                raw, _, rest = self.rx.partition(b'\n')
                self.rx = bytearray(rest)
                line = raw.rstrip(b'\r').decode('ascii', errors='replace')
                self.record('RX', line)
                if line == 'OK' and self.pending_code:
                    self.send('KEY ' + self.pending_code[0])
                    self.pending_code = self.pending_code[1:]
                elif line in ('WRONG', 'ALARM', 'OPEN', 'ERR BUSY'):
                    self.pending_code = ''
                if line == 'NEW CODE READY' and self.pending_new:
                    self.send('NEW ' + self.pending_new)
                elif line == 'CONFIRM Y OR N' and self.pending_new:
                    if messagebox.askyesno('Confirm', 'Make the new code active?'):
                        self.send('CONFIRM Y')
                    else:
                        self.send('CONFIRM N')
                    self.pending_new = ''
                if line.startswith('PONG'):
                    self.status.set('Connected: ' + line)
                elif line in ('OPEN', 'ALARM', 'WRONG', 'READY', 'CLOSED', 'TIMEOUT', 'SAVED'):
                    self.status.set(line)
                elif line.startswith('ERR'):
                    self.status.set(line)
            self.root.after(30, self.poll)
        except (OSError, serial.SerialException) as exc:
            self.status.set(f'Disconnected: {exc}')
            self.record('ERROR', str(exc))

    def close(self):
        self.port.close(); self.log.close(); self.root.destroy()

def main():
    parser = argparse.ArgumentParser(description='Lab 4 code-lock GUI')
    parser.add_argument('port', help='COM port or /dev/cu.usbserial-*')
    parser.add_argument('--log', type=Path, default=Path('lock_uart.log'))
    args = parser.parse_args()
    root = tk.Tk()
    try:
        LockClient(root, args.port, args.log)
    except serial.SerialException as exc:
        messagebox.showerror('Serial port', str(exc))
        root.destroy()
        return 1
    root.mainloop()
    return 0
if __name__ == '__main__':
    raise SystemExit(main())
