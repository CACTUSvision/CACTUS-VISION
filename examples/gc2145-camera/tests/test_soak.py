import contextlib
import io
import json
import unittest
from unittest.mock import patch

from PIL import Image
import soak


class Board:
    def __init__(self):
        self.time = self.sent = 0
        self.closed = False
        self.status = 200
        self.headers = {"X-Min-Internal-Heap": "90000", "Server-Timing": "model;dur=0"}
        self.images = []
        for gray in (32, 224):
            b = io.BytesIO()
            Image.new("L", (160, 120), gray).save(b, format="JPEG")
            self.images.append(b.getvalue())

    def request(self, method, path):
        self.path = path

    def getresponse(self):
        self.time += .01
        return self

    def read(self):
        if self.path == "/health":
            return json.dumps(dict(ap_up=1, starts=1, stops=0, joins=1, leaves=0, sent=self.sent,
                                   uptime_ms=int(self.time*1000), errors=0, busy=0, sa_timeouts=0)).encode()
        self.sent += 1
        return self.images[self.sent % 2]

    def close(self):
        self.closed = True

    def sleep(self, n):
        self.time += n


class Soak(unittest.TestCase):
    def test_virtual_clock_and_decoded_frames(self):
        board = Board()
        with patch.object(soak, "HTTPConnection", return_value=board), contextlib.redirect_stdout(io.StringIO()):
            soak.run("fake", 2, 1, lambda: board.time, board.sleep)
        self.assertGreaterEqual(board.time, 120)
        self.assertGreater(board.sent, 500)
        self.assertTrue(board.closed)

    def test_interruptions(self):
        b = Board()
        b.request("GET", "/health")
        base = json.loads(b.read())
        good = dict(base, uptime_ms=2000)
        soak.check_health(base, base, good)
        for name in ("starts", "stops", "joins", "leaves", "sa_timeouts", "errors", "busy"):
            with self.subTest(name=name), self.assertRaises(ValueError):
                soak.check_health(base, base, {**good, name: base[name]+1})
        for bad in (base, dict(good, ap_up=0)):
            with self.assertRaises(ValueError):
                soak.check_health(base, base, bad)


if __name__ == "__main__":
    unittest.main()
