# ASTROGUARD project files

This repository package contains:
- `README.md`: project overview
- `Code/ASTROGUARD.ino`: ESP32 starter firmware
- `Circuit/diagram.json`: starter Wokwi diagram for ESP32, MPU6050, OLED and buzzer
- `Circuit/libraries.txt`: Arduino library list
- `Documentation/WIRING_AND_SIMULATION.md`: wiring reference and simulation limitations

The firmware displays a pulse-rate estimate when the MAX30102 signal is suitable
and reads movement data from the MPU6050. It does not calculate validated SpO2.
This is an educational prototype, not a certified medical device or a
spaceflight-validated system.
