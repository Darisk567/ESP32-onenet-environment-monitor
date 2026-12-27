# ESP32 多传感器环境监测与 OneNET 上云系统

一个基于 ESP32 的室内环境监控与本地联动报警固件：采集温湿度、烟雾浓度、红外通行计数和人体存在状态，在 OLED 上实时显示，通过 MQTT 上报至中国移动 OneNET 平台，同时独立完成超阈值继电器报警与人体感应照明控制。

---

## 一、这个项目解决什么问题

常见的入门级 IoT 代码往往是「一个 `loop()` 里轮流 `delay()` 读传感器、发 MQTT、刷屏幕」，实际用起来会有几个明显毛病：

1. **网络一断，整块板子跟着瘫**：`WiFi.begin()` 或 MQTT 重连阻塞主循环时，OLED 停止刷新、人体感应灯不亮、报警继电器也不动作，本地功能全被云端连带拖垮。
2. **多处重复读硬件，同一轮数据对不上**：显示、上报、报警各自调用一次 DHT11/MQ2，传感器读取本身有耗时和误差，可能出现屏幕上报 24 ℃、云端收到 26 ℃、报警按另一组值触发的情况。
3. **阈值附近反复抖动**：烟雾或温度卡在报警线上下时，继电器频繁吸合释放，既伤负载也吵人。
4. **配网与凭据混在源码里**：WiFi 密码、平台 APIKey 直接写在工程中，代码一传上仓库就泄露。

本项目针对这四点做了工程化处理：以 `millis()` 时间片调度替代 `delay()`，所有任务非阻塞；每 2 秒集中采样一次并写入全局快照 `g_sensors`，OLED、云端上报、报警判断统一只读这份快照；报警采用「触发阈值 + 关闭回差」的迟滞状态机；网络凭据独立到被 `.gitignore` 忽略的 `config.h`，仓库只提供模板。

---

## 二、功能特性

| 模块 | 功能 | 实现方式 |
| --- | --- | --- |
| 统一采样 | 每 2 秒读取 DHT11 温湿度、MQ2 烟雾浓度、对射红外累计计数、PIR 人体状态，写入 `g_sensors` | `sampleSensors()` 中唯一访问硬件的位置，DHT11 用 `isnan()` 判无效并置 `dhtValid = false` |
| 本地显示 | OLED 每 500 ms 刷新温湿度、烟雾、红外计数、有人/无人；读数失败显示 `ERR` | 各模块只写自己负责的显示区域，最后统一 `OLED_Update()`，避免整屏闪烁 |
| 云端上报 | 每 2 秒向 OneNET 上报 `temperature`、`humidity`、`smoke`、`ir_count`、`pir` 五项属性 | `snprintf` 拼 JSON，不依赖 ArduinoJson，降低 Flash 与堆占用 |
| MQTT 保活重连 | 维持心跳，断线后每 3 秒尝试重连；订阅平台下发与上报回执主题；发布失败主动断链触发下一轮重连 | `OneNET_MQTT::loop()`，WiFi 未连通时直接跳过 |
| 报警继电器 | 烟雾 > 40% 或温度 > 35 ℃ 或湿度 > 70% 时吸合；三项全部回落到「阈值 − 回差」以下才释放 | 每 500 ms 跑一次迟滞状态机，回差为烟雾 5%、温度 2 ℃、湿度 5% |
| 人体感应照明 | 检测到人立即开灯，人离开 10 秒后关灯 | 灯光直接读 PIR 引脚，响应不受 2 秒采样周期限制 |
| 离线自治 | WiFi/MQTT 不可用时，OLED、照明、报警照常运行 | OLED 在 WiFi 之前初始化；本地控制链路不经过网络 |

---

## 三、系统架构与数据流

```
                     每 2s 集中采样
   [DHT11 / MQ2 / IR / PIR] ──────────► g_sensors（全局快照）
                                          │
                        ┌─────────────────┼─────────────────┐
                        ▼                 ▼                 ▼
                 OLED 每 500ms       OneNET 每 2s        Relay 每 500ms
                 本地实时显示        属性上报            迟滞报警判断

   [PIR 引脚] ──直读──► 人体感应照明（有人即亮 / 无人延时 10s 关灯）
   [MQTT / WiFi] ─────► 保活与 3s 间隔自动重连（与本地控制解耦）
```

