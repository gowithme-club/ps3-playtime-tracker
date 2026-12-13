#!/usr/bin/env python3
"""Stub ingest server that shows what the plugin sends.

Prints every request: headers, body, parsed JSON. A POST to the heartbeat or
the sessions gets the reply the server's ingest contract describes, a GET gets
the sync reply, any other POST (the installer's pairing included) gets a bare
{"ok": true}, and a body that is not JSON gets 400. So the stub covers the
plugin, not the installer.

    python3 tools/mock_ingest.py [port]     # listens on 0.0.0.0:8080 by default

Then, in /dev_hdd0/plugins/gowithme.club.cfg on the console:

    token   = test
    account = Player
    host    = <this machine's IP>
    port    = 8080
"""

import functools
import json
import sys
from datetime import datetime, timezone
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

PORT = int(sys.argv[1]) if len(sys.argv) > 1 else 8080

# Without this the output is buffered when redirected to a file, and the log
# is not visible until the process exits.
print = functools.partial(__builtins__.print, flush=True)

# We return the watermark although the PS3 client does not read it: the reply
# stays realistic in case a second client appears later.
watermark = None


class Handler(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def log_message(self, *args):
        pass  # our own format below

    def _stamp(self):
        return datetime.now(timezone.utc).strftime("%H:%M:%S")

    def _reply(self, payload, code=200):
        body = json.dumps(payload).encode()
        self.send_response(code)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(body)))
        self.send_header("Connection", "close")
        self.end_headers()
        self.wfile.write(body)

    def do_GET(self):
        print(f"[{self._stamp()}] GET {self.path}")
        self._reply({"sessionsWatermark": watermark, "resyncTrophies": False})

    def do_POST(self):
        global watermark

        length = int(self.headers.get("Content-Length", 0))
        raw = self.rfile.read(length)
        auth = self.headers.get("Authorization", "<none>")
        client = self.headers.get("X-Client-Version", "<none>")

        print(f"\n[{self._stamp()}] POST {self.path}")
        print(f"  Authorization: {auth}")
        print(f"  X-Client-Version: {client}")
        print(f"  Content-Length: {length}")

        try:
            data = json.loads(raw)
        except Exception as exc:
            print(f"  !! body could not be parsed: {exc}")
            print(f"  raw: {raw!r}")
            self._reply({"error": "bad json"}, 400)
            return

        print(f"  body: {json.dumps(data, ensure_ascii=False)}")

        if self.path.endswith("/heartbeat"):
            cur = data.get("current", [])
            if cur:
                for c in cur:
                    print(f"  -> playing: {c.get('titleName')} [{c.get('titleId')}]"
                          f" since {c.get('startedAt')}, profile {c.get('account')}")
            else:
                print("  -> console is on, nobody is playing")
            self._reply({"sessionsWatermark": watermark, "resyncTrophies": False})

        elif self.path.endswith("/sessions"):
            sessions = data.get("sessions", [])
            for s in sessions:
                print(f"  -> session: {s.get('title')} [{s.get('titleId')}]"
                      f" {s.get('startedAt')} .. {s.get('endedAt')}"
                      f" = {s.get('seconds')} s, profile {s.get('account')}")
                if s.get("endedAt"):
                    watermark = max(watermark or "", s["endedAt"])
            self._reply({"accepted": len(sessions), "duplicates": 0,
                         "rejected": [], "sessionsWatermark": watermark})

        else:
            self._reply({"ok": True})


if __name__ == "__main__":
    print(f"stub listening on 0.0.0.0:{PORT}, Ctrl-C to exit")
    ThreadingHTTPServer(("0.0.0.0", PORT), Handler).serve_forever()
