import json
import re
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

from panel_data import panel_data

ROOT = Path(__file__).resolve().parents[1]
PAGE = ROOT / "tools/layout_editor.html"
SCRIPT = ROOT / "tools/layout_preview.js"
LAYOUT = ROOT / "lib/flight_screen/panel_layout.h"
ADDRESS = ("127.0.0.1", 8765)
LIMITS = {"X": (0, 63), "Y": (0, 31), "Font": (0, 1), "Size": (6, 32), "Right": (0, 64)}


def settings():
    result = {}
    for name, value in re.findall(r"layout\.(\w+) = (\d+);", LAYOUT.read_text()):
        low, high = LIMITS[re.search(r"[A-Z][a-z]*$", name)[0]]
        result[name] = {"value": int(value), "min": low, "max": high}
    return result


def clean_layout(values):
    return {name: min(max(int(values[name]), item["min"]), item["max"]) for name, item in settings().items()}


def save(values):
    text = LAYOUT.read_bytes().decode()
    for name, value in clean_layout(values).items():
        text = re.sub(rf"(layout\.{name} = )\d+;", rf"\g<1>{value};", text)
    LAYOUT.write_bytes(text.encode())


class Handler(BaseHTTPRequestHandler):
    def reply(self, status, body, kind="text/plain"):
        self.send_response(status)
        self.send_header("Content-Type", kind)
        self.send_header("Content-Length", str(len(body)))
        self.end_headers()
        self.wfile.write(body)

    def local(self):
        return self.headers.get("Host") in (f"127.0.0.1:{ADDRESS[1]}", f"localhost:{ADDRESS[1]}")

    def do_GET(self):
        if not self.local():
            self.reply(403, b"forbidden")
        elif self.path == "/":
            self.reply(200, PAGE.read_bytes(), "text/html; charset=utf-8")
        elif self.path == "/layout_preview.js":
            self.reply(200, SCRIPT.read_bytes(), "text/javascript; charset=utf-8")
        elif self.path == "/panel":
            try:
                self.reply(200, json.dumps(panel_data()).encode(), "application/json")
            except (OSError, ValueError) as error:
                self.reply(500, str(error).encode())
        elif self.path == "/settings":
            self.reply(200, json.dumps(settings()).encode(), "application/json")
        else:
            self.reply(404, b"not found")

    def do_POST(self):
        # Other websites cannot send JSON here without a preflight, which is never granted.
        if not self.local() or self.headers.get("Content-Type") != "application/json":
            self.reply(403, b"forbidden")
            return
        try:
            data = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
            if self.path != "/save":
                self.reply(404, b"not found")
                return
            save(data["layout"])
        except (KeyError, ValueError, OSError) as error:
            self.reply(500, str(error).encode())
            return
        self.reply(200, b"ok")

    def log_message(self, *args):
        pass


class Server(ThreadingHTTPServer):
    # Windows would otherwise let a second editor share the port while the old one keeps answering.
    allow_reuse_address = False


def main():
    try:
        server = Server(ADDRESS, Handler)
    except OSError:
        raise SystemExit("The editor is already running. Stop the other one first.")
    print(f"Layout editor on http://localhost:{ADDRESS[1]} (Ctrl+C to stop)", flush=True)
    try:
        server.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == "__main__":
    main()
