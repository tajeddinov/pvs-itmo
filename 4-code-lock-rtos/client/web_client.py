#!/usr/bin/env python3
"""Local browser GUI for the SDK-1.1M code lock."""
import argparse
from collections import deque
from datetime import datetime
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
import json
from pathlib import Path
import re
import threading
import time
import webbrowser

import serial

HTML = r'''<!doctype html><html lang="en"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>SDK-1.1M · Code lock · Lab 4</title>
<style>body{font:17px system-ui;background:#f3f5f8;color:#17212f;max-width:760px;margin:40px auto;padding:0 20px}main{background:white;border:1px solid #dce2ea;border-radius:18px;padding:30px;box-shadow:0 12px 40px #17212f12}h1{margin:0 0 8px}#status{font-weight:600;color:#12653b;margin-bottom:24px}.row{display:flex;gap:10px;align-items:center;margin:14px 0;flex-wrap:wrap}label{min-width:120px}input{font:inherit;padding:10px;border:1px solid #aab6c5;border-radius:8px;width:190px}button{font:inherit;padding:10px 16px;border:0;border-radius:8px;background:#1768d1;color:white;cursor:pointer}button:hover{background:#0d50a8}pre{background:#111b2b;color:#dcecff;border-radius:10px;padding:16px;height:270px;overflow:auto;font:14px/1.5 ui-monospace,monospace;white-space:pre-wrap}.hint{color:#556273;font-size:14px}</style>
<main><h1>CODE LOCK · Lab 4, variant 5</h1><div id="status">Connecting…</div><div class="row"><label for="code">Access code</label><input id="code" maxlength="8" autocomplete="off"><button onclick="act('unlock')">Unlock</button></div><div class="row"><label for="newcode">New code</label><input id="newcode" maxlength="8" autocomplete="off"><button onclick="change()">Change code</button></div><div class="row"><button onclick="act('status')">Status</button><button onclick="act('fps')">OLED FPS</button></div><p class="hint">1–8 Latin letters or digits. UART 9600, 8N1. Commands and responses are logged below and in lock_uart.log.</p><pre id="log"></pre></main>
<script>async function act(action){let v=action==='unlock'?document.getElementById('code').value:action==='change'?document.getElementById('newcode').value:'';if(v&&!/^[A-Za-z0-9]{1,8}$/.test(v)){alert('Enter 1–8 Latin letters or digits');return}let r=await fetch('/action',{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify({action,code:v})});if(!r.ok)alert((await r.json()).error);else if(action==='unlock'||action==='change')document.getElementById(action==='unlock'?'code':'newcode').value=''}function change(){if(confirm('Make this new code active on the stand?'))act('change')}async function refresh(){try{let s=await(await fetch('/state')).json();document.getElementById('status').textContent=s.status;let log=document.getElementById('log');log.textContent=s.events.join('\n');log.scrollTop=log.scrollHeight}catch(e){document.getElementById('status').textContent='Disconnected from local client'}}document.getElementById('code').addEventListener('keydown',e=>{if(e.key==='Enter')act('unlock')});refresh();setInterval(refresh,300)</script></html>'''

