# System Architecture (v1, v2 & v3)

Abhay-Vastra evolves across three hardware tiers sharing the same core premise: a washable, snap-detachable variable-resistive seam sensor cross-checked against inertial motion.

- **v1 (Verified):** Physically built on an ESP32-C3, integrated into a standard T-shirt, and tested live over Web Bluetooth.
- **v2 (Design Spec):** Slim everyday BLE-only pod (`nRF52833` + `LSM6DSO` + seam sensor) relying on a paired smartphone.
- **v3 (Design Spec):** Off-grid gateway-assisted pod adding load-switched multi-constellation GNSS and regional sub-GHz LoRa on top of the v2 core.

---

## 1. v1 Architecture — Verified Benchtop & T-Shirt Prototype

**Status:** Built and verified (`firmware/v1_esp32c3/` + `dashboard/v1_web_ble/`).

### System Flow
1. **Acquisition (ESP32-C3 @ 5 Hz):**
   - **Seam Strain (`GPIO 0`):** 12-bit `ADC1` reading across a fixed ~98 kΩ pull-down divider, 16x oversampled per frame.
   - **6-Axis IMU (`GPIO 8/9`, I2C):** `MPU6050` sampled for 3-axis linear acceleration (`m/s^2`) and 3-axis angular velocity (`rad/s`).
   - **GNSS (`GPIO 1/3`, UART1):** `u-blox NEO-6M` drained non-blockingly in `loop()` via `TinyGPS++`; coordinates transmit only when valid and `< 2 s` old (otherwise `0.000000,0.000000`).
2. **BLE Transport:** Serializes into a static 96-byte buffer (`snprintf`) and notifies over BLE GATT (`MTU = 128`, 5 Hz) as a 10-field UTF-8 CSV frame:
   `<adc>,<ax>,<ay>,<az>,<gx>,<gy>,<gz>,<lat>,<lng>,<sats>`
3. **Browser Telemetry Console (`v1_web_ble`):**
   - Applies an 8-sample moving average for the live strain plot and computes uncalibrated voltage/resistance estimates against configurable `R_f` (`98.0 kΩ`).
   - Computes raw pull drop rate (`-dR/dt`) directly from consecutive samples with a `1.5 s` gap reset.
   - Evaluates local bench thresholds (open-circuit continuity, resistance floor, pull drop rate, and scalar acceleration magnitude deviation `|norm(a) - 9.81|`) with latched hysteresis and plots live fixes on Leaflet.

### Known v1 Limitations (Motivating v2 & v3)
- Continuous divider current draw and uncalibrated ESP32-C3 raw ADC nonlinearity.
- Bulk (~65 x 40 x 18 mm perfboard) and high active power from always-on ESP32-C3, MPU6050, and NEO-6M.
- Threshold evaluation runs in the browser rather than on-device; no low-power sleep or off-grid radio link.

---

## 2. Shared Sensing & Classifier Foundation (v2 & v3 Design Spec)

Both `v2` and `v3` pods clip onto the exact same washable seam strip via stainless-steel or nickel conductive sew-on snap buttons, allowing one pod to move across daily garments and unclip before laundry.

### Analog Front-End & Signal Conditioning
- **Fixed-Reference Per-Strip Sensing:** Each resistive seam channel terminates into its own fixed ~98 kΩ pull-down resistor rather than a hardware differential bridge. Symmetric pulls across both shoulders rise together instead of canceling out, while firmware rejects slow environmental drift.
- **Dual-Timescale Drift Separation:** A slow exponential moving baseline (`tau = 30–120 s`) absorbs sweat, humidity, and creep; fast downward resistance transients (`< 400 ms`) pass directly to the classifier.
- **Switched Excitation (`1 nF / 1 ms / 10 Hz`):** Each ADC channel uses a `1 nF` shunt capacitor across the `98 kΩ` pull-down (~2.8–4.1 kHz RF/ESD decoupling and SAADC charge reservoir).
  - Worst-case RC time constant `tau = C * (R_s || R_f)` is `39.1 µs` (2-strip, ~65 kΩ) to `55.9 µs` (4-strip, ~130 kΩ).
  - Full 12-bit settling (`~9 tau`) completes in `< 0.50 ms`. Pulsing excitation HIGH for `1 ms` every `100 ms` (`10 Hz`, 1% duty cycle) gives `> 17 tau` settling margin at `~0.35–0.41 µA` average divider current across two worst-case 2-strip channels (at 2.8 V / 3.3 V; excludes MCU/SAADC wake overhead, to be profiled on hardware).
  - Active verification escalates to `50 Hz`, with 50/60 Hz mains rejection handled digitally in firmware.
