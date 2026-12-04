<div align="center">
  <h1>ESP32-C6-RS485-CAN-U</h1>
  <p><strong>ESP32-C6 development board with RS485, classic CAN and an onboard RTC</strong></p>
  <p><strong>English</strong> | <a href="README_ZH.md">简体中文</a></p>
  <p>
    <a href="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/actions/workflows/build.yml"><img alt="Build" src="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/actions/workflows/build.yml/badge.svg"></a>
    <a href="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/releases"><img alt="Latest Release" src="https://img.shields.io/github/v/release/waveshareteam/ESP32-C6-RS485-CAN-U"></a>
    <a href="LICENSE"><img alt="License" src="https://img.shields.io/github/license/waveshareteam/ESP32-C6-RS485-CAN-U"></a>
  </p>
  <p>
    <a href="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U">🛒 Product repository</a> &middot;
    <a href="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/releases">📦 Firmware</a> &middot;
    <a href="examples/esp-idf/">🧩 ESP-IDF</a> &middot;
    <a href="examples/arduino/examples/">🔧 Arduino</a> &middot;
    <a href="#resources">📖 Documentation</a>
  </p>
  <p><img src="docs/images/esp32-c6-rs485-can-u.jpg" alt="ESP32-C6-RS485-CAN-U board sample" width="500"></p>
</div>

---

## ✨ Overview

The ESP32-C6-RS485-CAN-U pairs an ESP32-C6 module with RS485, classic CAN and an onboard real-time clock. The ESP-IDF and Arduino examples provide a Wi-Fi console for diagnostics and clock sync, plus echo tests for both buses.

| Feature | Device or interface |
| --- | --- |
| Module | ESP32-C6-WROOM-1U |
| Flash | Examples use a 4 MB image layout. Installed capacity depends on the module variant. |
| PSRAM | None |
| USB | USB Type-C with USB Serial/JTAG |
| RTC | PCF85063 over I²C |
| Field buses | Half-duplex RS485 and classic CAN |

## 📦 Quick Start

Connect the board to your computer with a USB Type-C data cable. Choose an example below and follow its build and upload instructions.

For a prebuilt example when available, download its `*-combined.zip` from [Releases](https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/releases). Extract the archive, install esptool with `python -m pip install esptool`, and follow its flashing instructions.

## 🧪 Examples

### ESP-IDF

| Example | Main feature |
| --- | --- |
| [ESP32-C6-RS485-CAN-U](examples/esp-idf/ESP32-C6-RS485-CAN-U/) | Wi-Fi access point, network scan, browser RTC sync and RS485/CAN echo |

### Arduino

| Example | Main feature |
| --- | --- |
| [MAIN_WIFI_AP](examples/arduino/examples/MAIN_WIFI_AP/) | Connect directly to the board's hotspot to open the console |
| [MAIN_WIFI_STA](examples/arduino/examples/MAIN_WIFI_STA/) | Connect the board to a 2.4 GHz Wi-Fi network to open the console |

The sketches use the bundled [Arduino libraries](examples/arduino/libraries/).

<a id="development-environment"></a>

## 🛠️ Development Environment

| Framework | Version | Examples |
| --- | --- | ---: |
| ESP-IDF | `v6.1` (6.1.0) | 1 |
| Arduino-ESP32 | `4.0.0` | 2 |

<a id="resources"></a>

## 📚 Resources

- [ESP32-C6-WROOM-1 / WROOM-1U datasheet](https://documentation.espressif.com/esp32-c6-wroom-1_wroom-1u_datasheet_en.html)
- [ESP-IDF Programming Guide for ESP32-C6](https://docs.espressif.com/projects/esp-idf/en/v6.1/esp32c6/)
- [Arduino-ESP32 documentation](https://docs.espressif.com/projects/arduino-esp32/en/latest/)

## 🤝 Support

- Example or repository problem: [open an issue](https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/issues/new/choose).
- Product usage, hardware or order questions: [Waveshare support](https://service.waveshare.com/).

## 📄 License

Apache License 2.0. See [LICENSE](LICENSE).
