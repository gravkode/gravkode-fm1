#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""A look at the built site on this computer: serve.py DIR [PORT], then http://127.0.0.1:8000/. Only this computer can reach it. Unlike
`python3 -m http.server` it answers Range, without which a browser cannot seek in a sound, and serves 404.html as GitHub Pages does."""
import functools
import http.server
import re
import sys
from pathlib import Path


class Handler(http.server.SimpleHTTPRequestHandler):
    def send_head(self):
        f, r = Path(self.translate_path(self.path)), re.fullmatch(r'bytes=(\d+)-(\d*)', self.headers.get('Range', ''))
        self.left = None
        if not r or not f.is_file():
            return super().send_head()
        size = f.stat().st_size
        a, b = int(r[1]), min(int(r[2] or size - 1), size - 1)
        if a > b:
            self.send_error(416)
            return None
        self.send_response(206)
        self.send_header('Content-Type', self.guess_type(str(f)))
        self.send_header('Content-Range', f'bytes {a}-{b}/{size}')
        self.send_header('Content-Length', str(b - a + 1))
        self.end_headers()
        h = f.open('rb')
        h.seek(a)
        self.left = b - a + 1
        return h

    def copyfile(self, source, out):
        try:
            if self.left is None:
                super().copyfile(source, out)
            else:
                out.write(source.read(self.left))
        except (BrokenPipeError, ConnectionResetError):          # (the page went on to another sound)
            pass

    def end_headers(self):
        self.send_header('Accept-Ranges', 'bytes')
        self.send_header('Cache-Control', 'no-cache')
        super().end_headers()

    def send_error(self, code, message=None, explain=None):
        page = Path(self.directory) / '404.html'
        if code != 404 or not page.exists():
            return super().send_error(code, message, explain)
        body = page.read_bytes()
        self.send_response(404)
        self.send_header('Content-Type', 'text/html; charset=utf-8')
        self.send_header('Content-Length', str(len(body)))
        self.end_headers()
        if self.command != 'HEAD':
            self.wfile.write(body)
        return None

    def log_message(self, *a):
        pass


def main():
    if len(sys.argv) < 2 or not Path(sys.argv[1]).is_dir():
        raise SystemExit(__doc__)
    port = int(sys.argv[2]) if len(sys.argv) > 2 else 8000
    print(f'http://127.0.0.1:{port}/   (ctrl+C ends it)', flush=True)
    http.server.ThreadingHTTPServer(('127.0.0.1', port), functools.partial(Handler, directory=sys.argv[1])).serve_forever()


if __name__ == '__main__':
    try:
        main()
    except KeyboardInterrupt:
        pass
