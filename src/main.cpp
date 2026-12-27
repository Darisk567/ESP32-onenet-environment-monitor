/**
 * main.cpp —— ESP32 多传感器监测与 OneNET 上云主程序
 *
 * 整体结构（全非阻塞，不使用 delay()）：
 *   1. 每 2 秒统一采样一次传感器，结果写入全局快照 g_sensors；
 *   2. OLED、云端上报、继电器只读这份快照，保证各处数据时刻一致；
 *   3. PIR 灯光和继电器独立运行，即使离线也照常工作；
 *   4. MQTT 保活与自动重连放在 onenet.loop()，离线时跳过上报。
 *
 * 依赖：config.h（引脚/密钥/阈值）、common.h（周期常量）、sensor_cache.h（快照结构）
 */

#include <common.h>
#include <head.h>
#include <sensor_cache.h>

// 全局传感器快照：OLED 显示、云端上报、继电器判断共用这一份数据
// NAN 表示 DHT11 尚未读到有效值，避免把 0℃ 当成真实温度误触发报警
SensorSnapshot g_sensors = {NAN, NAN, 0, 0, false, false};

// 外设对象：WiFi 连接管理、OneNET MQTT 客户端、报警继电器
WiFiManager wifi(WIFI_SSID, WIFI_PASS);
OneNET_MQTT onenet(ONENET_PRODUCT_ID, ONENET_DEVICE_NAME, ONENET_API_KEY);
Relay myRelay(RELAY_PIN);

// 三个独立定时器的上次执行时刻，用 uint32_t 无符号相减天然支持 millis() 回绕
static uint32_t lastSampleTime = 0;   // 上次采样时刻
static uint32_t lastOLEDTime = 0;     // 上次刷新 OLED 时刻
static uint32_t lastUploadTime = 0;   // 上次尝试上云时刻

/**
 * 统一采样：每 SAMPLE_INTERVAL 毫秒调用一次
 * 只在这里真正读取传感器硬件，其余模块一律读 g_sensors 缓存
 */
static void sampleSensors(uint32_t now) {
    lastSampleTime = now;

    // MQ2 烟雾浓度（0~100%）、红外累计计数、PIR 当前是否有人
    g_sensors.smokePercent = getSmokePercent();
    g_sensors.irCount = getIRCount();      // 顺带解锁红外防抖锁
    g_sensors.pirDetected = getPIRStatus();

    // DHT11 读取一次温湿度，用 isnan 判断传感器是否掉线或读错
    DHT* sensor = getDHTSensor();
    g_sensors.dhtValid = false;
    if (sensor != nullptr) {
        float h = sensor->readHumidity();
        float t = sensor->readTemperature();
        g_sensors.dhtValid = !isnan(h) && !isnan(t);
        if (g_sensors.dhtValid) {
            g_sensors.temperature = t;
            g_sensors.humidity = h;
        }
    }

    // 串口输出采样结果，离线时也能用来核对传感器读数
    if (g_sensors.dhtValid) {
        Serial.printf("[采样] 温度 %.1fC 湿度 %.1f%% 烟雾 %d%% IR %lu PIR %s\n",
                      g_sensors.temperature, g_sensors.humidity,
                      g_sensors.smokePercent, g_sensors.irCount,
                      g_sensors.pirDetected ? "有人" : "无人");
    } else {
        Serial.printf("[采样] DHT11 读取失败 | 烟雾 %d%% IR %lu PIR %s\n",
                      g_sensors.smokePercent, g_sensors.irCount,
                      g_sensors.pirDetected ? "有人" : "无人");
    }
}

/**
 * 上电初始化：串口 → 传感器 → 继电器/灯光 → 首次采样 → OLED → WiFi
 * 注意 OLED 在 WiFi 之前初始化，所以就算连不上网，本地显示也正常
 */
void setup() {
    // ESP32 的 HardwareSerial 要求 rx/tx 缓冲区在 begin() 之前设置，否则设置无效
    Serial.setRxBufferSize(2048);
    Serial.setTxBufferSize(2048);
    Serial.begin(115200);
    Serial.println("=== 系统启动 (DHT11 + MQ2 + IR + OLED + PIR) ===");

    // 初始化各传感器引脚与中断
    initDHT11(DHT_PIN);
    initMQ2(MQ2_PIN);
    initIRCounter(IR_PIN);
    initPIR(PIR_PIN);
    myRelay.begin();          // 继电器默认断开
    setupLightControl(10);    // 人走后延时 10 秒关灯

    // 先采一次样，避免开机头 2 秒 OLED 显示空值
    sampleSensors(millis());

    // OLED 显示固定标签，数值区域由各模块的 xxxOLED() 定时覆盖刷新
    OLED_Init();
    OLED_Clear();
    OLED_ShowChinese(0, 0, "温"); OLED_ShowChar(16, 0, ':', OLED_8X16);
    OLED_ShowChinese(0, 16, "湿："); OLED_ShowChar(16, 16, ':', OLED_8X16);
    OLED_ShowChinese(0, 32, "烟："); OLED_ShowChar(16, 32, ':', OLED_8X16);
    OLED_ShowChinese(70, 0, "计"); OLED_ShowChar(85, 0, ':', OLED_8X16);
    OLED_ShowChinese(70, 16, "人"); OLED_ShowChar(85, 16, ':', OLED_8X16);
    OLED_Update();

    // WiFi 只发起一次连接，之后由 ESP32 自动重连，不反复调用 WiFi.begin()
    wifi.beginConnect();
    Serial.println("=== 所有模块初始化完成 ===");
}

/**
 * 主循环：按时间片调度各任务，单次循环不阻塞
 */
void loop() {
    uint32_t now = millis();

    // 任务一：每 2 秒集中采样一次，刷新全局快照
    if (now - lastSampleTime >= SAMPLE_INTERVAL) {
        sampleSensors(now);
    }

    // 任务二：本地实时控制，不依赖网络和采样周期
    // 灯光直接读 PIR 引脚保证响应及时；继电器内部每 500ms 判断一次阈值
    handleLightControl();
    myRelay.RelayControl();

    // 任务三：MQTT 保活；断线时每 3 秒尝试重连（WiFi 未通则直接返回）
    onenet.loop();

    // 任务四：每 2 秒上报一次，只有 MQTT 在线才发，离线直接跳过
    if (now - lastUploadTime >= UPLOAD_INTERVAL) {
        lastUploadTime = now;
        if (onenet.isConnected()) {
            uploadDHT11ToCloud();
            uploadMQ2ToCloud();
            uploadIRCountToCloud();
            uploadPIRToCloud();
        }
    }

    // 任务五：每 500ms 统一刷新一次 OLED（先写各区域，最后一次性更新显存）
    // 离线时照常刷新，本地始终能看到实时数据
    if (now - lastOLEDTime >= OLED_INTERVAL) {
        lastOLEDTime = now;
        dht11OLED();
        mq2OLED();
        irOLED();
        pirOLED();
        OLED_Update();
    }
}
