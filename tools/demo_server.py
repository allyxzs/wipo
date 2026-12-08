"""Local API simulator. It does not connect to an ESP32 or MQTT broker."""
import json
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1] / "web"
STATE = {"display": "matrix", "kind": "text", "text": "HELLO, WIPO!", "pixels": "0" * 64, "online": True, "mode": "demo", "ip": "127.0.0.1"}
ASSETS = {"/": ("index.html", "text/html"), "/app.css": ("app.css", "text/css"), "/app.js": ("app.js", "text/javascript"), "/model.mjs": ("model.mjs", "text/javascript")}


class Handler(BaseHTTPRequestHandler):
    def reply(self, code, payload):
        data = json.dumps(payload, ensure_ascii=False).encode("utf-8")
        self.send_response(code)
        self.send_header("Content-Type", "application/json; charset=utf-8")
        self.send_header("Cache-Control", "no-store")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_GET(self):
        if self.path == "/api/state":
            return self.reply(200, STATE)
        asset = ASSETS.get(self.path)
        if asset is None:
            return self.reply(404, {"error": "Rota não encontrada."})
        data = (ROOT / asset[0]).read_bytes()
        self.send_response(200)
        self.send_header("Content-Type", asset[1] + "; charset=utf-8")
        self.send_header("Content-Length", str(len(data)))
        self.end_headers()
        self.wfile.write(data)

    def do_POST(self):
        if self.path not in ("/api/message", "/api/pixels"):
            return self.reply(404, {"error": "Rota não encontrada."})
        if "application/json" not in self.headers.get("Content-Type", ""):
            return self.reply(415, {"error": "Use application/json."})
        size = int(self.headers.get("Content-Length", "0"))
        if size < 1 or size > 512:
            return self.reply(400, {"error": "JSON inválido ou grande demais."})
        try:
            payload = json.loads(self.rfile.read(size))
        except (ValueError, UnicodeDecodeError):
            return self.reply(400, {"error": "JSON inválido."})
        if not isinstance(payload, dict):
            return self.reply(400, {"error": "Objeto JSON esperado."})
        if self.path == "/api/message":
            text = payload.get("text")
            if not isinstance(text, str) or not 1 <= len(text.encode("utf-8")) <= 120:
                return self.reply(400, {"error": "A mensagem deve ter 1 a 120 bytes."})
            STATE.update(kind="text", text=text)
        else:
            pixels = payload.get("pixels")
            if not isinstance(pixels, str) or len(pixels) != 64 or set(pixels) - {"0", "1"}:
                return self.reply(400, {"error": "Use exatamente 64 caracteres 0 ou 1."})
            STATE.update(kind="pixels", pixels=pixels)
        self.reply(200, STATE)


if __name__ == "__main__":
    print("WiPo demo: http://127.0.0.1:8765", flush=True)
    ThreadingHTTPServer(("127.0.0.1", 8765), Handler).serve_forever()
