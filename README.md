# ESP32-EP16-Overcurrent-Voltage-Protection
ESP32-S3 overcurrent and voltage protection prototype with real-time RMS current and AC voltage monitoring, independent relay control, adjustable Blynk thresholds, OLED display, alarms, and manual reset. Episode 16 – Gelmar Tech Lab.
# ESP32 Overcurrent and Voltage Protection

## ESP32 Master Course – Episode 16
### Gelmar Tech Lab

An ESP32-S3 educational prototype for real-time
RMS current and AC voltage monitoring with Blynk IoT,
independent relay outputs, adjustable protection
thresholds, and remote control.

## YouTube Channel

[![YouTube](https://img.shields.io/badge/YouTube-Gelmar%20Tech%20Lab-red?logo=youtube)](https://www.youtube.com/@gelmartechlab)

Subscribe to Gelmar Tech Lab for more ESP32,
Arduino, electronics, and IoT projects.

https://www.youtube.com/@gelmartechlab

## Project Files

Click the links below to open the project files directly.

| Project File | View File |
|---|---|
| Arduino Source Code | [View Arduino Sketch](./ESP32_EP16_Overcurrent_Voltage_Protection.ino) |
| KiCad Schematic Diagram | [View Schematic PDF](./Over_Current_Protection_System.pdf) |
| QElectroTech Power Wiring Diagram | [View Power Wiring PDF](./Over%20Current%20Protection%20System.pdf) |

## Project Features

- Independent outlet and lighting current monitoring
- Overcurrent detection
- Undervoltage detection
- Overvoltage detection
- Adjustable current and voltage thresholds via Blynk
- Real-time RMS current and voltage readings
- Independent relay outputs
- SSD1309 OLED display
- Blinking OLED fault warnings
- Blynk alarm indicator
- Latched trip function
- Physical and remote reset
- Remote buzzer enable and disable
- Wi-Fi connectivity
- NTP date and time synchronization

## Hardware Components

- ESP32-S3 DevKit
- 2 × SCT-013-000 current sensors
- ZMPT101B AC voltage sensor
- SSD1309 SPI OLED display
- 2 × 5V relays
- Buzzer
- Alarm LED
- Reset push button
- Custom-designed PCB

## ESP32-S3 GPIO Connections

| GPIO | Function |
|---|---|
| GPIO 1 | Outlet current sensor |
| GPIO 2 | Lighting current sensor |
| GPIO 4 | AC voltage sensor |
| GPIO 5 | OLED RESET |
| GPIO 6 | OLED CS |
| GPIO 7 | OLED DC |
| GPIO 8 | Alarm LED |
| GPIO 9 | Physical reset button |
| GPIO 10 | Outlet relay |
| GPIO 11 | Lighting relay |
| GPIO 12 | Buzzer |
| GPIO 35 | OLED MOSI |
| GPIO 36 | OLED SCK |

## Blynk Virtual Pins

| Pin | Function |
|---|---|
| V0 | Remote reset button |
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

## System Operation

The ESP32-S3 continuously processes analog signals
from the current and voltage sensors to calculate
RMS current and voltage values.

The measured values are compared with the configured
limits from the Blynk mobile application.

| Condition | System Response |
|---|---|
| Normal condition | Continuous monitoring |
| Outlet overcurrent | Outlet relay activated |
| Lighting overcurrent | Lighting relay activated |
| Undervoltage | Both relays activated |
| Overvoltage | Both relays activated |

When an abnormal condition is detected:

- The corresponding relay output is activated.
- The OLED displays a blinking warning.
- The Blynk alarm indicator activates.
- The buzzer sounds if enabled.

The trip remains latched until a manual reset
is performed after the fault condition is cleared.

## Required Software and Libraries

- Arduino IDE
- ESP32 Arduino Board Package
- Blynk Library
- U8g2 Library
- Blynk IoT Mobile Application
- KiCad
- QElectroTech

## Configuration

Replace the following placeholders in the Arduino
sketch with your own credentials:

- BLYNK_TEMPLATE_ID
- BLYNK_TEMPLATE_NAME
- BLYNK_AUTH_TOKEN
- WIFI_SSID
- WIFI_PASS

Never publish your private Wi-Fi password
or Blynk authentication token.

## Video Demonstration

Episode 16 covers:

- Live current and voltage monitoring
- Outlet overcurrent test
- Lighting overcurrent test
- Independent relay operation
- Remote reset through Blynk
- Physical reset button
- Undervoltage test using V12
- Overvoltage test using V13
- Remote buzzer control
- KiCad schematic explanation
- Project summary and electrical safety

## Future Improvements

What feature should we add next?

- A — Energy consumption monitoring (kWh)
- B — Automatic fault event logging
- C — Mobile push notifications

Comment A, B, or C on the YouTube video.

## Safety Disclaimer

> [!WARNING]
> **FOR EDUCATIONAL PURPOSES ONLY**
>
> This prototype must not replace certified electrical
> protection devices, circuit breakers, or other
> required electrical safety equipment.
>
> AC mains voltage can cause serious injury or death.
>
> Always follow proper electrical safety procedures,
> use appropriately rated components, and comply
> with applicable local electrical codes and safety
> standards.
>
> This project has not been certified as electrical
> protection equipment.
>
> **Safety must always be our top priority.**

## Author

**Gelmar Ramillano**

Creator of Gelmar Tech Lab

## Support the Channel

If you find this project helpful:

- Star this GitHub repository.
- Like and share the YouTube video.
- Subscribe to Gelmar Tech Lab.
- Leave your questions and suggestions.

[Subscribe to Gelmar Tech Lab](https://www.youtube.com/@gelmartechlab)

---

**Keep Learning. Keep Building. Stay Safe.**

**GELMAR TECH LAB**

**ESP32 MASTER COURSE | EPISODE 16**

Copyright © 2026 Gelmar Ramillano

