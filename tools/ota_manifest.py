import argparse
import hashlib
import json
from pathlib import Path
from urllib.parse import urlsplit


def main():
    parser = argparse.ArgumentParser(description="Write the OTA manifest for an S3 audio build.")
    parser.add_argument("firmware", type=Path)
    parser.add_argument("revision", type=int)
    parser.add_argument("url", help="Direct HTTPS URL of the firmware binary")
    parser.add_argument("--output", type=Path, help="Write the manifest here instead of stdout")
    args = parser.parse_args()

    url = urlsplit(args.url)
    if (
        url.scheme != "https"
        or not url.hostname
        or not url.path
        or url.username is not None
        or url.query
        or url.fragment
        or any(char.isspace() or char == "\\" for char in args.url)
    ):
        parser.error("the firmware needs a direct HTTPS URL without credentials, query or fragment")
    if not 0 < args.revision <= 0xFFFFFFFF:
        parser.error("revision must be a positive 32-bit integer")

    image = args.firmware.read_bytes()
    if not image or image[0] != 0xE9 or len(image) > 6_553_600:
        parser.error("expected an ESP32 app binary that fits the 6.25 MiB slot")
    if b"glc_" in image:
        parser.error("the firmware contains a Grafana token; rebuild it without TELEMETRY_PROVISION")
    manifest = json.dumps({
        "target": "seengreat-esp32s3-audio",
        "revision": args.revision,
        "size": len(image),
        "url": args.url,
        "sha256": hashlib.sha256(image).hexdigest(),
    }, indent=2) + "\n"
    if args.output:
        args.output.write_text(manifest, encoding="utf-8")
    else:
        print(manifest, end="")


if __name__ == "__main__":
    main()
