# Hardware Reference & Pin Configuration (v1, v2 & v3)

Documents the **v1.0 Verified** ESP32-C3 T-shirt build alongside the frozen **v2 (Everyday BLE)** and **v3 (Off-Grid Gateway-Assisted)** production pin allocations, power rails, and bench targets.

---

## 1. v1 Architecture — Verified Prototype (ESP32-C3)

Built and verified in a regular T-shirt during the 160-minute IEEE WiE Nari Kavach finale (Faculty of Technology, University of Delhi — Sep 2026). Matches `firmware/v1_esp32c3/v1_esp32c3.ino`.

- **Assembly:** ~65 x 40 x 18 mm perfboard stack carrying an ESP32-C3, custom variable-resistive stretch seam strip (~98 kΩ fixed pull-down), flat-mounted MPU6050 6-axis IMU, upward-facing u-blox NEO-6M ceramic patch GPS, and a TP4056 USB-C LiPo charger + 3.7 V LiPo feeding the 3.3 V regulator rail.
- **Power Path:** `USB-C -> TP4056 -> 3.7 V LiPo -> 3.3 V Regulator -> ESP32-C3 + MPU6050 + NEO-6M + Seam Divider` *(TP4056 charges the LiPo cell only; peripherals run strictly from the regulated 3.3 V rail).*

### v1 Pin Map (ESP32-C3)

| ESP32-C3 Pin | Firmware Symbol | Interface | Connected Peripheral | Electrical & Boot Notes |
| :--- | :--- | :--- | :--- | :--- |
| `GPIO 0` | `STRETCH_ADC_PIN` | `ADC1_CH0` | Resistive seam divider junction | 12-bit ADC (`0–4095`), ~98 kΩ pull-down to `GND`, 16x oversampled |
| `GPIO 1` | `GPS_RX_PIN` | `UART1_RX` | u-blox NEO-6M `TX` | 9600 baud 8N1, non-blocking `TinyGPS++` NMEA feed |
| `GPIO 3` | `GPS_TX_PIN` | `UART1_TX` | u-blox NEO-6M `RX` | 9600 baud 8N1 serial transmit |
| `GPIO 8` | `I2C_SCL_PIN` | `I2C_SCL` | MPU6050 `SCL` | External 4.7 kΩ pull-up to `3.3 V` (~2.77 kΩ parallel; boot strap HIGH) |
| `GPIO 9` | `I2C_SDA_PIN` | `I2C_SDA` | MPU6050 `SDA` | External 4.7 kΩ pull-up to `3.3 V` (boot strap HIGH for flash boot) |
| `3.3 V / GND` | — | Power / Ground | All modules & divider return | Regulated 3.3 V rail and common star ground |

### v1 Resistive Divider Bench Characterization

Sizing the fixed reference resistor (~98 kΩ measured bench value; nominal 82–100 kΩ) near the geometric mean (~92 kΩ) of 2-strip and 4-strip modular chains maintains consistent ADC delta across garment configurations.

| Modular Chain | Resting R *(Verified)* | Strained R *(Verified)* | Ideal Output @ 3.3 V (12-bit) | Ideal Delta |
| :--- | :--- | :--- | :--- | :--- |
| **2 strips in series** | ~65 kΩ | ~54 kΩ | 1.98 V (~2462) -> 2.13 V (~2640) | +178 counts |
| **4 strips in series** | ~130 kΩ | ~108 kΩ | 1.42 V (~1760) -> 1.57 V (~1948) | +188 counts |

*Note: Raw ESP32-C3 `analogRead()` counts are uncalibrated; dashboard voltage/resistance readouts are labeled as estimates until factory eFuse calibration (`analogReadMilliVolts()`) or ratiometric `nRF52833` SAADC sampling is used.*

---

## 2. v2 & v3 Component Stack (Design Spec)

Both `v2` and `v3` clip onto the same washable conductive snap-button garment strip and share a common `nRF52833` + `LSM6DSO` + `BQ25180` core.

