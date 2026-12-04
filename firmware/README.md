# ESP32-C6-RS485-CAN-U Firmware

[English](README.md) | [简体中文](README_ZH.md)

| File | Purpose |
| --- | --- |
| [ESP32-C6-RS485-CAN-U_FactoryOnly_20261203.bin](ESP32-C6-RS485-CAN-U_FactoryOnly_20261203.bin) | Merged ESP-IDF example with Wi-Fi diagnostics, RTC sync and RS485 and classic CAN echo |

Built from the [ESP-IDF example](../examples/esp-idf/ESP32-C6-RS485-CAN-U/README.md) at commit `5782379` using ESP-IDF 6.1.0 (`v6.1`). The image is for ESP32-C6 with a 4 MB Flash configuration and is flashed at `0x0`.

## Flash the board

Connect the board using a USB Type-C data cable. From this directory, run the following commands and replace `PORT` with the board's USB serial port.

```sh
python -m pip install esptool
python -m esptool --chip esp32c6 --port PORT write-flash 0x0 ESP32-C6-RS485-CAN-U_FactoryOnly_20261203.bin
```

## Open the console

1. Join the 2.4 GHz Wi-Fi network `ESP32-C6-RS485-CAN-U` with password `12345678`. Stay connected if your device reports that the network has no internet access.
2. Open [http://192.168.4.1/](http://192.168.4.1/). Use **Scan Wi-Fi** to scan nearby networks or **Sync Clock** to set the onboard RTC.
3. For bus wiring and echo-test settings, see the [example instructions](../examples/esp-idf/ESP32-C6-RS485-CAN-U/README.md).