class LockBridge:
    def __init__(self, port, log_path):
        self.serial = serial.Serial(port, 9600, timeout=0.1)
        self.log = open(log_path, 'a', encoding='utf-8', buffering=1)
        self.events = deque(maxlen=150)
        self.lock = threading.RLock()
        self.status = 'Connecting…'
        self.pending_code = ''
        self.pending_new = ''
        self.active = True
        threading.Thread(target=self.read_loop, daemon=True).start()
        self.send('PING')

    def record(self, direction, line):
        stamp = datetime.now().astimezone().isoformat(timespec='milliseconds')
        self.log.write(f'{stamp} {direction} {line}\n')
        self.events.append(f'{stamp[11:23]} {direction} {line}')

    def send(self, line):
        with self.lock:
            self.serial.write((line + '\n').encode('ascii'))
            self.record('TX', line)

    def action(self, kind, code):
        with self.lock:
            if kind == 'status':
                self.send('STATUS')
            elif kind == 'fps':
                self.send('FPS')
            elif kind == 'unlock':
                self.pending_code = code.upper()[1:]
                self.send('KEY ' + code.upper()[0])
            elif kind == 'change':
                self.pending_new = code.upper()
                self.send('BEGIN')
            else:
                raise ValueError('Unknown action')

    def read_loop(self):
        pending = bytearray()
        while self.active:
            try:
                chunk = self.serial.read(128)
                if not chunk:
                    continue
                pending.extend(chunk)
                while b'\n' in pending:
                    raw, _, pending = pending.partition(b'\n')
                    line = raw.rstrip(b'\r').decode('ascii', errors='replace')
                    with self.lock:
                        self.record('RX', line)
                        if line == 'OK' and self.pending_code:
                            next_key, self.pending_code = self.pending_code[0], self.pending_code[1:]
                            self.send('KEY ' + next_key)
                        elif line in ('WRONG', 'ALARM', 'OPEN', 'ERR BUSY'):
                            self.pending_code = ''
                        if line == 'NEW CODE READY' and self.pending_new:
                            self.send('NEW ' + self.pending_new)
                        elif line == 'CONFIRM Y OR N' and self.pending_new:
                            self.send('CONFIRM Y')
                            self.pending_new = ''
                        if line.startswith('PONG'):
                            self.status = 'Connected: ' + line
                        elif line.startswith('FPS '):
                            self.status = 'OLED: ' + line[4:] + ' frames/s'
                        elif line in ('OPEN', 'ALARM', 'WRONG', 'READY', 'CLOSED', 'TIMEOUT', 'SAVED') or line.startswith('ERR'):
                            self.status = line
            except (OSError, serial.SerialException) as exc:
                with self.lock:
                    self.status = 'Disconnected: ' + str(exc)
                    self.record('ERROR', str(exc))
                self.active = False

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('port')
    parser.add_argument('--log', type=Path, default=Path('lock_uart.log'))
    args = parser.parse_args()
    bridge = LockBridge(args.port, args.log)
    class Handler(BaseHTTPRequestHandler):
        def log_message(self, *_): pass
        def respond(self, body, status=200, kind='application/json'):
            data = body.encode('utf-8')
            self.send_response(status)
            self.send_header('Content-Type', kind + '; charset=utf-8')
            self.send_header('Cache-Control', 'no-store')
            self.send_header('Content-Length', str(len(data)))
            self.end_headers(); self.wfile.write(data)
        def do_GET(self):
            if self.path == '/': self.respond(HTML, kind='text/html')
            elif self.path == '/state':
                with bridge.lock: state = {'status': bridge.status, 'events': list(bridge.events)}
                self.respond(json.dumps(state))
            else: self.respond('{}', 404)
        def do_POST(self):
            if self.path != '/action': return self.respond('{}', 404)
            try:
                raw = self.rfile.read(min(int(self.headers.get('Content-Length', '0')), 512))
                data = json.loads(raw)
                kind, code = data.get('action'), data.get('code', '')
                if kind in ('unlock', 'change') and not re.fullmatch(r'[A-Za-z0-9]{1,8}', code):
                    raise ValueError('Enter 1–8 Latin letters or digits')
                bridge.action(kind, code)
                self.respond('{}')
            except (ValueError, KeyError, serial.SerialException) as exc:
                self.respond(json.dumps({'error': str(exc)}), 400)
    server = ThreadingHTTPServer(('127.0.0.1', 0), Handler)
    url = f'http://127.0.0.1:{server.server_port}/'
    print('Code lock GUI:', url, flush=True)
    threading.Timer(0.3, lambda: webbrowser.open(url)).start()
    try: server.serve_forever()
    finally: bridge.active = False; bridge.serial.close(); bridge.log.close()

if __name__ == '__main__': main()
