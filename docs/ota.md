# Firmware updates

The ESP32 checks the latest stable GitHub Release every 15 minutes. Keep the repository public for credential-free downloads. The firmware contains both recordings.

## One-time setup

1. If you intend to distribute the recordings, create a GitHub prerelease tagged `audio-inputs` and attach `assets/setup_song.pcm` and `assets/normal_sound.pcm`. Keep it marked as a prerelease. The CI build uses these as inputs.
2. Build and flash `esp32s3_audio` over USB once to install the GitHub Releases URL.

## Publish a version

```powershell
git tag v0.1.0
git push origin v0.1.0
```

GitHub Actions runs the native tests, builds the tagged version, and publishes `firmware.bin` and `manifest.json` to that release. Each version component must be between 0 and 999. For example, `v0.1.0` maps to OTA revision 1000. Publish a higher version for each replacement.

The manifest references the firmware for its exact tag. The updater verifies HTTPS, file size, and SHA-256 before selecting the inactive slot. It skips failed revisions after rollback.

A new version is on trial until it fetches flights once. It is rolled back if it restarts before then, or if 10 minutes pass without a successful fetch. A power cut during the trial or a long outage can therefore reject a good version, and you need to publish a higher one.

`just ota-release` is a local packaging command and does not publish to GitHub.
