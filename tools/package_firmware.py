"""Build the downloadable firmware bundle with the matching offline notices."""

import hashlib
from pathlib import Path
from tempfile import TemporaryDirectory
from zipfile import ZIP_DEFLATED, ZipFile, ZipInfo


def main():
    root = Path(__file__).resolve().parents[1]
    firmware = root / "firmware"
    binary = firmware / "Cactus-Vision-Sprout-Selftest.bin"
    checksums = firmware / "SHA256SUMS"
    digest = hashlib.sha256(binary.read_bytes()).hexdigest()
    if checksums.read_text().split() != [digest, binary.name]:
        raise SystemExit("Firmware does not match firmware/SHA256SUMS")

    notices = root / "THIRD_PARTY_NOTICES.md"
    if digest not in notices.read_text():
        raise SystemExit("Review third-party notices for this firmware digest")

    files = [binary, checksums, firmware / "FLASHING.md", notices, root / "NOTICE.md",
             root / "LICENSE", root / "LICENSE-model.txt", *sorted((root / "licenses").glob("*.txt"))]
    destination = firmware / "Cactus-Vision-Sprout-ESP32S3.zip"
    with TemporaryDirectory(dir=firmware) as directory:
        temporary = Path(directory) / destination.name
        with ZipFile(temporary, "w") as archive:
            for path in files:
                name = path.relative_to(root).as_posix()
                if path.name == "FLASHING.md":
                    name = path.name
                info = ZipInfo(name, date_time=(1980, 1, 1, 0, 0, 0))
                info.create_system = 3
                info.external_attr = 0o100644 << 16
                archive.writestr(info, path.read_bytes(), compress_type=ZIP_DEFLATED)
        temporary.replace(destination)
    print(destination.name, hashlib.sha256(destination.read_bytes()).hexdigest())


if __name__ == "__main__":
    main()
