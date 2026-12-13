/*
  ASTROGUARD - ESP32 wearable monitoring prototype
  Sensors:
    - MAX30102 (using SparkFun MAX3010x library)
    - MPU6050 (using Adafruit MPU6050 library)
    - SSD1306 128x64 I2C OLED
    - Optional 3.3V-compatible active buzzer

  Default ESP32 wiring:
    OLED + MAX30102 + MPU6050:
      SDA -> GPIO 21
      SCL -> GPIO 22
      GND -> ESP32 GND
      VCC -> use the voltage supported by each breakout board
    Buzzer signal -> GPIO 25 (through a suitable driver if required)

  Required Arduino IDE libraries:
    1. SparkFun MAX3010x Sensor Library
    2. Adafruit MPU6050
    3. Adafruit Unified Sensor
    4. Adafruit SSD1306
    5. Adafruit GFX Library

  IMPORTANT:
    This educational prototype is not a medical device.
    This sketch displays pulse-beat estimates and raw optical readings.
    It does NOT calculate or validate SpO2. Do not use it for medical
    decisions or claim spaceflight readiness.
*/

#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_MPU6050.h>
#include <Adafruit_Sensor.h>
#include "MAX30105.h"
#include "heartRate.h"

#define SDA_PIN       21
#define SCL_PIN       22
#define BUZZER_PIN    25

#define SCREEN_WIDTH  128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
#define OLED_ADDRESS  0x3C

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);
Adafruit_MPU6050 mpu;
MAX30105 particleSensor;

bool oledReady = false;
bool mpuReady = false;
bool maxReady = false;

const byte RATE_SIZE = 4;
byte rates[RATE_SIZE];
byte rateSpot = 0;
byte rateCount = 0;
long lastBeat = 0;
float beatsPerMinute = 0;
int averageBPM = 0;

unsigned long lastDisplayUpdate = 0;
const unsigned long DISPLAY_INTERVAL_MS = 500;

void showMessage(const char* line1, const char* line2) {
  if (!oledReady) return;
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 8);
  display.println(line1);
  display.setCursor(0, 25);
  display.println(line2);
  display.display();
}

void setup() {
  Serial.begin(115200);
  delay(300);

  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  Wire.begin(SDA_PIN, SCL_PIN);

  oledReady = display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS);
  if (oledReady) {
    showMessage("ASTROGUARD", "Starting sensors...");
  } else {
    Serial.println("OLED not detected. Check address/wiring.");
  }

  mpuReady = mpu.begin(0x68, &Wire);
  if (mpuReady) {
    mpu.setAccelerometerRange(MPU6050_RANGE_4_G);
    mpu.setGyroRange(MPU6050_RANGE_500_DEG);
    mpu.setFilterBandwidth(MPU6050_BAND_21_HZ);
    Serial.println("MPU6050 detected.");
  } else {
    Serial.println("MPU6050 not detected. Check I2C wiring/address.");
  }

  // MAX30102 is supported by the SparkFun MAX3010x library.
  maxReady = particleSensor.begin(Wire, I2C_SPEED_FAST);
  if (maxReady) {
    // Configure the optical sensor for pulse-beat demonstration.
    byte ledBrightness = 60;
    byte sampleAverage = 4;
    byte ledMode = 2;       // Red + IR
    int sampleRate = 100;
    int pulseWidth = 411;
    int adcRange = 4096;

    particleSensor.setup(ledBrightness, sampleAverage, ledMode,
                         sampleRate, pulseWidth, adcRange);
    particleSensor.setPulseAmplitudeRed(0x1F);
    particleSensor.setPulseAmplitudeIR(0x1F);
    particleSensor.setPulseAmplitudeGreen(0);
    Serial.println("MAX30102 detected.");
  } else {
    Serial.println("MAX30102 not detected. Check I2C wiring/address.");
  }

  if (!oledReady) {
    Serial.println("ASTROGUARD started; OLED unavailable.");
  } else {
    showMessage("ASTROGUARD ready",
                (maxReady && mpuReady) ? "Sensors detected" : "Check Serial Monitor");
  }
}

void loop() {
  long irValue = 0;
  long redValue = 0;

  if (maxReady) {
    irValue = particleSensor.getIR();
    redValue = particleSensor.getRed();

    // A beat is only estimated when a finger/skin is suitably positioned
    // and the optical signal is stable. This is not a clinical measurement.
    if (checkForBeat(irValue)) {
      long now = millis();
      long delta = now - lastBeat;
      lastBeat = now;

      if (delta > 0) {
        beatsPerMinute = 60.0 / (delta / 1000.0);

        if (beatsPerMinute > 30 && beatsPerMinute < 220) {
          rates[rateSpot++] = (byte)beatsPerMinute;
          rateSpot %= RATE_SIZE;

          if (rateCount < RATE_SIZE) rateCount++;

          int total = 0;
          for (byte i = 0; i < rateCount; i++) {
            total += rates[i];
          }
          averageBPM = total / rateCount;
        }
      }
    }
  }

  float accelMagnitude = 0.0;
  float ax = 0.0, ay = 0.0, az = 0.0;

  if (mpuReady) {
    sensors_event_t accel, gyro, temp;
    mpu.getEvent(&accel, &gyro, &temp);

    ax = accel.acceleration.x;
    ay = accel.acceleration.y;
    az = accel.acceleration.z;

    accelMagnitude = sqrt(ax * ax + ay * ay + az * az);
  }

  if (millis() - lastDisplayUpdate >= DISPLAY_INTERVAL_MS) {
    lastDisplayUpdate = millis();

    Serial.print("IR: ");
    Serial.print(irValue);
    Serial.print(" | RED: ");
    Serial.print(redValue);
    Serial.print(" | Estimated BPM: ");
    Serial.print(averageBPM);
    Serial.print(" | Accel magnitude (m/s^2): ");
    Serial.println(accelMagnitude, 2);

    if (oledReady) {
      display.clearDisplay();
      display.setTextColor(SSD1306_WHITE);

      display.setTextSize(1);
      display.setCursor(0, 0);
      display.println("ASTROGUARD");

      display.setCursor(0, 13);
      display.print("Pulse estimate: ");
      if (averageBPM > 0) {
        display.print(averageBPM);
        display.println(" BPM");
      } else {
        display.println("--");
      }

      display.setCursor(0, 27);
      display.print("IR: ");
      display.println(irValue);

      display.setCursor(0, 39);
      display.print("Motion: ");
      if (mpuReady) {
        display.print(accelMagnitude, 1);
        display.println(" m/s2");
      } else {
        display.println("MPU unavailable");
      }

      display.setCursor(0, 53);
      if (!maxReady || !mpuReady) {
        display.println("Check sensor wiring");
      } else {
        display.println("Prototype data only");
      }

      display.display();
    }
  }

  delay(10);
}
