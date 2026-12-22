set windows-shell := ["powershell.exe", "-NoLogo", "-NoProfile", "-Command"]

default:
    @just --list

build:
    pio run -e esp32s3_audio

flash port="COM4":
    pio run -e esp32s3_audio -t upload --upload-port {{port}}

[env("PLATFORMIO_BUILD_DIR", ".pio/native-build")]
test:
    pio test -e native

ota-release: test
    python tools/stage_ota.py --bump
