# airplane-tracker-esp32

ESP32 + HUB75 panel that shows the nearest plane overhead

## Data providers

- Aircraft positions: [adsb.fi](https://adsb.fi) open data API, with [adsb.lol](https://adsb.lol) as fallback
- Flight routes: [adsbdb](https://api.adsbdb.com), with [adsb.lol](https://adsb.lol) route data as fallback

## Running the firmware on ESP32 with PlatformIO

```powershell
pio run -t upload
```

```powershell
pio device monitor
```