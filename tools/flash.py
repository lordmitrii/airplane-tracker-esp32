import os
import re
import subprocess
import sys
from pathlib import Path


def main():
    root = Path(__file__).resolve().parents[1]
    config = root / "include/telemetry_config.h"
    if not config.is_file():
        raise SystemExit("Copy include/telemetry_config.example.h to include/telemetry_config.h and set your values.")

    token = re.search(r'^\s*#define\s+TELEMETRY_TOKEN\s+"(glc_[^"]+)"', config.read_text(), re.M)
    if not token or token[1] == "glc_your_token_here":
        raise SystemExit("Please set TELEMETRY_TOKEN in include/telemetry_config.h.")

    tags = subprocess.check_output(["git", "tag", "--list", "v*"], cwd=root, text=True).split()
    versions = [tuple(map(int, tag[1:].split("."))) for tag in tags if re.fullmatch(r"v\d+\.\d+\.\d+", tag)]
    major, minor, patch = max(versions, default=(0, 0, 0))
    revision = major * 1_000_000 + minor * 1_000 + patch + 999

    environment = dict(os.environ, PLATFORMIO_BUILD_FLAGS=f"-DTELEMETRY_PROVISION -DUSB_REVISION={revision}")
    command = ["pio", "run", "-e", "esp32s3_audio", "-t", "upload", "--upload-port", sys.argv[1]]
    sys.exit(subprocess.run(command, cwd=root, env=environment).returncode)


if __name__ == "__main__":
    main()
