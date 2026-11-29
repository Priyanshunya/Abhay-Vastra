/*
 * Abhay-Vastra — v1.0 Benchtop Node Firmware (ESP32-C3)
 * Streams oversampled stretch-fabric ADC, 6-axis MPU6050 kinematics,
 * and non-blocking NEO-6M GNSS telemetry over BLE GATT at 5 Hz.
 */

#include <Wire.h>
#include <HardwareSerial.h>
#include <Adafruit_MPU6050.h>
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>
#include <BLE2902.h>
#include <TinyGPS++.h>

// ESP32-C3 v1.0 perfboard pinout
static constexpr uint8_t STRETCH_ADC_PIN = 0;  // 12-bit ADC1, ~98k pull-down to GND
static constexpr uint8_t GPS_RX_PIN      = 1;  // ESP32 UART1 RX <- NEO-6M TX
static constexpr uint8_t GPS_TX_PIN      = 3;  // ESP32 UART1 TX -> NEO-6M RX
static constexpr uint8_t I2C_SCL_PIN     = 8;  // External 4.7k pull-up to 3.3V
static constexpr uint8_t I2C_SDA_PIN     = 9;  // External 4.7k pull-up to 3.3V

static constexpr const char *DEVICE_NAME         = "ESP32C3_Garment_Node";
static constexpr const char *SERVICE_UUID        = "4fafc201-1fb5-459e-8fcc-c5c9c331914b";
static constexpr const char *CHARACTERISTIC_UUID = "beb5483e-36e1-4688-b7f5-ea07361b26a8";

static constexpr uint32_t GPS_BAUD         = 9600;
static constexpr uint32_t TX_INTERVAL_MS   = 200;   // 5 Hz BLE notification rate
static constexpr uint32_t GPS_MAX_AGE_MS   = 2000;
static constexpr uint8_t  ADC_OVERSAMPLE   = 16;

HardwareSerial gpsSerial(1);
Adafruit_MPU6050 mpu;
TinyGPSPlus gps;

BLECharacteristic *pCharacteristic = nullptr;
bool deviceConnected = false;
bool mpuReady = false;
unsigned long lastTransmission = 0;

class NodeServerCallbacks : public BLEServerCallbacks {
  void onConnect(BLEServer *pServer) override {
    deviceConnected = true;
  }

  void onDisconnect(BLEServer *pServer) override {
    deviceConnected = false;
    pServer->startAdvertising();
  }
};

static int readAveragedADC(uint8_t pin, uint8_t samples) {
  uint32_t sum = 0;
  for (uint8_t i = 0; i < samples; ++i) {
    sum += analogRead(pin);
  }
  return static_cast<int>(sum / samples);
}

void setup() {
  Serial.begin(115200);

  Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
  delay(100);
  mpuReady = mpu.begin();
  if (!mpuReady) {
    Serial.println("MPU6050 not detected on I2C bus."); // Warning as I was getting many MPU related errors.
  }

  gpsSerial.begin(GPS_BAUD, SERIAL_8N1, GPS_RX_PIN, GPS_TX_PIN);

  analogReadResolution(12);
  pinMode(STRETCH_ADC_PIN, INPUT);

  BLEDevice::init(DEVICE_NAME);
  BLEDevice::setMTU(128);

  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new NodeServerCallbacks());

  BLEService *pService = pServer->createService(SERVICE_UUID);
  pCharacteristic = pService->createCharacteristic(
    CHARACTERISTIC_UUID,
    BLECharacteristic::PROPERTY_READ |
    BLECharacteristic::PROPERTY_NOTIFY
  );
  pCharacteristic->addDescriptor(new BLE2902());

  pService->start();

  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID(SERVICE_UUID);
  pAdvertising->setScanResponse(true);
  pAdvertising->start();
}

void loop() {
  // Continuously drain incoming NMEA bytes without blocking sensor sampling
  while (gpsSerial.available() > 0) {
    gps.encode(gpsSerial.read());
  }

  const unsigned long now = millis();
  if (now - lastTransmission >= TX_INTERVAL_MS) {
    lastTransmission = now;

    const int adc = readAveragedADC(STRETCH_ADC_PIN, ADC_OVERSAMPLE);

    float ax = 0.0f, ay = 0.0f, az = 0.0f;
    float gx = 0.0f, gy = 0.0f, gz = 0.0f;
    if (mpuReady) {
      sensors_event_t accel, gyro, temp;
      mpu.getEvent(&accel, &gyro, &temp);
      ax = accel.acceleration.x;
      ay = accel.acceleration.y;
      az = accel.acceleration.z;
      gx = gyro.gyro.x;
      gy = gyro.gyro.y;
      gz = gyro.gyro.z;
    }

    double lat = 0.0;
    double lng = 0.0;
    uint32_t sats = gps.satellites.isValid() ? gps.satellites.value() : 0;
    if (gps.location.isValid() && gps.location.age() < GPS_MAX_AGE_MS) {
      lat = gps.location.lat();
      lng = gps.location.lng();
    }

    // Format: adc,ax,ay,az,gx,gy,gz,lat,lng,sats
    char payload[96];
    snprintf(
      payload,
      sizeof(payload),
      "%d,%.1f,%.1f,%.1f,%.2f,%.2f,%.2f,%.6f,%.6f,%lu",
      adc, ax, ay, az, gx, gy, gz, lat, lng, static_cast<unsigned long>(sats)
    );

    if (deviceConnected) {
      pCharacteristic->setValue(payload);
      pCharacteristic->notify();
    }
  }
}
