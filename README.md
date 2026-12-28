# esp32-gentoo-monitor

Live CPU, RAM, temperature, load average and uptime dashboard for a Gentoo Linux PC, displayed on a 0.96" SPI OLED using an ESP32-S3.

## Hardware
- ESP32-S3 DevKit (ESP32-S3-DEV-KIT-NXRX)
- Waveshare 0.96" 7-pin SPI OLED (128×64)
- 7 female-to-female jumper wires

## Wiring (4-wire SPI)
| OLED Pin | ESP32-S3 GPIO |
|----------|---------------|
| RES      | GPIO 8        |
| DC       | GPIO 9        |
| CS       | GPIO 10       |
| DIN      | GPIO 11       |
| CLK      | GPIO 12       |
| VCC      | 3V3           |
| GND      | GND           |

## Build & Flash
```bash
pio run -t upload --upload-port /dev/ttyACM0
