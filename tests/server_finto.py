"""Finto llama-server per la prova reale: risponde sempre con la stessa sintesi."""
import json
from http.server import BaseHTTPRequestHandler, ThreadingHTTPServer

SINTESI = {
    "cosa_cambia": ["Sintesi finta per la prova del 99,9%"],
    "per_chi": "non indicato",
    "da_quando": "non indicato",
    "tema": "altro",
    "atti_modificati": [],
}


class Gestore(BaseHTTPRequestHandler):
    protocol_version = "HTTP/1.1"

    def rispondi(self, dati):
        corpo = json.dumps(dati).encode()
        self.send_response(200)
        self.send_header("Content-Type", "application/json")
        self.send_header("Content-Length", str(len(corpo)))
        self.end_headers()
        self.wfile.write(corpo)

    def do_GET(self):
        if self.path == "/props":
            self.rispondi({"default_generation_settings": {"n_ctx": 16384}})
        else:
            self.rispondi({"status": "ok"})

    def do_POST(self):
        richiesta = json.loads(self.rfile.read(int(self.headers["Content-Length"])))
        testo = json.dumps(SINTESI) if "response_format" in richiesta else "Parte riassunta."
        self.rispondi({"choices": [{"finish_reason": "stop", "message": {"content": testo}}]})

    def log_message(self, *_):
        pass


ThreadingHTTPServer(("127.0.0.1", 8080), Gestore).serve_forever()