主循环 `loop()` 按 `millis()` 时间片依次调度五类任务：采样、本地控制（灯光 + 继电器）、MQTT 保活、云端上报、OLED 刷新。全程不使用 `delay()`，单次循环不会阻塞；定时器用 `uint32_t` 无符号相减计算时间差，天然兼容 `millis()` 回绕。

---

## 四、硬件与技术栈

**主控**：ESP32（`platformio.ini` 中 `board = esp32dev`）
**开发环境**：VS Code + PlatformIO 扩展，Arduino Framework
**依赖库**：Adafruit Unified Sensor、DHT sensor library、Adafruit SSD1306、Adafruit GFX、PubSubClient（在 `platformio.ini` 的 `lib_deps` 中声明，编译期自动下载）
**通信协议**：WiFi + MQTT（OneNET 旧版协议，端口 1883）

引脚分配（定义在 `config.h.example`，按实际接线修改）：

| 外设 | GPIO | 说明 |
| --- | --- | --- |
| DHT11 数据 | 19 | 温湿度 |
| MQ2 模拟输出 | 33 | 需 ADC 引脚（32/33/34/35/36/39） |
| 对射红外输出 | 34 | GPIO34 仅作输入 |
| HC-SR501 输出 | 13 | 人体感应 |
| 照明控制 | 21 | 高电平开灯（`LIGHT_ON_LEVEL`） |
| 报警继电器 | 25 | 超阈值触发 |

### OneNET MQTT 主题

| 主题 | 方向 | 用途 |
| --- | --- | --- |
| `$sys/<产品ID>/<设备名>/thing/property/post` | 设备 → 平台 | 上报五项属性 |
| `$sys/<产品ID>/<设备名>/thing/property/set` | 平台 → 设备 | 下发命令（已订阅） |
| `$sys/<产品ID>/<设备名>/thing/property/post/reply` | 平台 → 设备 | 上报回执（已订阅） |

---

## 五、快速开始

1. 用 VS Code + PlatformIO 扩展打开本目录。
2. 复制 `include/config.h.example` 为 `include/config.h`，填入自己的 WiFi 名称/密码、OneNET 的 `ONENET_PRODUCT_ID`、`ONENET_DEVICE_NAME`、`ONENET_API_KEY`，并按实际接线核对引脚。
3. 连接 ESP32，点击 PlatformIO 的构建并上传；打开串口监视器（波特率 `115200`）可以看到每 2 秒一次的采样日志，以及 WiFi/MQTT/继电器状态输出。

> `include/config.h` 含网络凭据，已加入 `.gitignore` 不随仓库分发；`.pio` 编译产物同样已忽略。仓库中的 `config.h.example` 是不含真实密钥的配置模板。

---

## 六、目录结构

```
.
├── platformio.ini              # 板型、构建参数与外部依赖
├── src/main.cpp                # 主循环、统一采样与任务调度
├── include/
│   ├── config.h.example        # 引脚、网络凭据与报警阈值模板
│   ├── common.h                # 采样/刷新/上报周期常量
│   ├── sensor_cache.h          # SensorSnapshot 快照结构
│   └── head.h                  # 外设模块头文件汇总
└── lib/                        # 自写外设驱动（PlatformIO 私有库）
    ├── DHT11/  MQ2/  IRCounter/  PIR/
    ├── OLED/   Relay/  WiFi_test/
    └── OneNET_MQTT/            # OneNET 属性上报与断线重连
```

---

## 七、可继续扩展的方向

- 把 `config.h` 中的 WiFi/OneNET 参数改为配网页面或 NVS 存储，免去改代码重烧录；
- 增加本地数据缓存，在离线期间暂存采样值、恢复连接后补传；
- 利用已订阅的 `property/set` 主题实现平台远程控制继电器与灯光；
- 将红外计数与人体存在状态做联动统计，用于人流量或占位监测。
