# Firmware

Versioned embedded firmware for Abhay-Vastra.

- `v1_esp32c3/` — Verified v1.0 T-shirt validation firmware targeting the ESP32-C3. Acquires variable-resistive seam strain, 6-axis IMU kinematics, and non-blocking GNSS data over a 5 Hz BLE GATT stream.

## Pinout (`v1_esp32c3`)

| GPIO | Symbol | Interface | Connection & Notes |
| :--- | :--- | :--- | :--- |
| `0` | `STRETCH_ADC_PIN` | `ADC1_CH0` | Resistive seam divider junction (~98 kΩ fixed pull-down to GND) |
| `1` | `GPS_RX_PIN` | `UART1_RX` | u-blox NEO-6M `TX` (9600 baud, 8N1) |
| `3` | `GPS_TX_PIN` | `UART1_TX` | u-blox NEO-6M `RX` (9600 baud, 8N1) |
| `8` | `I2C_SCL_PIN` | `I2C_SCL` | MPU6050 `SCL` (external 4.7 kΩ pull-up; strapping pin HIGH) |
| `9` | `I2C_SDA_PIN` | `I2C_SDA` | MPU6050 `SDA` (external 4.7 kΩ pull-up; strapping pin HIGH) |

All peripherals operate on a shared 3.3 V rail and common ground.

## BLE GATT & Telemetry Schema

- **Advertised Name:** `ESP32C3_Garment_Node`
- **Service UUID:** `4fafc201-1fb5-459e-8fcc-c5c9c331914b`
- **Characteristic UUID:** `beb5483e-36e1-4688-b7f5-ea07361b26a8` (`READ | NOTIFY`, `BLE2902` CCCD)
- **MTU / Rate:** `128` bytes, `5 Hz` (`200 ms` interval)
- **UTF-8 CSV Frame:** `<adc>,<ax>,<ay>,<az>,<gx>,<gy>,<gz>,<lat>,<lng>,<sats>`

| Field | Format / Units | Notes |
| :--- | :--- | :--- |
| `adc` | `0–4095` | 16-sample averaged 12-bit reading; resistance derived client-side |
| `ax, ay, az` | `m/s^2` (1 dp) | 3-axis accelerometer |
| `gx, gy, gz` | `rad/s` (2 dp) | 3-axis gyroscope |
| `lat, lng` | Degrees (6 dp) | `0.000000,0.000000` when no valid fix newer than 2 s exists |
| `sats` | Integer | Active tracked satellites |

## Runtime Design & Dependencies

- **Non-blocking I/O:** NMEA bytes drain continuously in `loop()` so serial traffic never stalls ADC or IMU sampling.
- **Zero-heap serialization:** Frames format into a static 96-byte stack buffer via `snprintf` to prevent heap fragmentation.
- **Fault handling:** Missing MPU6050 on boot degrades gracefully to zeroed IMU axes; BLE disconnects automatically restart advertising.
- **Dependencies:** ESP32 Arduino Core, `Adafruit MPU6050` (`Adafruit Unified Sensor`), `TinyGPSPlus`.
