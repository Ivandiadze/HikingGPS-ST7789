# Unified status UI
 
The status panel uses one renderer on all pages: title and battery on the first row; GPS fix type, number of used satellites and four HDOP quality bars on the second row, alongside the moving-time clock. Displayed time is trip elapsed time (HH:MM), not GPS UTC. GPS search retains its separate search timer. Battery voltage is measured; no charge percentage is estimated without a validated curve. The battery symbol uses polarity marks when charge percentage is unavailable.

The same 2-pixel stroke style is used for clock, battery, dish, mountain and north arrow. The dashboard retains its large elapsed time; compass ascent/descent move into the right column; current altitude stays above the profile. A failed checkpoint replaces the first-row title with FLASH ERROR while retaining the other indicators. Save and delete screens retain their original logic.

[Core pages](StatusUI-preview.png) · [Other states](StatusUI-states.png)

Actual 240×240 monochrome frames are rendered by C++ on a host and enlarged with nearest-neighbor sampling. All numbers are simulated. The 12-case test compares common status pixels across the six core views, checks the margin, SPI stripe conversion and deterministic redraw and runs the existing host controls/storage/navigation checks. It does not validate physical hardware.

```sh
g++ -std=c++11 -O1 tools/status_preview.cpp -o status-preview
./status-preview
python3 tools/status_gallery.py
```

The [ESP32-C3 application](../bin/firmware.bin), [checksums](../SHA256.txt) and [full gallery](screens) use the unified UI from b335dc1. The [comparison](comparison.csv) measures changes against original Mono v2 artwork, including the intentional header redesign. See [build results](../README.md#verified-esp32-c3-build) before bench testing.
