"""Measure a running Sprout board. Only aggregate numbers leave the process."""
import argparse
from base64 import b64encode
from getpass import getpass
from collections import Counter
import hashlib
from http.client import HTTPConnection, HTTPException
from io import BytesIO
import json
import math
import re
import statistics
import struct
import time

from PIL import Image


def validate(mode, body, headers, threshold):
    if mode == "patch":
        if len(body) < 3072 or not all(map(math.isfinite, struct.unpack_from("<768f", body))):
            raise ValueError("Invalid feature vector")
        body = body[3072:]
    if not body.startswith(b"\xff\xd8") or not body.endswith(b"\xff\xd9"):
        raise ValueError("Incomplete JPEG")
    with Image.open(BytesIO(body)) as image:
        if image.format != "JPEG" or image.size != (160, 120):
            raise ValueError("Unexpected image format or size")
        image.load()
        digest = hashlib.sha256(image.tobytes()).digest()

    boxes = []
    if mode == "people":
        boxes = json.loads(headers.get("X-People", "null"))
        if not isinstance(boxes, list) or len(boxes) > 10:
            raise ValueError("Missing or invalid detections")
        for box in boxes:
            if not isinstance(box, list) or len(box) != 5 or any(type(v) is not int for v in box):
                raise ValueError("Malformed box")
            x, y, right, bottom, score = box
            if not (0 <= x <= right < 160 and 0 <= y <= bottom < 120 and threshold <= score <= 100):
                raise ValueError("Invalid coordinates or score")
    timing = re.search(r"model;dur=(\d+)", headers.get("Server-Timing", ""))
    if not timing:
        raise ValueError("Missing model duration")
    heap = int(headers.get("X-Min-Internal-Heap", ""))
    return digest, len(boxes), int(timing.group(1)), heap


def measure(host, mode, samples, threshold, auth):
    path = {"preview": "/capture.jpg", "patch": "/frame",
            "people": f"/people.jpg?threshold={threshold}"}[mode]
    connection = HTTPConnection(host, timeout=8)
    timings, models, heap = [], [], []
    images, errors = set(), Counter()
    positive = 0
    start = time.monotonic()
    for _ in range(samples):
        try:
            before = time.monotonic()
            connection.request("GET", path, headers={"Authorization": auth})
            response = connection.getresponse()
            if response.status != 200:
                raise ValueError(f"HTTP {response.status}")
            body = response.read()
            request_ms = (time.monotonic() - before) * 1000
            digest, count, model_ms, minimum = validate(mode, body, response.headers, threshold)
            timings.append(request_ms)
            models.append(model_ms)
            heap.append(minimum)
            images.add(digest)
            positive += count > 0
        except (OSError, HTTPException, ValueError) as error:
            errors[str(error)] += 1
            connection.close()
            time.sleep(0.25)
    connection.close()
    elapsed = time.monotonic() - start
    report = dict(mode=mode, attempts=samples, valid=len(timings), errors=dict(errors),
                  distinct_decoded_frames=len(images), validated_fps=round(len(timings) / elapsed, 2))
    if timings:
        report.update(median_http_ms=round(statistics.median(timings), 2),
                      p95_http_ms=round(sorted(timings)[math.ceil(0.95 * len(timings)) - 1], 2),
                      minimum_internal_heap_bytes=min(heap), median_model_ms=statistics.median(models))
    if mode == "people":
        report.update(threshold=threshold, frames_with_people=positive)
    return report


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="192.168.4.1")
    parser.add_argument("--samples", type=int, default=30)
    parser.add_argument("--threshold", type=int, default=70)
    parser.add_argument("--mode", choices=["preview", "patch", "people", "all"], default="all")
    args = parser.parse_args()
    if args.samples < 1 or not 20 <= args.threshold <= 95:
        parser.error("Use a positive sample count and threshold from 20 through 95")
    modes = ["preview", "patch", "people"] if args.mode == "all" else [args.mode]
    password = getpass("SPROUT camera password (tap BOOT for serial output): ")
    auth = "Basic " + b64encode(("sprout:" + password).encode()).decode("ascii")
    reports = [measure(args.host, mode, args.samples, args.threshold, auth) for mode in modes]
    print(json.dumps(reports, indent=2))
    raise SystemExit(int(any(r["errors"] for r in reports)))
