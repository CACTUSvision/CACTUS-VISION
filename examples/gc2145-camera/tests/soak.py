"""Exercise one Sprout client. No images, identifiers or credentials are saved."""
import argparse
from http.client import HTTPConnection, HTTPException
import json
import time

from bench_camera import validate


def check_health(first, prev, current):
    if current["ap_up"] != 1 or current["uptime_ms"] <= prev["uptime_ms"]:
        raise ValueError("AP down or uptime interrupted")
    for name in ("starts", "stops", "leaves", "joins", "sa_timeouts", "errors", "busy"):
        if current[name] != first[name]:
            raise ValueError(f"{name} changed during the run")


def run(host, minutes, preview, clock=time.monotonic, sleep=time.sleep):
    conn = HTTPConnection(host, timeout=8)

    def get(path):
        conn.request("GET", path)
        resp = conn.getresponse()
        data = resp.read()
        if resp.status != 200:
            raise ValueError(f"{path} HTTP {resp.status}")
        return data, resp.headers

    def health():
        data = json.loads(get("/health")[0])
        print(json.dumps(data), flush=True)
        return data

    try:
        first = prev = health()
        if first["ap_up"] != 1 or first["starts"] != 1 or first["stops"] or first["sa_timeouts"]:
            raise ValueError("Start with a clean boot and check the serial log")
        start = clock()
        next_check = start + 30
        frames = changes = 0
        last = None
        # Run the preview for the full requested interval even if a health
        # probe straddles the transition out of the idle phase.
        begin = start + (minutes - preview) * 60
        while clock() < begin:
            sleep(max(0, min(next_check, begin) - clock()))
            sample = health()
            check_health(first, prev, sample)
            prev = sample
            next_check = clock() + 30
        until = clock() + preview * 60
        while clock() < until:
            body, headers = get("/capture.jpg")
            digest, _, _, _ = validate("preview", body, headers, 70)
            frames += 1
            changes += last is not None and last != digest
            last = digest
            if clock() >= next_check:
                sample = health()
                check_health(first, prev, sample)
                prev = sample
                next_check = clock() + 30
            sleep(.1)
        end = health()
        check_health(first, prev, end)
        print(json.dumps(dict(elapsed=round(clock()-start, 2), frames=frames, changes=changes)))
        if not changes or end["sent"] - first["sent"] < frames:
            raise ValueError("No frame variation or sent counter inconsistent")
    finally:
        conn.close()


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="192.168.4.1")
    parser.add_argument("--minutes", type=int, default=60)
    parser.add_argument("--preview", type=int, default=30)
    args = parser.parse_args()
    if not 0 < args.preview <= args.minutes:
        parser.error("Require 0 < preview <= minutes")
    try:
        run(args.host, args.minutes, args.preview)
    except (OSError, HTTPException, ValueError, KeyError) as exc:
        raise SystemExit(f"Interrupted: {exc}") from exc
