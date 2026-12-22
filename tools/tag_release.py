import argparse
import re
import subprocess
import sys
from pathlib import Path


def main():
    parser = argparse.ArgumentParser(description="Build an ESP32 firmware release from a GitHub tag.")
    parser.add_argument("tag")
    parser.add_argument("repository", help="GitHub owner/repository")
    args = parser.parse_args()
    version = re.fullmatch(r"v(0|[1-9][0-9]{0,2})\.(0|[1-9][0-9]{0,2})\.(0|[1-9][0-9]{0,2})", args.tag)
    if not version:
        parser.error("expected vMAJOR.MINOR.PATCH with each component between 0 and 999")
    major, minor, patch = map(int, version.groups())
    revision = major * 1_000_000 + minor * 1_000 + patch
    if revision == 0:
        parser.error("the release revision must be nonzero")

    root = Path(__file__).resolve().parents[1]
    config = root / "platformio.ini"
    original = config.read_bytes()
    updated, version_count = re.subn(
        rb'(?m)(-DFW_VERSION=\\")[^"\r\n]*?(\\")',
        lambda match: match[1] + args.tag[1:].encode() + match[2],
        original,
    )
    updated, revision_count = re.subn(
        rb"-DFW_UPDATE_REVISION=\d+", f"-DFW_UPDATE_REVISION={revision}".encode(), updated
    )
    if version_count != 1 or revision_count != 1:
        raise SystemExit("Expected exactly one firmware version and OTA revision flag.")

    output = root / ".pio/github-release"
    output.mkdir(parents=True, exist_ok=True)
    image = root / ".pio/build/esp32s3_audio/firmware.bin"
    config.write_bytes(updated)
    try:
        subprocess.run(["pio", "run", "-e", "esp32s3_audio"], cwd=root, check=True)
        url = f"https://github.com/{args.repository}/releases/download/{args.tag}/firmware.bin"
        subprocess.run([
            sys.executable, str(root / "tools/ota_manifest.py"), str(image),
            str(revision), url, "--output", str(output / "manifest.json"),
        ], check=True)
        (output / "firmware.bin").write_bytes(image.read_bytes())
    finally:
        config.write_bytes(original)


if __name__ == "__main__":
    main()
