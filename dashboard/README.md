# Dashboard

Versioned browser telemetry interfaces for Abhay-Vastra.

- `v1_web_ble/` — Zero-build, single-file Web Bluetooth monitor (`index.html`) built for `firmware/v1_esp32c3/`.

## Telemetry Handling (`v1_web_ble`)

Parses the v1.0 10-field BLE CSV stream (`<adc>,<ax>,<ay>,<az>,<gx>,<gy>,<gz>,<lat>,<lng>,<sats>`) and automatically falls back to the legacy 6-field format (`<adc>,<ax>,<ay>,<az>,<lat>,<lng>`).

| Subsystem | Processing & Readouts |
| :--- | :--- |
| **Seam Sensor (`GPIO 0`)** | 8-sample moving average plotted on an auto-scaled 60-point chart; estimates node voltage and seam resistance from uncalibrated 12-bit ADC counts against configurable `R_f` (default `98.0 kΩ`). Pull drop rate (`-dR/dt`) is computed directly from consecutive raw samples with a `1.5 s` gap reset so brief pulls are not smeared by the display filter. |
| **Open-Circuit Continuity** | Arms automatically once valid seam continuity is observed (`adc > 100`) and flags `OPEN` at `adc <= 40`. |
| **Motion (`MPU6050`)** | Displays 3-axis acceleration (`m/s^2` and `G`), acceleration magnitude deviation (`abs(norm(a) - 9.81)`), and 3-axis angular velocity (`rad/s`) when 10-field frames are present. |
| **GNSS (`NEO-6M`)** | Range-checked latitude/longitude and tracked satellite count on Leaflet. Starts on a neutral world view with no hardcoded coordinates; retains the last received valid fix if satellite lock drops. |

## Alerting & Session Behavior

- **Local alerts only:** Threshold banners and log entries operate strictly inside the browser for bench testing; no external SOS messages are transmitted.
- **Latched hysteresis:** Seam (`open`, `resistance`, `rate`) and motion alerts edge-latch with internal recovery margins to prevent boundary chatter. Clearing the top banner leaves the active fault badge visible until readings return to normal.
- **Session-scoped limits:** Configurable thresholds (defaults: `60.0 kΩ` est. resistance, pull drop rate `off`, `98.0 kΩ` pull-down, `12.0 m/s^2` magnitude deviation) reset to source defaults on reload.
- **Link monitoring:** Tracks live packet rate (`Hz`), flags streams as `STALE` after `1.8 s` without packets, and resets active states cleanly on disconnect/reconnect.

## Runtime Notes

- Requires a Chromium browser (Chrome or Edge) with Web Bluetooth over `localhost` or `HTTPS`.
- Chart.js, Leaflet, and Font Awesome load via CDN; if opened offline, live BLE metrics, thresholds, and the activity log remain functional without the chart or map tiles.