- **Ratiometric ADC & 3D Gravity Subtraction:** The `nRF52833` 12-bit SAADC references the excitation rail ratiometrically. IMU sensor fusion estimates the 3D gravity vector and subtracts it vectorially (`a_linear = a_measured - g_hat`) prior to impact classification.

### Mode Security & Four-State Classifier (Armed, 1.5 s Window)
- **Armed / Disarmed / Transfer Modes:** Prevents laundry removal from firing tamper alerts without allowing trivial long-press disarming by an attacker. `v2` requires authenticated companion-app disarm; `v3` requires a paired NFC-A tap or discreet multi-step button cadence (confirmed by double haptic buzz).
- **State 0 — Normal Wear & Drift:** Slow resistance shifts or routine movement without correlated impact; absorbed into baseline.
- **State 1 — Covert Intentional Trigger (Coercion):** Two deliberate hem/cuff tug pulses within `1.5–2.5 s` (no violent impact needed) -> immediate confirmed alert (Design Target: `< 2 s`), zero haptic delay.
- **State 2 — Violent Grab, Struggle, or Elderly Fall:** Rapid strain drop + high linear shock within `1.5 s` (or free-fall + impact + sustained horizontal orientation) -> immediate provisional pre-alert to the **phone/backend staging buffer only** with a `5 s` haptic cancel window. External contacts are paged only if uncancelled at `5 s`, or immediately if BLE drops or State 3 fires.
- **State 3 — Open-Circuit Seam Tamper:** Armed continuity loss (`ADC -> 0`) + IMU jolt -> bypasses the cancel window for immediate maximum-priority dispatch.

---

## 3. v2 Architecture — Everyday BLE Node (Design Spec)

**Scope:** Slim daily-wear pod for smartphone-paired urban users. Carries **only** resistive seam sensing, 6-axis IMU (`LSM6DSO`), `nRF52833` BLE 5.1, power management (`BQ25180` + `TPS62840` at 2.8 V), and a coin haptic motor—zero GNSS or LoRa bulk.

### Operational Flow
1. **Standby:** `nRF52833` sleeps in System ON (`~1.5–1.8 µA` MCU floor) while `LSM6DSO` monitors motion (`~4 µA`) over a low-duty BLE connection.
2. **Hybrid Wake:** High-g impacts wake the MCU asynchronously via `LSM6DSO INT1`; an RTC timer pulses `P0.19` for `1 ms` at `10 Hz` to catch covert double-tugs and quiet seam tears.
3. **Verify (1.5 s @ 50 Hz):** Sample stretch channels ratiometrically and drain buffered 6-axis motion frames from the `LSM6DSO` 9 KB FIFO to classify States 0–3.
4. **BLE Dispatch & Phone-Snatch Handling:** Push encrypted alerts over BLE (falling back to BLE 5.1 Coded PHY where supported). The companion app immediately pins and transmits the **last confirmed wearer location and timestamp** (warm phone A-GPS/Wi-Fi). If the phone is snatched and BLE drops during a State 2 pre-alert, the backend escalates immediately using the pinned pre-snatch location.

---

## 4. v3 Architecture — Off-Grid Gateway-Assisted Node (Design Spec)

