# ESP32 Smart Home Control System

基于 ESP32 的多场景智能家居控制项目，集环境感知、设备联动、本地按键控制与云端控制于一体。本项目由本人独立设计、调试和完善，重点展示嵌入式系统架构、传感器数据采集、设备联动控制、自动化规则设计与云端接入能力。

## 项目简介

本项目以 ESP32 为主控，围绕家庭环境中的温湿度、光照、人体感知与设备执行控制进行设计，支持常态、布防、手动与云端等多种工作模式。系统通过传感器采集环境数据，并联动风扇、加湿器、窗帘、窗户、照明与蜂鸣器等执行设备，实现较完整的智能家居交互闭环。

## 核心功能

- 环境感知：温湿度、光照、人体红外检测
- 设备联动：窗帘、窗户、风扇、加湿器、暖灯、主灯、状态指示与蜂鸣器
- 本地控制：按键切换电源、模式与执行器状态
- 自动控制：根据环境阈值执行照明、温度与湿度联动
- 安防模式：支持布防场景下的人体检测告警
- 云端控制：通过 Blinker 实现手机端远程操作与状态查看
- OLED 显示：本地显示当前模式、传感器数据与设备状态

## 硬件 / 依赖 / 环境

### 硬件

- ESP32 开发板
- DHT11 温湿度传感器
- BH1750 光照传感器
- HC-SR501 人体红外传感器
- SSD1306 OLED 显示屏
- 继电器模块、舵机、LED、蜂鸣器

### 软件依赖

- Arduino IDE 或兼容 ESP32 的开发环境
- ESP32 Arduino Core
- `DHT`
- `BH1750`
- `Adafruit SSD1306`
- `Adafruit GFX`
- `Blinker`

### 运行环境

- WiFi 网络
- Blinker 账号与设备授权码
- 已正确接线的 ESP32 硬件平台

## 目录结构

```text
ESP32-SmartHome/
├─ SmartHome/
│  ├─ SmartHome.ino
│  ├─ config.h / config.cpp
│  ├─ sensors.h / sensors.cpp
│  ├─ actuators.h / actuators.cpp
│  ├─ buttons.h / buttons.cpp
│  ├─ modes.h / modes.cpp
│  ├─ logic.h / logic.cpp
│  ├─ oled.h / oled.cpp
│  ├─ cloud.h / cloud.cpp
├─ README.md
├─ LICENSE
└─ .gitignore
```

## 使用方法

1. 使用 Arduino IDE 打开 `SmartHome/SmartHome.ino`。
2. 安装上述依赖库，并确认 ESP32 开发板支持已配置完成。
3. 在 `config.cpp` 中填写你的 WiFi、Blinker 授权信息与设备版本号。
4. 按实际接线检查 `config.h` 中的引脚定义是否与硬件一致。
5. 选择对应的 ESP32 开发板与串口后，编译并上传到设备。
6. 上电后通过按键、本地 OLED 或 Blinker App 进行功能验证。

## 注意事项

- `config.cpp` 中的 WiFi、密码和云平台授权信息仅保留占位符，发布前请替换为你自己的配置。
- 上传前请确认硬件接线与引脚定义一致，尤其是舵机、继电器和 I2C 设备。
- 若使用云端功能，需要在 Blinker App 中建立与代码一致的组件键名。
- 本仓库只包含可公开发布的工程文件，不包含个人资料或参考文档。

## 许可证

本项目采用 MIT License 开源，详见 [LICENSE](LICENSE)。
