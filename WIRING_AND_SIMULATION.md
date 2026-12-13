# ASTROGUARD circuit and simulation notes

## Included in this starter diagram
- ESP32 DevKit
- MPU6050 accelerometer/gyroscope
- SSD1306 I2C OLED
- Buzzer

## Pin connections
| Component | Pin | ESP32 |
|---|---|---|
| MPU6050 | SDA | GPIO 21 |
| MPU6050 | SCL | GPIO 22 |
| MPU6050 | VCC | 3V3 |
| MPU6050 | GND | GND |
| OLED | SDA | GPIO 21 |
| OLED | SCL | GPIO 22 |
| OLED | VCC | 3V3 |
| OLED | GND | GND |
| Buzzer | Signal (+) | GPIO 25 |
| Buzzer | GND (-) | GND |

The OLED and MPU6050 share the same I2C bus. This is normal: both devices
connect to the same SDA and SCL lines, with a common ground.

## MAX30102 note
The supplied Arduino sketch also looks for a MAX30102 on the I2C bus.
This starter Wokwi diagram does not include a MAX30102 because availability
and part support can vary in Wokwi. Add it only if your Wokwi project has a
working MAX30102 part/custom chip. The physical prototype should be wired
according to the breakout board's voltage requirements.

## Important
This is a starter simulation diagram, not a verified copy of the exact
circuit in the team's existing Wokwi project. Check the diagram in Wokwi
and test each component before presenting simulation results.
