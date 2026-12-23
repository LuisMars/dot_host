# SPDX-License-Identifier: GPL-3.0-or-later
"""Loopback HTTP harness for the firmware's actual embedded asset table."""
import ctypes as c
from http.server import BaseHTTPRequestHandler, HTTPServer
import json
from pathlib import Path
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'build-sim'
COMP = ROOT / 'components/dot_host'

class Asset(c.Structure):
    _fields_ = [('path', c.c_char_p), ('mime', c.c_char_p),
                ('data', c.c_void_p), ('size', c.c_size_t)]

def build():
    OUT.mkdir(exist_ok=True)
    subprocess.run([sys.executable, COMP/'embed.py', ROOT/'www', OUT/'assets.inc'], check=True)
    subprocess.run(['cc','-std=c11','-Wall','-Wextra','-Werror','-shared','-fPIC','-I',OUT,
                    COMP/'site.c','-o',OUT/'site.so'], check=True)
    site = c.CDLL(str(OUT/'site.so'))
    site.site_lookup.argtypes = [c.c_char_p]
    site.site_lookup.restype = c.POINTER(Asset)
    return site.site_lookup

class Preview(BaseHTTPRequestHandler):
    def do_GET(self):
        if self.path.split('?')[0] == '/api/status':
            seconds = int(time.monotonic() - self.server.started)
            # Replace the physical +1 button with a tick every three seconds.
            body = json.dumps(dict(value=(seconds // 3) % 1000000, uptime=seconds)).encode()
            mime = 'application/json'
        else:
            match = self.server.lookup(self.path.encode())
            if not match:
                self.send_error(404)
                return
            body = c.string_at(match.contents.data,match.contents.size)
            mime = match.contents.mime.decode()
        self.send_response(200)
        self.send_header('Content-Type', mime)
        self.send_header('Cache-Control', 'no-store')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def log_message(self, fmt, *args):
        pass

def preview(port=0):
    lookup = build()
    server = HTTPServer(('127.0.0.1', port), Preview)
    server.started = time.monotonic()
    server.lookup = lookup
    return server

if __name__ == '__main__':
    with preview(8766) as server:
        print('Preview at http://127.0.0.1:8766/ (counter advances every three seconds)',flush=True)
        try:
            server.serve_forever()
        except KeyboardInterrupt:
            pass
