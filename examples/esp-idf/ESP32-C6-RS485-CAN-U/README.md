# ESP32-C6-RS485-CAN-U

[English](README.md) | [简体中文](README_ZH.md)

## What It Does

Starts a Wi-Fi access point and serves a console for network scanning and browser-to-RTC time sync. The RS485 and classic CAN tasks echo incoming data on their respective buses.

## Hardware Required

Use an ESP32-C6-RS485-CAN-U board and a USB Type-C data cable. For bus tests, connect an RS485 adapter to A/B or a CAN adapter to CANH/CANL, with 120 Ω termination at both ends of the CAN bus.

## How to Run

Activate ESP-IDF 6.1.0 (release tag `v6.1`) and open a terminal in this example directory.

```sh
idf.py set-target esp32c6
idf.py build flash monitor
```

Join the `ESP32-C6-RS485-CAN-U` hotspot with the default password `12345678` and open [192.168.4.1](http://192.168.4.1/). To change the hotspot credentials, use the **ESP32-C6-RS485-CAN-U example** section in `idf.py menuconfig`.

## Expected Result

The console displays the RTC and Wi-Fi status, offers **Sync Clock** and lists nearby 2.4 GHz networks after **Scan Wi-Fi**. With adapter echo disabled, bytes sent at 115200 baud (8N1) over RS485 and standard or extended classic CAN data frames sent at 250 kbps in normal mode are echoed back.

## Troubleshooting

Send at most 512 bytes per RS485 burst and wait for the reply before sending again. The RTC displays UTC+8, accepts browser time for years 2020–2069 and may need resync after February because of the year offset used by the example.
