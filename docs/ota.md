# Firmware updates

The release manifest URL is set in `include/ota_config.h`. Build and flash `esp32s3_audio` over USB once to install that URL.

For each release, increment `FW_UPDATE_REVISION` in `platformio.ini`, replace either local PCM asset if needed, then build `esp32s3_audio`. Generate the manifest using the same revision:

```powershell
pio run -e esp32s3_audio
python tools/ota_manifest.py .pio/build/esp32s3_audio/firmware.bin 2 https://updates.example.com/flight-display/firmware-2.bin --output manifest.json
```

As an alternative to the manual steps above, run `just ota-release` from a terminal with PlatformIO available. It runs the tests, increments the revision, builds, and writes the numbered binary and manifest directly to `ota/`. It restores the previous revision if the build or file generation fails. Use `just flash` for the initial USB install on COM4, or `just flash COM5` to select a different port.

For the GitHub release path, commit the new binary and updated manifest together, then push to the configured branch.

Upload the numbered binary first, then publish the manifest. Serve both files on the same HTTPS origin with a content length and no redirects. The firmware binary contains both songs, so only publish it where you intend those recordings to be available.

The display checks every 15 minutes once it has Wi-Fi and a valid clock. It verifies the image's size and SHA-256 before selecting the inactive OTA slot. Release access is controlled by the HTTPS host. A release that fails to start is skipped after rollback. Publish a higher revision for the replacement.
