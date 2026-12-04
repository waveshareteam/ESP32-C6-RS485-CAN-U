# ESP32-C6-RS485-CAN-U 固件

[English](README.md) | [简体中文](README_ZH.md)

| 文件 | 用途 |
| --- | --- |
| [ESP32-C6-RS485-CAN-U_FactoryOnly_20261203.bin](ESP32-C6-RS485-CAN-U_FactoryOnly_20261203.bin) | ESP-IDF 示例合并固件，提供 Wi-Fi 诊断、RTC 校时、RS485 和经典 CAN 回发 |

固件使用 **ESP-IDF 6.1.0**（`v6.1`），从提交 `5782379` 的 [ESP-IDF 示例](../examples/esp-idf/ESP32-C6-RS485-CAN-U/README_ZH.md)构建。镜像适用于 ESP32-C6，Flash 配置为 4 MB，从 `0x0` 烧录。

## 烧录固件

用 USB Type-C 数据线连接开发板。在当前目录运行以下命令，将 `PORT` 替换为开发板的 USB 串口。

```sh
python -m pip install esptool
python -m esptool --chip esp32c6 --port PORT write-flash 0x0 ESP32-C6-RS485-CAN-U_FactoryOnly_20261203.bin
```

## 打开控制台

1. 连接 2.4 GHz 热点 `ESP32-C6-RS485-CAN-U`，密码为 `12345678`。如果设备提示该网络无法上网，请保持连接。
2. 打开 [http://192.168.4.1/](http://192.168.4.1/)。点击 **Scan Wi-Fi** 扫描附近网络，或点击 **Sync Clock** 校准板载 RTC。
3. RS485 和经典 CAN 的接线与回发测试参数见[示例说明](../examples/esp-idf/ESP32-C6-RS485-CAN-U/README_ZH.md)。
