#!/usr/bin/env python3
"""Local WebGL example server, including headers needed by threaded oF builds."""
import argparse
import functools
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer

parser = argparse.ArgumentParser()
parser.add_argument('directory', nargs='?', default='example_opengles/bin/em')
parser.add_argument('--port', type=int, default=8060)
args = parser.parse_args()

class Handler(SimpleHTTPRequestHandler):
    def do_POST(self):
        # --emrun sends stdout/status here. Console capture is handled by CDP.
        if self.path.endswith('/stdio.html'):
            self.rfile.read(min(int(self.headers.get('Content-Length', 0)), 1024*1024))
            self.send_response(200)
            self.end_headers()
        else:
            self.send_error(404)

    def end_headers(self):
        self.send_header('Cross-Origin-Opener-Policy', 'same-origin')
        self.send_header('Cross-Origin-Embedder-Policy', 'require-corp')
        super().end_headers()

print(f'Serving {args.directory} at http://localhost:{args.port}', flush=True)
ThreadingHTTPServer(('127.0.0.1', args.port), functools.partial(Handler, directory=args.directory)).serve_forever()