| Subsystem | v2 — Everyday BLE Node | v3 — Off-Grid LoRa/GNSS Node | Engineering Justification |
| :--- | :--- | :--- | :--- |
| **MCU & BLE** | Raytac `MDBT50Q-512K` (`nRF52833`) | Raytac `MDBT50Q-512K` (`nRF52833`) | Pre-certified SMD module (FCC/CE/IC/TELEC/WPC), integrated antenna, 512 KB flash, 128 KB RAM, BLE 5.1 Coded PHY, native USB, 12-bit ratiometric SAADC, ~1.5–1.8 µA System ON sleep |
| **6-Axis IMU** | ST `LSM6DSO` (`0x6B`) | ST `LSM6DSO` (`0x6B`) | 2.5 x 3.0 x 0.83 mm; ~4 µA ULP accel standby, ~0.55 mA 6-axis HP mode, 9 KB FIFO, hardware wake / free-fall / 6D interrupts |
| **Charger** | TI `BQ25180` (`0x6A`) | TI `BQ25180` (`0x6A`) | 1 A linear charger with power-path, I2C telemetry, Ship Mode, and `TS/MR` JEITA NTC monitoring *(paired with cell PCM and thermal insulation)* |
| **Main Rail** | TI `TPS62840` (**2.8 V** buck, 60 nA Iq, 750 mA) | TI `TPS63900` (**3.3 V** buck-boost, 75 nA Iq, 400 mA) | **v2:** 2.8 V avoids buck dropout across 4.2–3.2 V LiPo discharge. **v3:** 3.3 V buck-boost holds rail cleanly under LoRa TX sag (~2.5x margin over ~145 mA peak simultaneous load) |
| **Load Switches** | — | 2x TI `TPS22916C` (4-pin WCSP) | Active-HIGH enable, slow slew-rate inrush limiting, 150 Ω QOD, 10 nA typical off-state leakage; independently gates `LC76G VCC` and `SX1262 VCC` |
| **GNSS** | — | Quectel `LC76G (PA)` | 10.1 x 9.7 x 2.4 mm; 5 constellations + SBAS; ~9.7 mA typical acq/track; `V_BCKP` stays live (~13 µA) after `$PAIR650,0*25` backup-mode entry |
| **Sub-GHz LoRa** | — | Pre-matched `SX1262` module (`Wio-SX1262` / `Ra-01SH`) | Semtech bare-IC typicals: ~118 mA TX (+22 dBm), ~4.6 mA RX, -137 dBm (SF12/125 kHz); RF-switch control wiring finalized per selected module |
| **Haptics** | 8 x 2 mm coin motor + SOT-23 N-MOSFET | 8 x 2 mm coin motor + SOT-23 N-MOSFET | Silent cancel-window feedback driven via MCU PWM + Schottky flyback diode |

### Mandatory Shared-Bus & Charger Wiring Rules (v2 & v3)
- **I2C Address Assignment (`P0.13 / P0.14`):** `BQ25180` has a fixed 7-bit I2C address of **`0x6A`**. Tie **`LSM6DSO SDO/SA0` HIGH (`VDDIO`)** so the IMU responds on **`0x6B`**, preventing bus contention.
- **Charger Thermal Sense (`BQ25180 TS/MR`):** Wire `TS/MR` to the LiPo pack's NTC thermistor network per TI's datasheet reference circuit; do not leave `TS/MR` floating or rely solely on cell-level PCM for thermal cutoffs.
- **GNSS Backup Sequencing (v3):** Issue Quectel's backup-mode command (`$PAIR650,0*25`) and drive `P0.06` (`UART TX`) LOW before disabling `TPS22916C` #1 (`LC76G VCC`) to prevent UART back-powering while `V_BCKP` remains continuously powered from `3.3 V`.

---

## 3. Unified Pin Allocation (`Raytac MDBT50Q-512K`, v2 & v3)

Preserves 100% pin compatibility across the shared v2/v3 core. Complies with Raytac low-frequency pin restrictions (`<= 10 kHz` only on `P0.02`, `P0.03`, `P0.09`, `P0.10`, `P0.19`, `P0.23`, `P0.25`, `P0.28–P0.31`, `P1.00–P1.09`) and assigns `SX1262 SCK` to Nordic's recommended 8 Mbps clock pin (`P0.27`, target SPI clock `4–8 MHz`).

