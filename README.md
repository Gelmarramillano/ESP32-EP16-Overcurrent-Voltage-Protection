# ESP32-EP16-Overcurrent-Voltage-Protection
ESP32-S3 overcurrent and voltage protection prototype with real-time RMS current and AC voltage monitoring, independent relay control, adjustable Blynk thresholds, OLED display, alarms, and manual reset. Episode 16 – Gelmar Tech Lab.
# ESP32 Overcurrent and Voltage Protection

## ESP32 Master Course – Episode 16
### Gelmar Tech Lab

An ESP32-S3 educational prototype for real-time
current and AC voltage monitoring with Blynk IoT.

## Project Features

- Independent outlet and lighting current monitoring
- Overcurrent detection
- Undervoltage and overvoltage detection
- Adjustable current and voltage thresholds via Blynk
- Real-time RMS current and voltage readings
- Independent relay outputs
- SSD1309 OLED display
- Blinking fault warnings
- Latched trip function
- Physical and remote reset
- Remote buzzer enable and disable
- Wi-Fi connectivity and NTP synchronization

## Hardware Components

- ESP32-S3 DevKit
- 2 x SCT-013-000 current sensors
- ZMPT101B AC voltage sensor
- SSD1309 SPI OLED display
- 2 x 5V relays
- Buzzer
- Reset push button
- Custom PCB

## Blynk Virtual Pins

| Pin | Function |
|---|---|
| V0 | Reset button |
| V1 | Outlet current limit |
| V2 | Lighting current limit |
| V3 | Outlet relay indicator |
| V4 | Lighting relay indicator |
| V5 | Alarm indicator |
| V6 | Live outlet current |
| V7 | Live lighting current |
| V10 | Live AC voltage |
| V12 | Undervoltage limit |
| V13 | Overvoltage limit |
| V14 | Buzzer enable/disable |

## Required Arduino Libraries

- Blynk
- U8g2
- ESP32 Arduino Board Package

## Project Files

This repository includes:

- Complete Arduino source code (.ino)
- KiCad schematic diagram (PDF)
- QElectroTech power wiring diagram (PDF)

## Configuration

Replace the placeholder Blynk credentials,
Wi-Fi name, and Wi-Fi password with your own
credentials before uploading the sketch.

## Safety Disclaimer

This prototype is intended for educational
purposes only and must not replace certified
electrical protection devices.

Always follow proper electrical safety procedures,
use appropriately rated components, and comply
with applicable local electrical codes and
safety standards.

Safety must always be our top priority.

## Author

Gelmar Ramillano
Gelmar Tech Lab

## YouTube Channel

https://www.youtube.com/@gelmartechlab

Keep learning. Keep building. Stay safe.