**Scope:** Upgraded snap-on pod for phone-free, campus, school, elderly, and low-coverage deployments. Extends the `v2` core with a `3.3 V` buck-boost (`TPS63900`), dual `TPS22916` load switches, `Quectel LC76G (PA)` GNSS, and a pre-matched `Semtech SX1262` sub-GHz LoRa module.

### Operational Flow
1. **Standby:** Same MCU/IMU sleep and `10 Hz` switched seam polling. Load switches cut `VCC` completely to `SX1262` (`0 µA`) and `LC76G (PA)` main rail while keeping `LC76G` `V_BCKP` alive (`~13 µA`) to retain `EASY` orbit data for fast warm/hot reacquisition. Optional periodic outdoor refresh caches coordinates in RAM every 10–15 minutes.
2. **Verify & Stage:** Identical 4-state classifier, authenticated disarming, and 5-second staging logic (with hardware free-fall and 6D orientation active for senior profiles).
3. **Immediate Off-Grid Burst (Design Target: `< 2 s`):** Without waiting for a cold satellite lock, the LoRa load switch powers `SX1262` and transmits an authenticated 10-byte application payload carrying cached coordinates.
4. **Parallel Indoor Fallback & Live GNSS:** In parallel, `nRF52833` emits short BLE proximity beacons for indoor receiver capture while the GNSS load switch energizes `LC76G (PA)` across 5 constellations.
5. **Gateway Backhaul:** Fixed campus/community gateways forward alerts over Ethernet/Wi-Fi/cellular backhaul and return a downlink ACK where regional airtime rules permit; follow-up frames update coordinates once GNSS locks.

**Why Gateway-Assisted Sub-GHz LoRa Over Cellular IoT:** Cellular IoT modules (LTE Cat-1 bis / LTE-M) require larger batteries for 1.5–2 A TX peaks, incur recurring SIM fees, and still fail in cellular dead zones. Gateway-assisted `SX1262` LoRa fits closed-zone deployments (3–5 fixed gateways; Design Target: `~0.5–1.5 km` urban NLOS / `3+ km` LOS) and is explicitly scoped as **gateway-assisted** rather than universally network-independent.

### v3 10-Byte Application Payload & Security
Global coordinates use normalized unsigned 24-bit integers (`lat in [-90, +90]`, `lng in [-180, +180]`, ~1.2 m latitude resolution, zero overflow worldwide):

- `L = round(((lat + 90) / 180) * 16777215)`
- `G = round(((lng + 180) / 360) * 16777215)`

| Byte Offset | Field | Type | Bit / Value Definition |
| :--- | :--- | :--- | :--- |
| `0` | Status & Flags | `uint8` | `[7:6]` Event (`00` Cancel/HB, `01` Covert Tug, `10` Struggle/Fall, `11` Tamper); `[5:4]` Fix (`00` None, `01` Cached, `10` Live, `11` Indoor BLE); `[3:0]` Provisional/Profile |
| `1–2` | Node ID | `uint16` | Backend-mapped device ID (decoupled from PII over the air) |
| `3–5` | Normalized Lat | `uint24` | Unsigned 24-bit normalized global latitude |
| `6–8` | Normalized Lng | `uint24` | Unsigned 24-bit normalized global longitude |
| `9` | Telemetry | `uint8` | `[7:4]` Battery (`0–15`); `[3:0]` Peak strain/impact severity |

- **Security:** Wrapped in **standard LoRaWAN security** (AES-128, 32-bit MIC, 16/32-bit monotonic frame counter) or **AES-CCM** with per-device keys, unique nonce, and monotonic replay counter for proprietary gateways.
- **Regional ISM Planning Guidance:** Requires region-specific RF matching, firmware channel plans, and local certification: **India `IN865`** (865–868 MHz, WPC G.S.R. 853(E): <= 500 mW ERP w/ APC, <= 2.5% duty cycle, WPC ETA), **Europe `EU868`** (ETSI EN 300 220, sub-band dependent), **`US915/AU915`** (FCC 15.247 / ACMA; 400 ms dwell for qualifying FHSS modes), and **`AS923`** (country-specific).
