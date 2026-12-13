"""Offline camera-response parser tests; all image data is synthetic."""
import hashlib
import io
import json
import struct
import unittest

from PIL import Image

from bench_camera import validate


class CameraValidationTests(unittest.TestCase):
    def setUp(self) -> None:
        stream = io.BytesIO()
        Image.new("RGB", (160, 120), (30, 60, 90)).save(stream, format="JPEG")
        self.jpeg = stream.getvalue()
        self.headers = {"Server-Timing": "capture;dur=4, model;dur=12", "X-Min-Internal-Heap": "64000"}
        with Image.open(io.BytesIO(self.jpeg)) as image:
            self.digest = hashlib.sha256(image.tobytes()).digest()

    def test_preview(self) -> None:
        self.assertEqual(validate("preview", self.jpeg, self.headers, 70), (self.digest, 0, 12, 64000))

    def test_patch(self) -> None:
        body = struct.pack("<768f", *([0.5] * 768)) + self.jpeg
        self.assertEqual(validate("patch", body, self.headers, 70), (self.digest, 0, 12, 64000))

    def test_truncated_patch(self) -> None:
        with self.assertRaisesRegex(ValueError, "Invalid feature vector"):
            validate("patch", bytes(3071), self.headers, 70)

    def test_nonfinite_patch(self) -> None:
        for value in (float("nan"), float("inf"), -float("inf")):
            with self.subTest(value=value), self.assertRaisesRegex(ValueError, "Invalid feature vector"):
                validate("patch", struct.pack("<768f", value, *([0.0] * 767)) + self.jpeg, self.headers, 70)

    def test_empty_and_valid_detections(self) -> None:
        for boxes in ([], [[0, 0, 159, 119, 70]]):
            with self.subTest(boxes=boxes):
                headers = {**self.headers, "X-People": json.dumps(boxes)}
                self.assertEqual(validate("people", self.jpeg, headers, 70), (self.digest, len(boxes), 12, 64000))

    def test_invalid_detections(self) -> None:
        for box in ([-1, 0, 10, 10, 90], [0, 0, 160, 119, 90], [0, 0, 159, 120, 90], [0, 0, 10, 10, 69]):
            with self.subTest(box=box), self.assertRaisesRegex(ValueError, "Invalid coordinates or score"):
                validate("people", self.jpeg, {**self.headers, "X-People": json.dumps([box])}, 70)
