"""Serve only the public dashboard files on this computer. USB motor access is handled by the browser."""
from functools import partial
from http.server import SimpleHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path
import argparse


class LocalHandler(SimpleHTTPRequestHandler):
    def end_headers(self):
        self.send_header('Cache-Control', 'no-store')
        super().end_headers()


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--port', type=int, default=8765)
    args = parser.parse_args()
    web = Path(__file__).resolve().parent / 'web'
    try:
        server = ThreadingHTTPServer(('127.0.0.1', args.port), partial(LocalHandler, directory=str(web)))
    except OSError as error:
        parser.exit(1, f'Could not start: {error}\nIf the port is busy, try: python3 run.py --port 8766\n')
    print(f'Open http://127.0.0.1:{args.port} in your browser.\nChoose Demo or Arduino mixing in the browser. Stop server with Control+C.', flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        print('\nDashboard stopped.')
    finally:
        server.server_close()


if __name__ == '__main__':
    main()
