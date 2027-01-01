# BruceOLED

> ⚠️ **Legal Notice:** This firmware includes radio frequency tools (Wi-Fi, BLE, NRF24, IR). Use of these features is only permitted on networks and devices you own or have explicit authorization to test. Unauthorized use may violate local laws. The authors take no responsibility for misuse.

A fork of [BruceButBetter](https://github.com/Yoursel71/BruceButBetter) optimized for DIY ESP32-S3 builds with monochrome 128×64 OLED displays and a Flipper Zero–style UI.

Targets custom hardware based on ESP32-S3 N16R8 with SH1106/SSD1306 OLED, NRF24L01, IR, BLE and Wi-Fi modules.

---

## Features

- **Flipper Zero–style main menu** — vertical 3-row list with selection frame, 14px icons, scrollbar
- **SH1106 / SSD1306 128×64 OLED** support via LovyanGFX
- **6-button navigation** (UP / DOWN / LEFT / RIGHT / OK / BACK)
- **NRF24L01** — MouseJack, jammer, spectrum
- **IR** — send / receive, TV-B-Gone
- **BLE** — spam, scan
- **Wi-Fi** — attacks, evil portal, sniffer, web UI
- **MicroSD** card support
- **Si5351** signal generator (8kHz–160MHz)
- **Battery ADC** — percentage readout via voltage divider on GPIO 1
- CC1101, RFID and second NRF24 removed from menu (not populated on this board)

---

## Schematic

[![BruceOLED Schematic](bruceoled.png)](https://app.cirkitdesigner.com/project/689ed1e8-3816-4ca2-afb0-444d9443286c)

> Full interactive schematic: [cirkitdesigner.com](https://app.cirkitdesigner.com/project/689ed1e8-3816-4ca2-afb0-444d9443286c)

---

## Target Hardware

| Component | Details |
|---|---|
| MCU | ESP32-S3 N16R8 (16MB Flash, 8MB PSRAM) |
| Display | OLED 1.3" SH1106 / SSD1106G 128×64 I²C |
| RF | NRF24L01 |
| IR RX | VS1838B → GPIO 21 |
| IR TX | IR LED + 2N2222 → GPIO 2 |
| MicroSD | SPI |
| Buzzer | Passive → GPIO 47 |
| Buttons | 6× active-LOW |

### Pin Map

| Signal | GPIO |
|---|---|
| SDA (OLED, Si5351) | 8 |
| SCL (OLED, Si5351) | 9 |
| SPI MOSI | 12 |
| SPI SCK | 11 |
| SPI MISO | 14 |
| NRF24 CE | 17 |
| NRF24 CSN | 10 |
| NRF24 IRQ | 13 |
| SD CS | 38 |
| SD MOSI | 39 |
| SD SCK | 40 |
| SD MISO | 41 |
| IR RX (VS1838B) | 21 |
| IR TX | 2 |
| Buzzer | 47 |
| Battery ADC | 1 |
| UP | 4 |
| DOWN | 5 |
| LEFT | 6 |
| RIGHT | 7 |
| OK / SELECT | 15 |
| BACK / ESC | 16 |

---

## Build

```bash
# Install PlatformIO, then:
pio run -e esp32-s3-devkitc-1-psram

# Flash
esptool.py --chip esp32s3 --port /dev/ttyACM0 --baud 921600 \
  write_flash 0x0 Bruce-esp32-s3-devkitc-1-psram.bin
```

---

## Battery ADC

Connect a **10kΩ / 10kΩ voltage divider** between battery + and GND, with the midpoint on GPIO 1 and a 100nF capacitor to GND for stability. The firmware reads 8 averaged samples and maps the result to 0–100% for Li-ion (3.0V–4.2V).

---

## License

AGPL-3.0 — inherited from the upstream Bruce project. All forks must remain open source under the same license.

---

## Credits

- [Bruce](https://github.com/pr3y/Bruce) — original firmware, core architecture and all modules
- [BruceButBetter](https://github.com/Yoursel71/BruceButBetter) — the direct upstream this fork is based on
- [Flipper Zero ESP32 Port](https://github.com/Sor3nt/Flipper-Zero-ESP32-Port) — Flipper Zero–style main menu inspiration and UI layout reference
