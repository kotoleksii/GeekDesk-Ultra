"""Host-only HTTP peer for exercising the Stage 8C.3 wire protocol; not ESP emulation."""
from contextlib import contextmanager
from http.server import BaseHTTPRequestHandler, HTTPServer
import hashlib
import json
import secrets
import struct
import threading

from factory_migration import FACTORY_FS_BYTES
from wifi_deployment_client import RehearsalTransport, transmit_rehearsal


class Peer:
    def __init__(self, app, fs, vendor, backup, key):
        self.images = {'install': (app,fs), 'restore': (vendor,backup)}
        self.backup, self.key = backup, key
        self.phase, self.mode, self.part = 'idle', None, 0
        self.data = bytearray()
        self.completed = []
        self.calls = 0

    def accept(self, route, body):
        self.calls += 1
        if route in ('/install-begin','/restore-begin'):
            if self.phase not in ('idle','failed') or body != hashlib.sha256(self.backup).digest():
                return False
            self.mode = 'install' if route == '/install-begin' else 'restore'
            self.phase, self.part, self.data = 'receive', 0, bytearray()
            self.completed = []
            return True
        if route == '/install-abort' and body == b'\x01':
            self.phase = 'failed'; return True
        if route == '/install-block' and self.phase == 'receive' and 4 < len(body) <= 4100:
            image = self.images[self.mode][self.part]
            offset = struct.unpack('<I',body[:4])[0]
            if offset != len(self.data) or len(body)-4 != min(4096,len(image)-offset):
                return False
            self.data.extend(body[4:])
            if len(self.data) == len(image):
                if self.data != image:
                    return False
                self.completed.append(hashlib.sha256(self.data).digest())
                self.part += 1
                self.data = bytearray()
                if self.part == 2:
                    self.phase = 'staged'
            return True
        if route == '/install-prepare' and self.phase == 'staged' and body == b'\x01':
            self.phase = 'prepared'; return True
        if route == '/install-activate' and self.phase == 'prepared' and body == b'\x01':
            self.phase = 'simulated_activation'; return True
        return False


@contextmanager
def server(peer):
    class Handler(BaseHTTPRequestHandler):
        protocol_version = 'HTTP/1.1'
        def log_message(self, *args):
            pass
        def do_POST(self):
            self.connection.settimeout(5)
            lengths = self.headers.get_all('Content-Length', [])
            ok = (self.headers.get('X-GeekDesk-Admission') == peer.key and
                  self.headers.get('Content-Type') == 'application/octet-stream' and
                  len(lengths) == 1 and lengths[0].isdigit() and 0 < int(lengths[0]) <= 4100 and
                  self.headers.get('Transfer-Encoding') is None)
            if ok:
                body = self.rfile.read(int(lengths[0]))
                ok = len(body) == int(lengths[0]) and peer.accept(self.path, body)
            if not ok:
                peer.phase = 'failed'
            result = json.dumps({'session':'OK' if ok else 'FAILED'}).encode()
            self.send_response(200 if ok else 409)
            self.send_header('Content-Type','application/json')
            self.send_header('Content-Length',str(len(result)))
            self.send_header('Connection','close')
            self.end_headers()
            self.wfile.write(result)
            self.close_connection = True
    httpd = HTTPServer(('127.0.0.1',0), Handler)
    thread = threading.Thread(target=httpd.serve_forever, daemon=True)
    thread.start()
    try:
        yield RehearsalTransport(httpd.server_port)
    finally:
        httpd.shutdown(); thread.join(); httpd.server_close()


def rehearse(app, fs, vendor):
    # Generated data is deliberately not a real factory backup.
    backup = (bytes(range(256)) * (FACTORY_FS_BYTES//256+1))[:FACTORY_FS_BYTES]
    result = {}
    for mode, image in (('install',app),('restore',vendor)):
        key = secrets.token_hex(16)
        peer = Peer(app,fs,vendor,backup,key)
        with server(peer) as transport:
            count = transmit_rehearsal(transport,mode,image,fs,backup,key,activate=True)
        if peer.phase != 'simulated_activation' or len(peer.completed) != 2 or peer.calls != count:
            raise ValueError('Loopback rehearsal failed')
        result[mode] = {'status':'LOOPBACK_PROTOCOL_PASS','requests':count,'activation':'SIMULATED_ONLY'}
    result['backup']='SYNTHETIC_NOT_DEVICE_BACKUP'
    return result
