import argparse
import re
import shutil
import subprocess
import sys
from pathlib import Path


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--bump", action="store_true", help="Increment the revision and build before staging")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    config = root / "include/ota_config.h"
    if not config.is_file():
        raise SystemExit("Set OTA_MANIFEST_URL in include/ota_config.h first.")

    url = re.search(r'^\s*#define\s+OTA_MANIFEST_URL\s+"([^"]+)"', config.read_text(), re.M)
    ini = root / "platformio.ini"
    original = ini.read_bytes()
    revision = re.search(rb"-DFW_UPDATE_REVISION=(\d+)\s*$", original, re.M)
    if not url or not url[1].endswith("/manifest.json") or not revision:
        raise SystemExit("Set FW_UPDATE_REVISION and an OTA_MANIFEST_URL ending in /manifest.json.")

    number = int(revision[1]) + int(args.bump)
    if not 0 < number <= 0xFFFFFFFF:
        raise SystemExit("OTA revision is outside the supported range.")
    if args.bump:
        ini.write_bytes(original[:revision.start(1)] + str(number).encode() + original[revision.end(1):])
    try:
        if args.bump:
            subprocess.run(["pio", "run", "-e", "esp32s3_audio"], cwd=root, check=True)
        stage(root, url[1], number)
    except BaseException:
        if args.bump:
            ini.write_bytes(original)
        raise


def stage(root, url, revision):
    name = f"firmware-{revision}.bin"
    image = root / ".pio/build/esp32s3_audio/firmware.bin"
    output = root / "ota"
    output.mkdir(parents=True, exist_ok=True)
    manifest = subprocess.check_output([
        sys.executable, str(root / "tools/ota_manifest.py"), str(image), str(revision),
        url.rsplit("/", 1)[0] + "/" + name,
    ])
    shutil.copyfile(image, output / name)
    (output / "manifest.json").write_bytes(manifest)
    print(f"Ready to commit: ota/{name} and ota/manifest.json")


if __name__ == "__main__":
    main()
