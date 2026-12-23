# HikingGPS · ESP32-C3 SuperMini / ST7789

A two-button hiking GPS that records a trail, plots elevation and guides you back along the same route. It runs offline on a 4 MB ESP32-C3 SuperMini with a factory ZJY-IPS130-V2.0 panel (ST7789, 240 × 240), a NEO-6M receiver and a GY-87 sensor board.

[BOM](#bill-of-materials) · [Wiring](#wiring) · [Build and flash](#build-and-flash) · [Controls](#controls) · [GPX to iPhone](#gpx-to-iphone) · [Screens](#screens) · [Calibration](#calibration) · [Bench tests](#bench-tests)

![Current ST7789 interface: recording, return, trail map, compass, elevation and GPS status](docs/StatusUI-preview.png)

*Actual 240 × 240 monochrome frames rendered by the C++ firmware on a host with simulated data. The same two-row status panel is used throughout the interface.*

## First hike

1. Go outdoors with a clear view of the sky. Wait for **READY**. If the screen says **NO NMEA**, check receiver power and the TX wire to GPIO6.
2. Tap **ACTION** to start. The first accepted position becomes the trailhead. Tap again to pause or resume.
3. From the dashboard, tap **MODE** twice to open the map. Hold **ACTION** for 0.8 seconds and release to change the scale.
4. Double-tap **ACTION** to finish. Confirm **SAVE**, then choose **EXPORT GPX** for OsmAnd, **RETURN** to retrace the route or **NEW** to prepare another recording.

> **Enclosed prototype tested over USB.** The ESP32-C3 ran the firmware linked below with an MPU6050, QMC5883P and barometer. The [tilt tests](#tilt-compensation) measured heading changes of 1.20 to 5.25 degrees. Absolute north accuracy, battery operation and return navigation still need outdoor verification.

## First field test

Use a familiar open route with a known start and a measured 100 m outbound leg. Keep an independent navigation method available. **SAVE replaces the only saved route.** Check for a draft before starting.

1. With the device stationary, wait for the gyro and inspect the heading at four cardinal directions. Check for a fixed 90° or 180° offset with the display in its final mounting position.
2. On GPS STATUS record time to READY, satellites used / visible and HDOP. Wait for a stable fix before recording. If NO FIX persists, capture the [diagnostic fields](#gps-diagnostics).
3. Record two stationary minutes, then walk the measured leg. Note drift, measured distance and any gaps. Save only if the previous route can be replaced.
4. Choose RETURN, retrace the same path and note where ARRIVED appears. Check the saved route after restarting.

## Bill of materials

Quantities are for one device. References match the [Rev B schematic](docs/HikingGPS-Schematic-RevB.pdf).

| Ref. | Qty | Part | Specification |
| --- | ---: | --- | --- |
| U3 | 1 | ESP32-C3 SuperMini | 4 MB flash, native USB-C |
| U4 | 1 | GY-GPS6MV2 | u-blox NEO-6M GPS receiver, UART |
| ANT1 | 1 | GPS patch antenna | Cable and connector to match U4. Often supplied with the receiver |
| U5 | 1 | ZJY-IPS130-V2.0 | 1.3-inch ST7789 IPS, 240 × 240, seven-pin SPI header without CS |
| U6 | 1 | HW-290 / GY-87 | MPU6050, QMC5883P and BMP180-compatible barometer on one board |
| SW2, SW3 | 2 | Momentary pushbuttons | Normally open, one each for MODE and ACTION |
| BT1 | 1 | Protected 18650 cell | 1S Li-ion, 4.20 V fully charged |
| U1 | 1 | V473 charger module | USB-C, single-cell Li-ion. Verify charge current against the cell rating |
| U2 | 1 | V264 boost converter | Adjustable output set to 5.00 V with JP1 removed |
| SW1 | 1 | Power switch | Latching, rated for the converter input current |
| JP1 | 1 | Removable power link | Two-pin header with shunt. Remove before powering U3 over USB |
| R1, R2 | 2 | Resistors | 100 kΩ each, 1% tolerance, battery voltage divider |
| C1 | 1 | Capacitor | 100 nF from BAT_ADC to GND |

The [alternative power circuit](#alternative-power-and-battery-sensing-with-a-protected-tp4056-board) uses different modules. Order only one set of power components.

## Wiring

**Full schematic for the photographed modules** · [A3 PDF](docs/HikingGPS-Schematic-RevB.pdf) · [Vector schematic](docs/HikingGPS-Schematic-RevB.svg)

![Complete wiring for HikingGPS](docs/HikingGPS-Schematic-RevB.svg)

Rev B records the wiring at 42aebfb. The new compass driver uses the same pins. U1 (V473) and U2 (V264) are hardware modules. The firmware monitors battery voltage through GPIO0. Verify the cell protection, charger settings and converter output before applying power. The alternative protected charger below has different terminals.

### HW-290 sensor board (U6)

GPIO4 is SDA and GPIO5 is SCL. MPU6050 bypass exposes the auxiliary bus. The accelerometer supplies tilt compensation. The MPU6050 gyroscope tracks turns between magnetic heading updates. A BMP180/BMP085-compatible pressure sensor at 0x77 supplies altitude and elevation changes. The exact parts on a given board require bench verification.

On reset the first successfully configured magnetometer wins, in table order.

| USB log at 115200 baud | Probe | Output |
|---|---|---|
| `MAG=1E MODEL=HMC5883L` | H43 at 0x0A–0x0C | XZY, high byte first |
| `MAG=2C MODEL=QMC5883P` | ID 0x80 at 0x00 and mode readback | XYZ from 0x01, low byte first |
| `MAG=0D MODEL=QMC5883L` | ID 0xFF at 0x0D and mode readback | XYZ from 0x00, low byte first |

The [QMC5883P register map](https://www.qstcorp.com/upload/pdf/202512/2C939E5AA0704285BC3BE71132B8629B.pdf#page=12) uses normal mode at 50 Hz and ±8 G in this build. A missing device gives `MAG=00 MODEL=NONE`. Recalibrate after replacing a module. Verify all four cardinal directions and tilt on the assembled unit before relying on headings.

### Signal connections

![Display wiring with the screen facing you and pins at the top](docs/Wiring.png)

**U5 reset (RES) connects to GPIO21.** The factory board has no CS header. It needs no solder modification. Keep its SPI clock and data lines dedicated to the display. GPIO20 and GPIO21 replace the UART0 functions, so use native USB CDC for logs. Keep the receiver on UART1.

Read the header from left to right with the screen facing you and pins at the top. The order reverses when viewed from behind. Leave BLK open for the first test, as described in the [module listing](https://ssdielect.com/lcd-tft/2941-zjy-ips130-v2-0.html). The TFT labels SCL and SDA refer to SPI. The GY-87 uses separate I²C pins.

```mermaid
flowchart LR
    GPS["GY-GPS6MV2 · NEO-6M"] -->|"TX to GPIO6 · 9600 8N1"| ESP["ESP32-C3 SuperMini"]
    ESP ---|"GPIO4 SDA · GPIO5 SCL"| BUS["Shared I2C bus"]
    ESP ---|"SCLK 7 · MOSI 10 · RES 21 · DC 20"| TFT["ZJY-IPS130-V2.0 · BLK open"]
    BUS ---|"SDA · SCL"| GY["GY-87 · MPU6050 / MAG / BMP180"]
    ESP ---|"GPIO1"| MODE["MODE · normally open"]
    ESP ---|"GPIO3"| ACT["ACTION · normally open"]
    MODE --- GND["System GND"]
    ACT --- GND
    ESP ---|"GND"| GND
```

| Module | Signal | Connection |
| --- | --- | --- |
| GY-87 | SDA / SCL | GPIO4 / GPIO5, with pull-ups to 3.3 V only |
| ST7789 | GND / VCC | Common GND / 3V3 |
| ST7789 | SCL / SDA | GPIO7 SCLK / GPIO10 MOSI |
| ST7789 | RES / DC | GPIO21 reset / GPIO20 data-command |
| ST7789 | BLK | Leave open. No GPIO drive |
| GY-87 | Supply / GND | Verified 3.3 V input or rated regulated VIN / system GND |
| GY-GPS6MV2 | TX / RX | TX to GPIO6 at 3.3 V logic. Leave RX open |
| GY-GPS6MV2 | Supply / GND | Verified 3.3 V input or rated regulated VIN / system GND |
| MODE / ACTION | Normally open contacts | GPIO1 / GPIO3 to GND. Both use internal pull-ups |
| Battery monitor | R1 and R2 midpoint | GPIO0, ADC1 channel 0 |
| V264 (U2) | OUT / GND | SuperMini 5V or VBUS / GND, after adjustment |

Check the current budget and breakout input ratings. Use 5 V only on a verified 5 V input with an onboard regulator. Check idle SDA, SCL and GPS TX levels before connecting GPIOs. Use level translation if needed. Avoid external JTAG on the shared pins. See the [SuperMini pinout](https://www.espboards.dev/esp32/esp32-c3-super-mini/), [Espressif GPIO table](https://docs.espressif.com/projects/esp-idf/en/release-v5.1/esp32c3/api-reference/peripherals/gpio.html) and [ADC reference](https://docs.espressif.com/projects/arduino-esp32/en/latest/api/adc.html).

### Alternative power and battery sensing with a protected TP4056 board

```mermaid
flowchart LR
    USB["USB-C charging input"] --> TP["TP4056 with cell protection"]
    BAT["Single 18650 cell"] ---|"Cell + to B+ · cell − to B−"| TP
    TP -->|"OUT+"| SW["S1 · latching switch"]
    SW -->|"Switched cell +"| BOOST["SX1308 IN+"]
    BOOST -->|"OUT+ · adjusted to 5.00 V"| ESP["SuperMini 5V / VBUS"]
    SW --> R1["R1 · 100 kΩ"]
    R1 --- ADC["GPIO0 · ADC"]
    ADC --- R2["R2 · 100 kΩ"]
    ADC --- C["Optional 100 nF"]
    TP ---|"OUT−"| G["System GND"]
    R2 --- G
    C --- G
    G ---|"IN− and OUT−"| BOOST
    G ---|"GND"| ESP
```

- Use a [protected TP4056 module](https://make.epfl.ch/storage/media/1242/Module_charge_TP4056.pdf#page=5) with separate B and OUT pads. Verify polarity, protection and the cell's permitted charging current. The selected charger is rated at 1 A. Connect the cell only to B+ and B−. **Do not bridge B− to system GND.**
- The drawing places S1 in the protected positive lead, before both loads. Choose a switch rated for the converter's input current. Turn it off when charging. The TP4056 board has no dedicated power path for simultaneous charging and operation.
- With the ESP disconnected, set the [SX1308](https://manuals.plus/ae/32368739605) to **5.00 V** using a meter. Recheck under a test load. Disconnect external 5 V before powering the ESP through its own USB port. Keep the two 5 V sources isolated.
- If you already use the original two-pole switch, use one pole between boost OUT+ and the ESP 5V pin and the other between TP4056 OUT+ and R1. Feed boost IN+ directly from TP4056 OUT+. This leaves the converter powered when the ESP is off. Disconnect the converter for charging. Both layouts use the same firmware.
- R1 and R2 halve the cell voltage. At 4.20 V, expect 2.10 V at GPIO0. Place the optional capacitor from the midpoint to ground. Starting from a gain of 2, set `BAT_GAIN` to twice the meter reading divided by the displayed voltage. Ignore battery readings if the divider is absent.
- Place the antenna facing the sky. Keep the magnetometer away from the battery, power wiring, magnets and converter.

## Build and flash

Use PlatformIO Core with the Arduino framework. The [project configuration](platformio.ini) targets the 4 MB ESP32-C3 with native USB CDC. Edit [config.h](src/config.h) before building if your wiring differs.

```sh
pio run -e c3
pio run -e c3 -t upload
pio device monitor -b 115200
```

Use `--upload-port COM5` with the actual board port if autodetection fails. To enter the bootloader manually, hold BOOT, press and release RESET, then release BOOT. Reset after uploading.

The firmware mounts LittleFS without formatting. If FS=0, check the partition layout and preserve existing data before recovery.

This build used Espressif32 6.10.0, Arduino-ESP32 2.0.17, Adafruit ST7735 and ST7789 1.12.0, BMP085 Library 1.2.4 and TinyGPSPlus 1.1.0.

### Verified ESP32-C3 build

Built for the stock seven-pin panel with `pio run -e c3` and LIMIT=4096. All seven host suites passed. The full gallery covers 59 cases and the shared status suite covers 12 scenarios. The offline simulator verified 1,250 NMEA sentences, including six invalid fixes.

| Resource | Used | Budget | Usage |
| --- | ---: | ---: | ---: |
| Static RAM | 121,404 B | 327,680 B | 37.0% |
| Application flash | 1,064,178 B | 1,310,720 B | 81.2% |

[Download the application image](bin/firmware.bin) · [SHA-256 manifest](SHA256.txt)

`18be3ca5359273dca11c2165825e9ffb07ffd6a17196957410879a35c6575b4e`

The application image matches the PlatformIO output byte for byte. esptool validated its checksum and embedded hash. Use PlatformIO for the first upload to a blank board so the bootloader and partition table are included. Preserve existing LittleFS data.

Before testing, match the six connections to the diagram above. The panel uses dedicated SPI mode 3 with a 20 MHz pixel clock. On reset the USB console prints `ZJY-IPS130-V2.0 SPI3 SCLK=7 MOSI=10 RES=21 DC=20 CS=-1 BLK=-1 pixelHz=20000000 rotation=2`. This identifies the build even though the write-only panel cannot acknowledge initialization. The controller rotates all pages 180° (ROT=2). Gallery previews remain upright in logical screen coordinates. With no extra offsets, verify all four margins, black background and white text. Cycle through all five pages and check for clipping, flicker or stalled GPS input. See [bench tests](#bench-tests).

[Unified UI and host tests](docs/StatusUI.md) · [Rendering notes](docs/ST7789.md) · [59 frames](docs/screens) · [Offline viewer](docs/Viewer.html) · [GPS screens](docs/Satellites.png)

## GPX to iPhone

1. On **TRACK SAVED**, tap **MD** until **EXPORT GPX** is highlighted and press **ACT**. Alternatively, hold **ACT + MD** together for three seconds from a normal screen. Pause recording first and exit return navigation. A paused draft takes priority over the last saved track.
2. Scan the Wi-Fi QR with the iPhone camera. Join the temporary **HikingGPS-XXXX** network and stay connected even if iOS reports no internet. The screen also shows the network name and key for manual entry.
3. When the phone joins, the display switches to a second QR for **http://192.168.4.1/**. Scan it to open the page in a full browser or enter the address in Safari. The tracker does not redirect connectivity checks. If iOS offers **Use Without Internet**, choose it to remain connected. Avoid the Captive Wi-Fi login window because it can display the GPX as text.
4. Review the track, distance, moving time, ascent, descent and elevation profile. The line preview is north-up and works offline. Tap **Download GPX** and confirm the download in Safari. Wait for it to finish before disconnecting. In Safari Downloads or Files, select the file and choose **Share → OsmAnd**. You can also import the file from Tracks in OsmAnd. Download basemaps before a hike.
5. Press **ACT** on the tracker or **Disconnect** in the browser to switch Wi-Fi off. The session also expires after five minutes without activity. Recording stays paused until you resume it.

The tracker accepts one phone and generates a new password on each start. The page and track stay on the local network. Anyone who can join the network can read the track over HTTP, so keep the QR and key private. There is no cloud upload. Export leaves the recording and the saved file intact.

The device streams GPX 1.1 in small chunks. The first and last track points mark the endpoints. Pauses and lost fixes start separate segments. New points use GPS UTC and barometric elevation when available. Missing values are omitted. The first valid timestamp supplies the filename, for example `HikingGPS_2026-12-21_143015Z.gpx`. Tracks without timestamps use `HikingGPS_track.gpx`.

### Export verification

The ESP32-C3 loaded a four-point track saved by the earlier firmware. USB reported QR widths of 33 and 25 modules and 135,660 bytes of free heap on portal startup. The GPX endpoint sends an attachment with a .gpx filename and application/octet-stream to discourage inline XML rendering. The host tests exercise a 4,096-point track, segment boundaries, UTC, missing altitude, CRC rejection, button combinations and session timeout. The Node test runs the page logic with a simulated canvas. Physical phone and OsmAnd behavior should be checked separately.

The [page](web/index.html) is embedded as gzip in flash. Run `python tools/embed_web.py` after editing it, then rebuild with PlatformIO. Do not upload a filesystem image. USB commands `WIFI GPX` and `WIFI OFF` open and close a session at 115200 baud.

```sh
python tools/embed_web.py
mkdir -p .pio
g++ -std=c++11 -O1 tools/export_test.cpp -o .pio/export-test
.pio/export-test
python tools/verify_export.py
node tools/portal_test.mjs
```

## Controls

![MODE and ACTION button guide, including screen order, zoom and confirmation](Buttons.png)

| Gesture | During a hike | In a menu |
| --- | --- | --- |
| Tap MODE | Cycle through dashboard, compass, map, elevation and GPS status | Change the selection |
| Hold MODE for 0.8 s | Start or end return navigation | Cancel STOP TRACK or go back from DELETE? |
| Tap ACTION | Start, pause or resume | Confirm the selection |
| Double-tap ACTION within 300 ms | Open STOP TRACK or end return navigation | Use single taps to confirm |
| Hold ACTION for 0.8 s on the map | Change the zoom level without pausing | — |
| Hold ACTION + MODE for 3 s | Export a paused or saved track | Also available from TRACK SAVED |

The firmware debounces switches for 30 ms. A single ACTION takes effect after the 300 ms double-tap window. Allow more than 300 ms between confirmations.

**SAVE replaces the previously saved route.** Choose EXPORT GPX to download it, RETURN to follow it back or NEW to return to READY. DELETE affects only the draft and requires a second confirmation. CANCEL is selected by default. Holding MODE on STOP TRACK restores the previous recording or pause state.

[Control states](docs/controls.png)

## Screens

### Unified status panel

All screens share the same two-row header, including the GPS search, paused, return and confirmation states. Icons are drawn with the same monochrome pixel style and consistent padding; the status panel does not require an additional framebuffer.

| Indicator | Meaning |
| --- | --- |
| Screen title / REC dot | Current view; the filled dot marks recording mode |
| Battery icon + voltage | Measured cell voltage, for example `4.08 V`. The +/− marks indicate a voltage readout, not a charge percentage. `--` means a reading is unavailable. A missing divider cannot reliably be detected by software. |
| Satellite icon + `3D 09` | GPS fix type and number of satellites used; `2D`, `FIX`, `NO FIX` and `--` reflect available or missing data |
| Four quality bars | HDOP-based satellite geometry indicator; not radio signal strength |
| Clock + `02:46` | Moving time for the trip (HH:MM), not local time or GPS UTC. GPS SEARCH also has its own search timer. |

A failed checkpoint displays **FLASH ERROR** in the header without moving the battery, GPS or clock indicators. The dashboard retains its larger elapsed-time value for easy reading while hiking.

![Current UI states: GPS search, lost fix, pause, ready, 2D fix and stop track](docs/StatusUI-states.png)

### Recording and return

The dashboard displays distance, moving time and barometric altitude. The first accepted fix anchors the route. While moving, the recorder adds a point at 10 m or after 15 seconds with at least 4 m of displacement. The speed filter can undercount very slow walking. Distance is the sum of recorded segments, so a short tail before pausing may be missing.

Return mode targets the recorded points in reverse order. The arrow shows the direction to the next point. HEADING shows device orientation. HOME DIST measures straight-line distance to the start. GAP gives the direct distance to the next recorded endpoint across a break. With **N UP**, the arrow is relative to north and NEXT BRG gives the target bearing. With a calibrated compass, the top of the case is forward. A waypoint counts within 10 m or when the segment between nearby fixes crosses its radius. **ARRIVED** requires three consecutive fixes within 15 m of the start after the intermediate targets.

### Gyroscope stabilization

After each reset, rest the device on a stationary surface for about 5 seconds. Wait for `GYRO=READY` in the USB log. Movement restarts the 100-sample bias estimate. A steady rotation can be mistaken for bias. During startup the calibrated magnetic compass can still supply headings.

The MPU6050 runs at [±500 °/s, 65.5 counts per °/s](https://esp32.iptek.web.id/files/MPU-6050-Register-Map-and-Descriptions.pdf#page=33). The firmware samples motion at about 50 Hz and estimates the direction of gravity from rotation and filtered acceleration. It learns the resting acceleration magnitude to accommodate mounting offsets. Magnetic corrections follow the shortest arc across north at about 10 Hz.

**GYRO** appears above ASC in the right column while the gyro carries the last valid magnetic reference through a short disturbance. The limit is 1.5 s. Excessive tilt, saturation, IMU loss or a timing gap can end prediction earlier. The UI hides an invalid heading immediately and defers the specific warning for 300 ms after the last good heading. These warnings do not start calibration.

| Compass message | Action |
| --- | --- |
| WAIT / COMPASS | Allow a fresh reading |
| TILT / LEVEL GPS | Bring the top edge back toward horizontal |
| MOTION / HOLD STILL | Pause until acceleration settles |
| TURN / SLOWER | Reduce angular speed |
| CHECK / SENSOR | Check MAGSTAT, power and I²C wiring |
| WEAK / MAG FIELD | Check orientation and nearby magnetic materials |
| CALIBRATE / MAG | No matching calibration. Follow [Calibration](#calibration) |

#### Live motion diagnostics

Open native USB CDC at 115200 baud. Each `IMU` line reports time in milliseconds, XYZ acceleration `A` in g, XYZ rates `W` in °/s before bias subtraction, raw magnetometer XYZ counts `M` and heading `H` in degrees. A missing reading appears as `nan`.

- `SRC` indicates FUSED, MAG, GYRO or NONE. `WHY` describes the current magnetic update. `EVT` captures the last motion exception since the previous report.
- `MAGSTAT` distinguishes OK, ABSENT, IO, NOT_READY and OVERFLOW. `QUIET` counts stable samples up to 100. `REST` reports the estimated resting magnitude in g. `FS_DPS=500` indicates that the gyro range register passed readback.
- With the battery installed and its supply disconnected, the enclosed unit reported `MAGCAL RESULT=OK N=300 RMS=0.0279`, then `CAL=ELLIPSOID` and `GYRO=READY`. RMS measures the normalized radial fit error. The saved magnetic calibration belongs to the individual device. Run calibration after final assembly.

### Compass and elevation

![Compass with a fixed forward pointer and rotating bezel](docs/screens/04_compass.png)

The fixed pointer faces the top of the case. Read the current heading at its tip. The bezel turns opposite to the device, with ticks every 5° and upright cardinal letters. Facing east places E at the top and N on the left. With zero declination the reference is magnetic north. The return screen keeps its numerical heading and waypoint arrow.

The compass uses the accelerometer for tilt compensation. The heading requires correct sensor axes, calibration and local declination. Ascent and descent appear in the right column; moving time remains in the shared header. Elevation plots barometric height in point order, with the current altitude above the profile. The firmware smooths readings over roughly seven seconds and accumulates ascent and descent in increments of at least 3 m.

### Trail map

[Map zoom examples](docs/Zoom.png)

North is up. **AUTO** fits the route and current position. Fixed widths of 50 m, 200 m, 500 m and 1 km center the view on the current fix. The scale bar has its own distance label. The zoom setting persists across screen changes until reset.

- A square marks the start and a flag marks the end. A triangle shows position and compass heading. A circle with a center dot indicates position without a heading.
- During return, the solid line shows the remaining trail. The dashed section shows points already passed. HOME is the straight-line distance to the start.
- With NO FIX, the marker disappears. Hold ACTION to return to AUTO. Pauses and lost fixes create gaps. Navigation across gaps gives a direct bearing only. The display has no terrain, roads or obstacle data.

### GPS acquisition and satellite status

See the current GPS STATUS and GPS SEARCH examples above for the shared header, individual satellite bars and loss-of-fix states.

On a fresh start without a draft, GPS SEARCH waits for three consecutive accepted fixes. You can browse other pages or arm recording while waiting. The NEO-6M must send GPRMC and GPGGA at 9600 baud, 8N1. Enable GPGSA and GPGSV for the full diagnostic view.

- **NO NMEA** means the receiver has sent no recent valid GP sentences. **NO FIX** hides coordinates and guidance. The firmware rejects fewer than four satellites or HDOP above 3. A silent receiver triggers a timeout after 2.6 seconds.
- The shared header shows fix type, satellites used, and HDOP quality bars on every page. Four, three, two or one bars correspond to HDOP up to 1, 1.5, 2 or 3 respectively. With no valid geometry, the bars remain at their baseline. This measures satellite geometry, not RF signal strength, and cannot guarantee position accuracy.
- GPS STATUS shows used and visible satellites, fix type from GSA, GPS altitude from GGA and coordinates in decimal degrees. Without fresh GSA data it shows FIX without a dimension. The signal plot follows GSV order and scales C/N0 to 50 dB-Hz. A baseline tick indicates a missing or weak signal. NO GSV means there is no recent complete cycle.

## Storage and recovery

The v2 snapshot stores four additional UTC bytes per point. Older v1 tracks load with unknown timestamps. Older firmware cannot read v2 snapshots, so export before downgrading.

LittleFS holds one saved route and one draft, each limited to 4,096 points. FULL stops recording. The recorder writes a versioned snapshot with CRC32 at the first point, on pause and about every 60 seconds when data changes. Recovery opens the draft paused. Up to the last minute of movement can be lost. If FS ERR or FLASH ERROR appears, check storage before relying on a save.

## Calibration

1. Check the serial log. Expected addresses are MPU6050 at 0x68 or 0x69, HMC5883L at 0x1E, QMC5883P at 0x2C or a compatible QMC5883L at 0x0D, and BMP180 at 0x77. The firmware enables MPU6050 bypass. Check the actual chips and AUX connections if the magnetometer is missing. A QMC ID of 0xFF alone does not uniquely identify the chip.
2. In [config.h](src/config.h), map AXIS and MAG_AXIS to forward, left and up using signed X, Y and Z indices 1, 2 and 3. Set DECLINATION to the local value in degrees, east positive. The enclosed HW-290 uses MPU axes (+X, -Y, -Z) and QMC5883P axes (+Y, +X, -Z). The former 90 degree correction is included in the magnetic axis mapping. Do not add a second offset. ACC_MIN and ACC_MAX are the native MPU6050 endpoints of this unit in g. Measure both faces of each axis on a different unit or use -1 and +1 for uncalibrated axes. Set QNH in pascals using local sea-level pressure. Rebuild after changes.
3. Hold MODE during reset. Release it when CALIBRATE appears. Rotate the assembled unit slowly around all three axes for 30 seconds. Turn the unit end over end, then side over side, then diagonally. Include both faces and every edge. Watch the countdown and wait for CAL SAVED. Keep the device still afterward for gyro startup.
4. Check the four cardinal directions level and tilted about 30 degrees. Repeat after a reset and with the converter running. Compare voltage under load with a meter.

### 3D magnetometer calibration

![Calibration countdown](docs/screens/26_calibrate.png)

Move the assembled device around its own center, away from steel furniture, phones and magnets. A horizontal circle alone cannot constrain the three-dimensional model. A local USB terminal can also start the same timed procedure by sending `CAL MAG` followed by a newline while idle. The command is disabled during recording, return navigation and menus.

The [ellipsoid fit](src/ellipsoid.h) estimates a hard-iron offset and a symmetric 3 × 3 soft-iron correction using normalized least squares and a matrix square root. The correction runs in sensor coordinates before the mounting transform. The fit requires at least 100 valid samples, coverage in six directions, a positive definite shape, bounded axis ratios and normalized radial RMS below 0.10. A single residual above 0.38 rejects the fit.

- **CAL SAVED** means the device wrote the result to the NVS key `mag3d`. The previous `cal` key remains available for legacy data. Coefficients belong to the assembled device and are excluded from the downloadable firmware.
- **CAL FAILED** leaves the previous calibration active. For SPAN, RANK, CENTER or COVERAGE repeat with a wider range of orientations. For SHAPE, OUTLIER or NOISE move away from magnetic interference. For SAMPLES check the sensor. For STORAGE check NVS.
- The USB log reports `MAGCAL RESULT`, sample count and RMS. On the next boot verify `CAL=ELLIPSOID`. LEGACY means the earlier per-axis calibration is in use. NONE means there is no matching calibration.

## GPS diagnostics

The USB log reports uptime in seconds (UP), satellites in view (SKY), satellites used (USED), HDOP and GSA fix mode (MODE). A stale field reads -1. MODE=1 with USED=0 means the receiver has no position solution. Empty satellite signal fields in GSV are displayed at baseline. The host tests include an empty final field and truncated satellite records.

## Bench tests

| Test | Expected result |
| --- | --- |
| USB startup | TFT_INIT=1 (initialization attempted), FS=1, increasing NMEA count with the receiver connected. Zero MPU, MAG or BMP flags require investigation |
| Stationary test and 100 m walk | Minimal drift over two stationary minutes, then a growing track on the measured walk |
| Pause and move 30 m | No paused time or displacement added on resume |
| Save, reboot and return | Saved route available after reset. Discarding a later draft preserves it |
| Disconnect only GPS TX | NO FIX within 2.6 seconds plus a frame. Guidance resumes after valid input |
| Interrupt power after 70 seconds of walking | Draft reopens paused at the last successful checkpoint |
| Stairs and 20-second stops | Profile follows the height change. Verify both ascent and descent |
| Long route | Check button response and UART reception while writing flash. Test FULL with a small LIMIT on empty test storage |

### Tilt compensation

The six-position accelerometer calibration brought the resting reading from 1.19 g to about 1.00 g. The table shows mean headings over approximately eight seconds per position. Each change is relative to the preceding level reference, with the same reference for both battery-edge tilts.

| Raised edge | Measured angle | Level heading | Tilted heading | Change |
| --- | ---: | ---: | ---: | ---: |
| Antenna | +26.55° | 114.43° | 118.38° | +3.95° |
| Battery | -19.53° | 115.60° | 114.23° | -1.37° |
| Battery | -30.92° | 115.60° | 113.65° | -1.95° |
| Right (MD) | -34.78° | 114.72° | 113.52° | -1.20° |
| Left (ACT) | +32.64° | 115.59° | 120.85° | +5.25° |

Four of five trials met the 5° target. The mean absolute change was 2.74°. These trials measure sensitivity to tilt at one heading. In a separate indoor test, moving the case 20 to 30 cm along the same marked orientation changed the reading from 9.54° to 357.32°. It returned to 7.18° at the original location. Local magnetic interference is a possible cause. The firmware retains magnetic north (`DECLINATION=0`) with no extra correction from the indoor comparison.

The host test covers 3,528 synthetic orientations across a full turn with pitch and roll from -45° to +45°.

The [attitude calculation](src/attitude.h) uses forward toward the antenna, left toward ACT and up out of the screen. The serial IMU record includes calibrated acceleration A, raw magnetic samples M, corrected magnetic vector MC and angles in degrees. Positive PITCH raises the antenna, positive ROLL raises the ACT edge and YAW follows the displayed compass heading clockwise. Near vertical pitch the horizontal direction becomes undefined.

With the battery secured in its final position, repeat the magnetic calibration. Keep the antenna pointing along the same horizontal line. Record level yaw before each tilt and after returning to level. Raise one edge at a time by 30 degrees. Compare settled headings using the shortest angular difference across north. Target a change below 5 degrees and repeat on battery power away from magnetic interference.

```sh
g++ -std=c++11 -O1 tools/attitude_test.cpp -o attitude-test
./attitude-test
```

### Host ellipsoid verification

```sh
g++ -std=c++11 -O1 tools/ellipsoid_test.cpp -o ellipsoid-test
./ellipsoid-test
```

The test recovers known cross-axis distortions and offsets, then checks that outliers, planar samples and empty input leave the last accepted calibration unchanged.

### Host gyroscope verification

```sh
g++ -std=c++11 -O1 tools/gyro_test.cpp -o gyro-test
./gyro-test
```

Tests cover measured offsets in both orientations, 400 °/s turns, acceleration spikes, roll, north crossing, gyro timeout, tilt, saturation and magnetic fallback.

### Host magnetometer verification

```sh
g++ -std=c++11 -O1 tools/mag_test.cpp -o mag-test
./mag-test
```

The simulated register bus exercises device selection, failed writes, byte order, signed axes, incomplete reads, readiness and overflow handling.

### Host UI verification

Run the actual C++ renderer on a desktop with a C++11 compiler. Install Pillow to regenerate the two preview sheets.

```sh
g++ -std=c++11 -O1 tools/status_preview.cpp -o status-preview
./status-preview
python3 tools/status_gallery.py
```

The 12 simulated states test shared status pixels across the six main views, screen margins, SPI stripe conversion and reproducible redraws, in addition to the controls, storage and navigation host checks. These tests do not replace flashing and bench testing.

### Simulate GPS input

Run `python simulate.py` to validate the generated sentences without a board. This checks the test data only.

For a serial test, disconnect receiver TX. Connect a separate 3.3 V USB-UART adapter's TX to GPIO6 and its GND to system GND. Leave adapter power disconnected. Install pyserial and run `python simulate.py COM7` with the adapter port. Start recording at READY during the first ten seconds. The 250-second scenario moves 100 m north, waits 30 seconds and returns. Hold MODE at the prompt. Expect NO FIX from seconds 175 through 180, followed by recovery and ARRIVED near the start.

## Source layout

[Main firmware](src/main.cpp) · [Settings](src/config.h) · [Button state machine](src/controls.h) · [Screen selection](src/screens.h) · [Shared status UI](src/status_ui.h) · [Screen views](src/views.h) · [Monochrome drawing](src/mono.h) · [Trail projection](src/trail_map.h) · [NMEA parser](src/sky.h) · [Satellite display](src/sat_ui.h) · [Host UI test](tools/status_preview.cpp) · [Simulator](simulate.py)