| MDBT50Q-512K Pin | Pin Class | v2 — Everyday BLE Node (`2.8 V`) | v3 — Off-Grid Node (`3.3 V`) | Electrical & Routing Notes |
| :--- | :--- | :--- | :--- | :--- |
| `P0.00 / P0.01` | `XL1 / XL2` | 32.768 kHz LF crystal | 32.768 kHz LF crystal | Recommended for low-power LFXO BLE/RTC timing *(internal LFRC optional)* |
| `P0.02 / P0.03` | `AIN0 / AIN1` (LF) | Seam Ch 1 & Ch 2 | Seam Ch 1 & Ch 2 | `98 kΩ` pull-down + `1 nF` shunt cap (`tau ~ 39–56 µs`) + ESD diode |
| `P0.28 / P0.29` | `AIN4 / AIN5` (LF) | Optional Ch 3 / Switched `VBAT` | Optional Ch 3 / Switched `VBAT` | Tie unused `P0.28` via 10 kΩ to GND; `VBAT` divider energized only during 1 ms poll |
| `P0.19` | LF (`<= 10 kHz`) | Switched excitation (`V_EXC`) | Switched excitation (`V_EXC`) | Pulses HIGH for `1 ms` @ `10 Hz` (escalates to `50 Hz` on wake) |
| `P0.06 / P0.08` | `UARTE0` (HF) | Unassigned | `LC76G (PA)` UART (`TX` / `RX`) | `P0.06 -> RXD`, `P0.08 <- TXD` (115200 baud); `P0.06` LOW when `VCC` gated off |
| `P0.09 / P0.10` | `NFC1 / NFC2` (LF) | Optional NFC-A pairing | NFC-A transfer disarm / ID | PCB or flex NFC-A loop antenna |
| `P0.11 / P0.12` | `GPIOTE` (HF) | `LSM6DSO` `INT1` / `INT2` | `LSM6DSO` `INT1` / `INT2` | `INT1`: Wake / Free-Fall; `INT2`: Tilt / 6D orientation |
| `P0.13 / P0.14` | `TWIM0` (400 kHz) | `I2C SDA / SCL` (`4.7 kΩ`) | `I2C SDA / SCL` (`4.7 kΩ`) | Shared bus: `BQ25180` (`0x6A`) + `LSM6DSO` (`0x6B`, `SDO/SA0 -> VDDIO`) |
| `P0.15` | `GPIOTE` (HF) | `BQ25180` `INT` | `BQ25180` `INT` | Active-low open-drain charger & JEITA fault IRQ |
| `P0.16` | `PWM0` (HF) | Haptic motor PWM | Haptic motor PWM | Drives SOT-23 N-MOSFET gate + 100 kΩ pull-down + flyback diode |
| `P0.17` | `GPIOTE` (HF) | Discreet tactile button | Discreet tactile button | Active-low 5 s cancel input (plus multi-step disarm cadence on v3) |
| `P0.18` | `nRESET` | Hardware reset | Hardware reset | Active-low system reset |
| `P0.27 / P0.20 / P0.21 / P0.22` | `SPIM1` (HF, 4–8 MHz) | Unassigned | `SX1262` SPI (`SCK/MOSI/MISO/NSS`) | `P0.27` dedicated 8 Mbps SPI clock pin |
| `P0.24 / P0.26` | `GPIOTE` (HF) | Unassigned | `SX1262` `DIO1` IRQ / `BUSY` | `BUSY` polled before every SPI transaction |
| `P1.01 / P1.02` | LF (`<= 10 kHz`) | Unassigned | `TPS22916C` #1 & #2 (`ON`, Active-HIGH) | `P1.01 -> LC76G VCC`, `P1.02 -> SX1262 VCC` |
| `P1.03 / P1.04` | LF (`<= 10 kHz`) | Unassigned | `SX1262 NRESET` / `LC76G RESET_N` | Active-low module resets *(finalize any extra LoRa RF-switch pin per module)* |
| `SWDIO / SWDCLK / USB` | Debug & USB | 4-pin SWD + USB-C | 4-pin SWD + USB-C | `VBUS` feeds `BQ25180 IN` & native USB (`CC1/CC2` 5.1 kΩ pull-downs) |

### Power Distribution Summary
- **v2:** `USB-C -> TI BQ25180 (TS/MR NTC + Power-Path) -> 3.7 V LiPo -> TI TPS62840 (2.8 V Buck) -> MDBT50Q-512K + LSM6DSO + Switched Seam Divider (P0.19)`.
- **v3:** `USB-C -> TI BQ25180 (TS/MR NTC + Power-Path) -> 3.7 V LiPo -> TI TPS63900 (3.3 V Buck-Boost) -> Core (MDBT50Q-512K + LSM6DSO + LC76G V_BCKP) + TPS22916C #1 (LC76G VCC) + TPS22916C #2 (SX1262 VCC)`.

---

## 4. Design Targets & Validation Checklist

All figures below are **Design Targets** pending PCB bring-up, measurement, and supplier quotes.

| Parameter | v2 — Everyday BLE Node | v3 — Off-Grid LoRa/GNSS Node |
| :--- | :--- | :--- |
| **Target Envelope** | 2-layer PCB, ~26 x 20 x 6.5 mm, insulated TPU shell | 2/4-layer PCB, ~40 x 26 x 9.5 mm, isolated GNSS & LoRa antennas |
| **Battery & Complete Standby** | 180–220 mAh flat LiPo; ~10–20 µA target (active BLE link) | 400–500 mAh LiPo; ~25–35 µA target (incl. ~13 µA `LC76G V_BCKP`) |
| **Volume BOM Target (1k+ qty)** | ~$12 – $16 (₹1,000 – ₹1,350) | ~$25 – $32 (₹2,100 – ₹2,700) *(excl. regional RF certification)* |
| **Universal Garment Strip** | ~$0.75 – $1.20 (₹60 – ₹100) / garment | Identical universal snap-button strip |

### Pre-Freeze Bench Validation
1. **Textile Mechanics:** Pull force vs. resistance hysteresis, cycle repeatability, and wash-cycle baseline drift.
2. **Classifier Performance:** Daily-wear false-positive rate (walking, bags, crowds) vs. true-positive detection across States 1–3.
3. **Power & Link Profiling:** Complete-device standby current (including 10 Hz SAADC wake overhead), LoRa/GNSS TX peaks, end-to-end latency, and BLE disconnect recovery.
4. **v3 RF & GNSS Bring-Up:** `LC76G (PA)` cold vs. warm (`$PAIR650,0*25` + `V_BCKP`) Time-to-First-Fix and `SX1262` gateway packet delivery rate across urban NLOS and open LOS links.
