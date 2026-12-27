# ESP32 多传感器监测与 OneNET 上云

基于 ESP32 + PlatformIO 的室内环境监测与报警系统：采集温湿度、烟雾浓度、红外计数和人体感应，本地 OLED 实时显示，通过 MQTT 上报到 OneNET 云平台，并在超阈值时驱动继电器报警、按人体感应控制照明。

## 主要功能

- **多传感器统一采样**：DHT11 温湿度、MQ2 烟雾浓度（0~100%）、对射红外计数、HC-SR501 人体感应，每 2 秒集中采样一次并写入全局快照 `g_sensors`，OLED、云端上报、继电器共用同一份数据，避免重复读硬件与数据不一致。
- **本地显示与离线可用**：OLED 每 500 ms 刷新温湿度、烟雾、计数、有人/无人；WiFi 未连接或 MQTT 断线时，OLED、人体感应灯和继电器报警照常工作。
- **OneNET MQTT 上云**：每 2 秒上报温湿度、烟雾、红外计数和 PIR 状态；`onenet.loop()` 负责保活与自动重连，离线时跳过上报。
- **阈值报警与延时关灯**：烟雾 > 40%、温度 > 35 ℃ 或湿度 > 70% 触发继电器；关闭时按回差（烟雾 5%、温度 2 ℃、湿度 5%）回落，防止临界点反复抖动。人离开后延时 10 秒关灯。
- **全非阻塞架构**：主循环以 `millis()` 时间片调度，不使用 `delay()`，采样、显示、上报、控制各自独立运行。

## 技术栈

| 项目 | 说明 |
| --- | --- |
| 硬件 | ESP32（esp32dev） |
| 开发框架 | PlatformIO + Arduino Framework |
| 通信 | WiFi、MQTT（PubSubClient，端口 1883） |
| 云平台 | 中国移动 OneNET（旧版 MQTT 鉴权） |
| 传感器 | DHT11、MQ2、对射红外、HC-SR501 |
| 显示 | SSD1306 OLED（中文字符显示） |

依赖库在 `platformio.ini` 的 `lib_deps` 中声明（Adafruit Unified Sensor、DHT sensor library、SSD1306、GFX、PubSubClient），PlatformIO 编译时会自行下载；`lib/` 下的驱动为本项目自写模块。

## 硬件接线

引脚定义在 `include/config.h.example` 中，按实际接线修改：

| 模块 | GPIO | 备注 |
| --- | --- | --- |
| DHT11 数据 | 19 | 温湿度 |
| MQ2 模拟输出 | 33 | 需 ADC 引脚（32/33/34/35/36/39） |
| 红外对射输出 | 34 | GPIO34 仅输入 |
| HC-SR501 输出 | 13 | 人体感应 |
| 照明控制 | 21 | 高电平开灯 |
| 报警继电器 | 25 | 超阈值触发 |

## 目录结构

```
.
├── platformio.ini          # PlatformIO 构建与依赖配置
├── src/main.cpp            # 主循环、统一采样与任务调度
├── include/
│   ├── config.h.example    # 引脚、WiFi/OneNET 参数、报警阈值模板
│   ├── common.h            # 采样/刷新/上报周期常量
│   ├── sensor_cache.h      # 全局传感器快照结构
│   └── head.h              # 功能模块头文件汇总
└── lib/                    # 各外设驱动模块
    ├── DHT11/  MQ2/  IRCounter/  PIR/  OLED/
    ├── OneNET_MQTT/  Relay/  WiFi_test/
```

## 快速开始

1. 用 VS Code + PlatformIO 扩展打开本目录。
2. 复制 `include/config.h.example` 为 `include/config.h`，填入自己的 WiFi 名称/密码和 OneNET 的 Product ID、Device Name、API Key，并按实际接线核对引脚。
3. 连接 ESP32，点击 PlatformIO 的「构建并上传」，串口波特率 `115200` 可查看采样日志。

`include/config.h` 含网络凭据，已加入 `.gitignore`，不会提交到仓库；仓库中只保留不含真实密钥的模板文件。`.pio` 编译产物同样已忽略。
