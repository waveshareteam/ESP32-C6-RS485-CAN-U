# MAIN_WIFI_STA

[English](README.md) | [简体中文](README_ZH.md)

## 功能

开发板以 STA 模式连接 2.4 GHz Wi-Fi，供同一局域网内的设备访问控制台。网页支持扫网和 RTC 校时，板端还提供 RS485 和经典 CAN 回发。

## 硬件需求

准备 ESP32-C6-RS485-CAN-U 开发板和 USB Type-C 数据线。另需一个 2.4 GHz 路由器或接入点。测试总线时，将 RS485 适配器接到 A/B，或将 CAN 适配器接到 CANH/CANL，并在 CAN 总线两端各使用 120 Ω 终端匹配。

## 怎么运行

1. 在开发板管理器中安装 `esp32`，版本见[开发环境](../../../../README_ZH.md#development-environment)。将 Arduino IDE 的项目文件夹位置设为仓库中的 `examples/arduino`，或将[随附的库](../../libraries/)复制到项目文件夹的 `libraries` 目录。
2. 选择 **ESP32C6 Dev Module**，将 **USB CDC On Boot** 设为 **Enabled**，Flash 使用 **DIO**、**40 MHz**、**4 MB**，分区方案使用默认 4 MB 方案。
3. 打开 [MAIN_WIFI_STA.ino](MAIN_WIFI_STA.ino)，填写 `WIFI_SSID` 和 `WIFI_PASSWORD` 后上传。在同一局域网内访问串口监视器打印的地址，串口监视器设为 115200 波特率。

## 预期现象

网页显示 Wi-Fi 和 RTC 状态，点击 **Sync Clock** 校时，点击 **Scan Wi-Fi** 查看附近网络。关闭适配器回显后，RS485 以 115200 波特率（8N1）接收的字节，以及经典 CAN 以 250 kbps 正常模式接收的数据帧，均由板端原样回发。

## 常见问题

如果串口未打印 IP 地址，检查 Wi-Fi 凭据，并确认接入点开启了 2.4 GHz 网络。每段 RS485 数据最多 512 字节，收到回复后再发下一段。
