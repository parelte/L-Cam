# L-CAM — ESP32-CAM Smart IoT Camera

![Platform](https://img.shields.io/badge/Platform-ESP32--CAM%20(AI%20Thinker)-blue)
![Display](https://img.shields.io/badge/Display-SSD1306%20128x64%20OLED-orange)
![Bot](https://img.shields.io/badge/Control-Telegram%20Bot-26A5E4)
![License](https://img.shields.io/badge/License-GPL--3.0-blue)

A smart IoT camera powered by **ESP32-CAM (AI Thinker)** combining an **SSD1306 OLED UI**, **FluxGarage RoboEyes** animated expressions, **Telegram Bot** remote control, **microSD** storage, physical controls, and **buzzer** audio feedback.

---

## Features

- **Dual Camera Modes**: Fast preview capture (`FRAMESIZE_QVGA`, quality `18`) and high-resolution photo capture (`FRAMESIZE_SXGA`, quality `6`) with Normal / Negative image effects.
- **OLED Smart UI**: Animated boot screen, dual-orbit loading animation, Wi-Fi search animation with signal indicator, startup cat GIF splash, and status display.
- **RoboEyes Expressions**: Powered by **FluxGarage RoboEyes** (`DEFAULT` / `HAPPY` moods, auto-blinker, idle mode, curiosity mode, horizontal flicker).
- **Telegram Bot Remote Control**: Capture, preview, inspect SD storage, toggle flash, and switch image effects remotely over Wi-Fi.
- **Local microSD Storage**: Saves photos via `SD_MMC` and uploads photos directly from SD to Telegram (`sendPhoto`).
- **Audio & Physical Feedback**: Non-blocking tone helpers (`ledcWriteTone`) for boot, shutter, flash, command, online, and offline cues, plus physical shutter and flash buttons.

---

## Telegram Commands

| Command | Description |
| --- | --- |
| `/start` | Display command menu |
| `/preview` | Capture and send a low-resolution preview (`QVGA`) |
| `/shutter` | Capture and send a high-resolution photo (`SXGA`) |
| `/gallery` | List stored photo files on the microSD card |
| `/storage` | Report microSD storage usage |
| `/flash` | Toggle the flash LED (`GPIO 4`) |
| `/effect_negative` | Enable negative image effect |
| `/effect_normal` | Restore normal image mode |

---

## Hardware Requirements

| Component | Specification |
| --- | --- |
| Microcontroller | ESP32-CAM (AI Thinker) |
| Display | SSD1306 OLED (`128×64`, I2C, address `0x3C`) |
| Storage | microSD card (FAT32) via onboard `SD_MMC` slot |
| Controls | 2× tactile push buttons (Shutter + Flash) |
| Audio | Passive buzzer (`GPIO 14`) |
| Lighting | Built-in or external flash LED (`GPIO 4`) |
| Power | Stable 5V power supply + FTDI programmer |

---

## Pin Configuration

### OLED Display (I2C — 100 kHz)

| OLED Pin | ESP32-CAM Pin | Notes |
| --- | --- | --- |
| `SDA` | `GPIO 1` | Shared with UART0 TX |
| `SCL` | `GPIO 3` | Shared with UART0 RX |
| `VCC` | `3.3V` | |
| `GND` | `GND` | |

> **Note:** Because `GPIO 1` and `GPIO 3` are mapped to the OLED I2C bus (`Wire.begin(1, 3, 100000)`), serial debugging conflicts while the display is active. Disconnect the display when flashing via FTDI if uploads fail.

### Buttons, Flash & Buzzer

| Function | ESP32-CAM Pin |
| --- | --- |
| Shutter Button | `GPIO 13` |
| Flash Toggle Button | `GPIO 12` |
| Flash LED | `GPIO 4` |
| Buzzer | `GPIO 14` |

Camera pins use the standard **AI Thinker ESP32-CAM** mapping.

---

## Dependencies & Setup

### Required Arduino Libraries

- **UniversalTelegramBot** (Brian Lough)
- **ArduinoJson** (Benoît Blanchon)
- **Adafruit GFX Library**
- **Adafruit SSD1306**
- **FluxGarage RoboEyes** (included in this repository as [`FluxGarage_RoboEyes.h`](./FluxGarage_RoboEyes.h))
- **ESP32 Board Support Package** (`WiFi`, `WiFiClientSecure`, `Wire`, `FS`, `SD_MMC`, `esp_camera`)

### Configuration

Update placeholders in `boatingcam.ino` before flashing (**never commit real credentials or bot tokens**):

```cpp
const char* ssid     = "YOUR_WIFI_SSID";
const char* password = "YOUR_WIFI_PASSWORD";

String BOTtoken = "YOUR_TELEGRAM_BOT_TOKEN";
String CHAT_ID  = "YOUR_TELEGRAM_CHAT_ID";
```

### Arduino IDE Settings

| Setting | Value |
| --- | --- |
| Board | AI Thinker ESP32-CAM |
| Partition Scheme | Huge APP (3MB No OTA) |
| PSRAM | Enabled |
| Serial Baud Rate | `115200` |

---

## Repository Structure

```text
L-Cam/
├── boatingcam.ino              # Main ESP32-CAM smart camera sketch
├── FluxGarage_RoboEyes.h       # Bundled RoboEyes library (GPL-3.0, upstream credited)
├── kucing_scuba_scuba_cat.h    # Animated startup bitmap header (GIF2CPP)
├── LICENSE                     # GNU General Public License v3.0
├── .gitignore                  # Arduino build artifact ignores
└── README.md
```

---

## Credits & Upstream Attribution

This project builds on excellent open-source work from the maker community:

- **[FluxGarage RoboEyes](https://github.com/FluxGarage/RoboEyes)** (bundled as `FluxGarage_RoboEyes.h`, v1.1.1) — Copyright &copy; 2024–2025 **Dennis Hoelscher** ([fluxgarage.com](https://www.fluxgarage.com) / [@FluxGarage](https://www.youtube.com/@FluxGarage)), licensed under **GPL-3.0-or-later**.
- **[Universal-Arduino-Telegram-Bot](https://github.com/witnessmenow/Universal-Arduino-Telegram-Bot)** — Brian Lough
- **[ArduinoJson](https://github.com/bblanchon/ArduinoJson)** — Benoît Blanchon
- **[Adafruit GFX Library](https://github.com/adafruit/Adafruit-GFX-Library)** & **[Adafruit SSD1306](https://github.com/adafruit/Adafruit_SSD1306)** — Adafruit Industries
- **[arduino-esp32 / esp32-camera](https://github.com/espressif/arduino-esp32)** — Espressif Systems
- **GIF2CPP** — Used to generate the `kucing_scuba_scuba_cat.h` startup bitmap array

---

## License

Because this repository bundles [`FluxGarage_RoboEyes.h`](./FluxGarage_RoboEyes.h) under the GNU General Public License v3.0, this repository is distributed under the **GNU General Public License v3.0 (GPL-3.0)**. See [`LICENSE`](./LICENSE) for the full license text.

---

## Security Notice

Keep your Wi-Fi credentials, Telegram Bot token, and Chat ID private. Do not commit real secrets to public repositories.
