<div align="center">
  <h1>ESP32-C6-RS485-CAN-U</h1>
  <p><strong>带 RS485、经典 CAN 和板载 RTC 的 ESP32-C6 开发板</strong></p>
  <p><a href="README.md">English</a> | <strong>简体中文</strong></p>
  <p>
    <a href="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/actions/workflows/build.yml"><img alt="构建" src="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/actions/workflows/build.yml/badge.svg"></a>
    <a href="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/releases"><img alt="最新版本" src="https://img.shields.io/github/v/release/waveshareteam/ESP32-C6-RS485-CAN-U"></a>
    <a href="LICENSE"><img alt="许可证" src="https://img.shields.io/github/license/waveshareteam/ESP32-C6-RS485-CAN-U"></a>
  </p>
  <p>
    <a href="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U">🛒 产品仓库</a> &middot;
    <a href="https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/releases">📦 固件</a> &middot;
    <a href="examples/esp-idf/">🧩 ESP-IDF</a> &middot;
    <a href="examples/arduino/examples/">🔧 Arduino</a> &middot;
    <a href="#resources">📖 文档</a>
  </p>
  <p><img src="docs/images/esp32-c6-rs485-can-u.jpg" alt="ESP32-C6-RS485-CAN-U 样板" width="500"></p>
</div>

---

## ✨ 概述

ESP32-C6-RS485-CAN-U 搭载 ESP32-C6 模组，提供 RS485、经典 CAN 和板载实时时钟。ESP-IDF 和 Arduino 示例提供用于网络诊断和校时的 Wi-Fi 控制台，以及两路总线的回发测试。

| 功能 | 器件或接口 |
| --- | --- |
| 模组 | ESP32-C6-WROOM-1U |
| Flash | 示例按 4 MB 布局构建，实装容量以模组规格为准。 |
| PSRAM | 无 |
| USB | USB Type-C，支持 USB Serial/JTAG |
| RTC | PCF85063，I²C 接口 |
| 总线 | 半双工 RS485、经典 CAN |

## 📦 快速开始

使用 USB Type-C 数据线连接电脑与开发板。在下方选择一个示例，按示例说明编译并烧录。

如 [Releases](https://github.com/waveshareteam/ESP32-C6-RS485-CAN-U/releases) 提供预编译版本，下载对应的 `*-combined.zip`。解压后运行 `python -m pip install esptool` 安装 esptool，然后按包内说明烧录。

## 🧪 示例

### ESP-IDF

| 示例 | 主要功能 |
| --- | --- |
| [ESP32-C6-RS485-CAN-U](examples/esp-idf/ESP32-C6-RS485-CAN-U/README_ZH.md) | Wi-Fi 热点、扫网、网页校时和 RS485/CAN 回发 |

### Arduino

| 示例 | 主要功能 |
| --- | --- |
| [MAIN_WIFI_AP](examples/arduino/examples/MAIN_WIFI_AP/README_ZH.md) | 直连板载热点访问控制台 |
| [MAIN_WIFI_STA](examples/arduino/examples/MAIN_WIFI_STA/README_ZH.md) | 开发板接入 2.4 GHz Wi-Fi 后，从同一局域网访问控制台 |

草图使用仓库内附的 [Arduino 库](examples/arduino/libraries/)。

<a id="development-environment"></a>

## 🛠️ 开发环境

| 开发框架 | 版本 | 示例数 |
| --- | --- | ---: |
| ESP-IDF | `v6.1`（6.1.0） | 1 |
| Arduino-ESP32 | `4.0.0` | 2 |

<a id="resources"></a>

## 📚 资料

- [ESP32-C6-WROOM-1 / WROOM-1U 技术规格书](https://documentation.espressif.com/esp32-c6-wroom-1_wroom-1u_datasheet_cn.html)
- [ESP32-C6 的 ESP-IDF 编程指南](https://docs.espressif.com/projects/esp-idf/zh_CN/v6.1/esp32c6/)
- [Arduino-ESP32 文档](https://docs.espressif.com/projects/arduino-esp32/en/latest/)

## 🤝 支持

- 产品使用、硬件或订单问题：[微雪技术支持](https://service.waveshare.com/)。

## 📄 许可证

Apache License 2.0，详见 [LICENSE](LICENSE)。
