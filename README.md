# Abhay-Vastra

Covert e-textile distress-sensing wearable pairing a washable, snap-detachable variable-resistive seam sensor with 6-axis inertial sensing. The v1.0 ESP32-C3 node was built, integrated into a standard T-shirt, and demonstrated live at **IEEE WiE Nari Kavach** (Yantrika 1.0, Faculty of Technology, University of Delhi — 1st Place, Sep 2026).

By embedding strain sensing directly into high-tension garment seams and decoupling the washable textile strip from the snap-on compute pod, the system avoids visible panic-button form factors that fail during physical restraint.

## Hardware Tiers

| Tier | Status | Core Silicon | Scope |
| :--- | :--- | :--- | :--- |
| **`v1`** | Verified (T-shirt) | ESP32-C3 + MPU6050 + NEO-6M | Benchtop/garment validation and Web Bluetooth telemetry |
| **`v2`** | Design Spec | `nRF52833` (`MDBT50Q-512K`) + `LSM6DSO` | Slim everyday BLE-only pod paired with a smartphone |
| **`v3`** | Design Spec | `v2` core + `LC76G (PA)` GNSS + `SX1262` LoRa | Off-grid, gateway-assisted pod sharing the same garment snaps |

## Repository Structure

```text
abhay-vastra/
├── firmware/
│   ├── README.md
│   └── v1_esp32c3/v1_esp32c3.ino   # Verified v1.0 ESP32-C3 BLE telemetry firmware
├── dashboard/
│   ├── README.md
│   └── v1_web_ble/index.html       # Single-file Web Bluetooth monitor (local alerts + Leaflet)
└── docs/
    ├── README.md                   # Revision matrix and status definitions
    ├── architecture.md             # v1/v2/v3 signal chain, state machine, flows & LoRa payload
    └── hardware.md                 # Verified v1 bench data, v2/v3 component stack & pin maps
```

## v1.0 Verified Prototype

The v1.0 perfboard node (3.7 V LiPo + TP4056 + regulated 3.3 V rail) streams 16x-oversampled 12-bit seam ADC readings, 6-axis MPU6050 kinematics, and non-blocking NEO-6M GNSS telemetry over BLE GATT (`ESP32C3_Garment_Node`, 5 Hz, `MTU = 128`).

- **Firmware:** `firmware/v1_esp32c3/v1_esp32c3.ino` — pin map and 10-field CSV packet format in [`firmware/README.md`](firmware/README.md).
- **Dashboard:** Open `dashboard/v1_web_ble/index.html` in Chrome or Edge and connect to `ESP32C3_Garment_Node` over Web Bluetooth to monitor filtered ADC, estimated seam resistance, raw pull drop rate (`-dR/dt`), 6-axis motion, and live GNSS fixes. Details in [`dashboard/README.md`](dashboard/README.md).

### Bench Divider Characterization (~98 kΩ Fixed Pull-Down)

Each seam channel is measured against an independent fixed pull-down resistor rather than a hardware differential bridge so symmetric multi-seam pulls do not cancel out.

| Configuration | Resting R *(Verified)* | Strained R *(Verified)* | Ideal Output @ 3.3 V (12-bit) | Ideal Delta |
| :--- | :--- | :--- | :--- | :--- |
| 2 strips in series | ~65 kΩ | ~54 kΩ | 1.98 V (~2462) -> 2.13 V (~2640) | +178 counts |
| 4 strips in series | ~130 kΩ | ~108 kΩ | 1.42 V (~1760) -> 1.57 V (~1948) | +188 counts |

## v2 & v3 Engineering Direction

Complete electrical specs, operational flows, and frozen pin maps are documented in [`docs/architecture.md`](docs/architecture.md) and [`docs/hardware.md`](docs/hardware.md):

- **Shared Core (`v2` & `v3`):** Pre-certified `Raytac MDBT50Q-512K` (`nRF52833`), `ST LSM6DSO` (`0x6B`, `SDO/SA0 -> VDDIO`), `TI BQ25180` (`0x6A`, `TS/MR` NTC), and switched `1 nF / 1 ms / 10 Hz` excitation (`tau ~ 39–56 µs`, `> 17 tau` settling, escalating to `50 Hz` on wake).
- **Power & Off-Grid Expansion:** `v2` runs at `2.8 V` via `TI TPS62840`; `v3` adds a `3.3 V` `TI TPS63900` buck-boost, dual `TI TPS22916C` load switches, `Quectel LC76G (PA)` GNSS (`V_BCKP` retained), and a pre-matched `Semtech SX1262` LoRa module carrying a 10-byte normalized global payload.
- **On-Device Detection:** Moving-baseline drift rejection, 3D gravity-vector subtraction, covert double-tug detection, open-circuit tamper detection with authenticated disarm/transfer modes, and a 5-second staged pre-alert window.

*All `v2`/`v3` standby-current, RF range, latency, and volume BOM figures in `docs/` are Design Targets. Abhay-Vastra is an assistive distress-detection system and does not guarantee assault prevention, uninterrupted wireless delivery, or rescue.*
