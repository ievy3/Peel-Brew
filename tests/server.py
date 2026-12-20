#!/usr/bin/env python3
"""HTTPS server on localhost that misbehaves on purpose. usage: server.py CERT KEY PORTFILE [LISTS]
LISTS: a folder served under /list/, for the game list."""
import http.server, os, ssl, sys, threading, time


def payload(n):
    b = bytearray((i * 31 + i // 251) & 255 for i in range(n))
    b[0:4] = b'3DSX'
    return bytes(b)


BODY, V2 = payload(3000000), payload(2000000)
seen, lock = {}, threading.Lock()


class Handler(http.server.BaseHTTPRequestHandler):
    protocol_version = 'HTTP/1.1'

    def log_message(self, *a):
        pass

    def head(self, code, length=None, **headers):
        self.send_response(code)
        if length is not None:
            self.send_header('Content-Length', str(length))
        for k, v in headers.items():
            self.send_header(k.replace('_', '-'), v)
        self.end_headers()

    def cut(self):
        self.wfile.flush()
        self.close_connection = True
        self.connection.close()

    def do_GET(self):
        try:
            self.answer()
        except (BrokenPipeError, ConnectionResetError, ssl.SSLError, ValueError, OSError):
            self.close_connection = True

    def answer(self):
        p = self.path
        with lock:
            seen[p] = seen.get(p, 0) + 1
            first = seen[p] == 1
        start = int(self.headers['Range'][6:].split('-')[0]) if 'Range' in self.headers else 0
        if p.startswith('/list/') and len(sys.argv) > 4 and '..' not in p:
            f = os.path.join(sys.argv[4], p[6:])
            if os.path.isfile(f):
                b = open(f, 'rb').read()
                self.head(200, len(b)); self.wfile.write(b)
            else:
                self.head(404, 4); self.wfile.write(b'gone')
        elif p == '/v2':
            self.head(200, len(V2)); self.wfile.write(V2)
        elif p == '/redirect':
            self.head(302, 0, Location='/ok')
        elif p == '/evil-redirect':
            self.head(302, 0, Location='https://evil.example/x.3dsx')
        elif p == '/http-redirect':
            self.head(302, 0, Location='http://localhost/x.3dsx')
        elif p == '/loop':
            self.head(302, 0, Location='/loop')
        elif p == '/corrupt':
            b = bytearray(BODY); b[-1] ^= 1
            self.head(200, len(b)); self.wfile.write(b)
        elif p == '/long':
            self.head(200, len(BODY) + 5); self.wfile.write(BODY + b'extra')
        elif p == '/short-length':
            self.head(200, 1000); self.wfile.write(BODY[:1000])
        elif p == '/endless':                       # no length at all
            self.head(200, None, Connection='close')
            for _ in range(200):
                self.wfile.write(BODY[:65536])
            self.close_connection = True
        elif p == '/404':
            self.head(404, 4); self.wfile.write(b'gone')
        elif p == '/503' or (p == '/503-once' and first):
            self.head(503, 4); self.wfile.write(b'busy')
        elif p == '/html':
            b = b'<html>not a game</html>'
            self.head(200, len(b)); self.wfile.write(b)
        elif p == '/cut-always':
            self.head(200, len(BODY)); self.wfile.write(BODY[:50000]); self.cut()
        elif p in ('/cut-once', '/cut-once-norange') and first:
            self.head(200, len(BODY)); self.wfile.write(BODY[:1500000]); self.cut()
        elif p == '/hang':
            time.sleep(15)
        elif p in ('/slow', '/ui-slow'):
            self.head(200, len(BODY))
            for i in range(0, len(BODY), 32768):
                self.wfile.write(BODY[i:i + 32768]); time.sleep(0.02)
        elif start and p != '/cut-once-norange':
            self.head(206, len(BODY) - start, Content_Range=f'bytes {start}-{len(BODY) - 1}/{len(BODY)}')
            self.wfile.write(BODY[start:])
        else:
            self.head(200, len(BODY)); self.wfile.write(BODY)


class Server(http.server.ThreadingHTTPServer):
    daemon_threads = True

    def handle_error(self, *a):
        pass


server = Server(('127.0.0.1', 0), Handler)
context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
context.load_cert_chain(sys.argv[1], sys.argv[2])
server.socket = context.wrap_socket(server.socket, server_side=True)
with open(sys.argv[3] + '.tmp', 'w') as f:
    f.write(str(server.server_address[1]))
os.replace(sys.argv[3] + '.tmp', sys.argv[3])
server.serve_forever()
