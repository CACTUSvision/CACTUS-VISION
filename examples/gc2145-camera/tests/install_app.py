"""App-only installer for extracted SPROUT camera bundles, esptool 4.14.0."""
import argparse
import hashlib
from pathlib import Path
import re
import subprocess
import sys
import tempfile


def require(ok, message):
    if not ok:
        raise SystemExit(message)


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def install(bundle, backup, run, control=False):
    hashes = {}
    for row in (bundle / "SHA256SUMS").read_text().splitlines():
        sha, name = row.split()
        hashes[name] = sha
    app = "control/sprout_camera.bin" if control else "sprout_camera.bin"
    table = "partition_table/partition-table.bin"
    for name in (app, table):
        require(digest(bundle / name) == hashes[name], "Corrupt file " + name)
    require((bundle / app).stat().st_size <= 0x300000, "Application too large")
    require(not backup.exists(), "Choose a new backup directory. Existing backups are never replaced.")
    security = run("get_security_info")
    require("Secure Boot: Disabled" in security and "Flash Encryption: Disabled" in security,
            "Cannot confirm an unencrypted board with secure boot off. Stopping.")
    with tempfile.TemporaryDirectory() as tmp:
        current = Path(tmp) / "table.bin"
        run("read_flash", "0x8000", "0xc00", current)
        require(current.read_bytes() == (bundle / table).read_bytes(),
                "Partition mismatch. Do not use the merged image to bypass this check.")
    backup.mkdir(mode=0o700)
    previous = backup / "previous.bin"
    run("read_flash", "0x10000", "0x300000", previous)
    data = previous.read_bytes()
    require(len(data) == 0x300000 and data[0] == 0xe9 and
            data[80:112].split(b"\0")[0] == b"sprout_camera",
            "Expected an existing sprout_camera application. No write attempted.")
    run("verify_flash", "0x10000", previous)
    (backup / "SHA256SUMS").write_text(digest(previous) + "  previous.bin\n")
    print("Verified rollback file", previous)
    run("write_flash", "0x10000", bundle / app)
    run("verify_flash", "0x10000", bundle / app)
    print("Verified app-only installation", app, hashes[app])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--port", required=True)
    parser.add_argument("--backup", type=Path, required=True)
    parser.add_argument("--bundle", type=Path, default=Path.cwd())
    parser.add_argument("--control", action="store_true", help="Install the bandwidth comparison build")
    args = parser.parse_args()

    def command(*params):
        print("Running", params[0], flush=True)
        process = subprocess.run([sys.executable, "-m", "esptool", "--chip", "esp32s3", "--port",
                                  args.port, "--baud", "460800", *map(str, params)],
                                 stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        if process.returncode:
            raise SystemExit(re.sub(r"(?i)(?:[0-9a-f]{2}:){5}[0-9a-f]{2}",
                                    "[redacted]", process.stdout[-1400:]))
        return process.stdout

    install(args.bundle, args.backup, command, args.control)
