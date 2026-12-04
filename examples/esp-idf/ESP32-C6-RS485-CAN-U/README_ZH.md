# ESP32-C6-RS485-CAN-U

[English](README.md) | [简体中文](README_ZH.md)

## 功能

启动 Wi-Fi 热点，通过网页控制台扫描附近网络并用浏览器时间校准 RTC。RS485 和经典 CAN 分别回发各自总线收到的数据。

## 硬件需求

准备 ESP32-C6-RS485-CAN-U 开发板和 USB Type-C 数据线。测试总线时，将 RS485 适配器接到 A/B，或将 CAN 适配器接到 CANH/CANL，并在 CAN 总线两端各使用 120 Ω 终端匹配。

## 怎么运行

进入本示例目录，启用 ESP-IDF 6.1.0（发布标签 `v6.1`），运行以下命令。

```sh
idf.py set-target esp32c6
idf.py build flash monitor
```

连接 `ESP32-C6-RS485-CAN-U` 热点，默认密码为 `12345678`，打开 [192.168.4.1](http://192.168.4.1/)。如需修改热点参数，进入 `idf.py menuconfig` 的 **ESP32-C6-RS485-CAN-U example** 菜单。

## 预期现象

网页显示 RTC 和 Wi-Fi 状态，点击 **Sync Clock** 校时，点击 **Scan Wi-Fi** 查看附近的 2.4 GHz 网络。关闭适配器回显后，通过 RS485 以 115200 波特率（8N1）发出的字节，以及通过经典 CAN 以 250 kbps 正常模式发出的标准或扩展数据帧，均由板端原样回发。

## 常见问题

每段 RS485 数据最多 512 字节，收到回复后再发下一段。RTC 按 UTC+8 显示，网页校时支持 2020–2069 年，示例的年份偏移可能导致 RTC 跨过 2 月末后需要重新校时。
