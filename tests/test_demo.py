import http.client
import json
import threading
import unittest
from http.server import ThreadingHTTPServer
from tools.demo_server import Handler


class QuietHandler(Handler):
    def log_message(self, *_args):
        pass


class DemoApiTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.server = ThreadingHTTPServer(("127.0.0.1", 0), QuietHandler)
        cls.thread = threading.Thread(target=cls.server.serve_forever, daemon=True)
        cls.thread.start()

    @classmethod
    def tearDownClass(cls):
        cls.server.shutdown()
        cls.server.server_close()

    def request(self, path, payload=None):
        conn = http.client.HTTPConnection("127.0.0.1", self.server.server_port)
        body = None if payload is None else json.dumps(payload).encode()
        conn.request("GET" if body is None else "POST", path, body,
                     {} if body is None else {"Content-Type": "application/json"})
        response = conn.getresponse()
        status, content = response.status, response.read()
        conn.close()
        return status, content

    def test_assets_and_state(self):
        for path in ("/", "/app.css", "/app.js", "/model.mjs", "/api/state"):
            status, content = self.request(path)
            self.assertEqual(status, 200)
            self.assertTrue(content)

    def test_commands_and_validation(self):
        status, content = self.request("/api/message", {"text": "OLA"})
        self.assertEqual(status, 200)
        self.assertEqual(json.loads(content)["text"], "OLA")
        status, content = self.request("/api/pixels", {"pixels": "1" + "0" * 63})
        self.assertEqual(status, 200)
        self.assertEqual(json.loads(content)["kind"], "pixels")
        self.assertEqual(self.request("/api/pixels", {"pixels": "bad"})[0], 400)


if __name__ == "__main__":
    unittest.main()
