# MAIN_WIFI_AP

[English](README.md) | [简体中文](README_ZH.md)

## What It Does

Starts a Wi-Fi hotspot and serves the Device Console to connected clients. The console scans for nearby networks and syncs the RTC from the browser, while the board echoes RS485 and classic CAN traffic.

## Hardware Required

Use an ESP32-C6-RS485-CAN-U board and a USB Type-C data cable. For bus tests, connect an RS485 adapter to A/B or a CAN adapter to CANH/CANL, with 120 Ω termination at both ends of the CAN bus.

## How to Run

1. Install `esp32` from Boards Manager in the version listed in the [development environment](../../../../README.md#development-environment). Set the Arduino IDE sketchbook location to this repository's `examples/arduino` directory, or copy the [bundled libraries](../../libraries/) to your sketchbook's `libraries` directory.
2. Select **ESP32C6 Dev Module**, set **USB CDC On Boot** to **Enabled**, and use **DIO**, **40 MHz** and **4 MB** for Flash with the default 4 MB partition scheme.
3. Open [MAIN_WIFI_AP.ino](MAIN_WIFI_AP.ino) and upload. Join the `ESP32-C6-RS485-CAN-U` hotspot with password `12345678`, then open [192.168.4.1](http://192.168.4.1/).

## Expected Result

The console displays Wi-Fi and RTC status, offers **Sync Clock** and lists nearby networks after **Scan Wi-Fi**. With adapter echo disabled, RS485 bytes at 115200 baud (8N1) and classic CAN data frames at 250 kbps in normal mode are echoed back.

## Troubleshooting

If your device reports that the hotspot has no Internet access, stay connected to open the console. Send at most 512 bytes per RS485 burst and wait for the reply before sending again.
