/**
 * DHT11.cpp —— DHT11 温湿度显示与上报
 *
 * 本文件不直接读传感器，只消费 g_sensors 缓存；
 * 真正的硬件读取由 main.cpp 的 sampleSensors() 每 2 秒执行一次。
 */

#include "DHT11.h"
#include "OLED.h"
#include "OneNET_MQTT.h"
#include "common.h"
#include "sensor_cache.h"
#include <stdio.h>

// DHT 驱动对象指针，initDHT11 中只 new 一次
static DHT *dhtSensor = nullptr;

/** 初始化传感器；重复调用不会重复创建对象 */
void initDHT11(int pin) {
    if (dhtSensor == nullptr) {
        dhtSensor = new DHT(pin, DHT11);
        dhtSensor->begin();
    }
}

/**
 * 在 OLED 第 0 行显示温度、第 1 行显示湿度
 * 先清除数值区域（x=23 起，宽 40 像素），读取失败时显示 ERR
 */
void dht11OLED() {
    OLED_ClearArea(23, 0, 40, 16);
    OLED_ClearArea(23, 16, 40, 16);

    if (!g_sensors.dhtValid) {
        OLED_ShowString(23, 0, "ERR", 8);
        OLED_ShowString(23, 16, "ERR", 8);
        return;
    }

    char buf[10];
    dtostrf(g_sensors.temperature, 4, 1, buf);   // 保留 1 位小数，转为字符串
    OLED_ShowString(23, 0, buf, 8);
    OLED_ShowString(56, 0, "C", 8);

    dtostrf(g_sensors.humidity, 4, 1, buf);
    OLED_ShowString(23, 16, buf, 8);
    OLED_ShowString(56, 16, "%", 8);
}

/** 上报温湿度到 OneNET；DHT11 无效或 MQTT 离线时直接跳过 */
void uploadDHT11ToCloud() {
    if (!g_sensors.dhtValid || !onenet.isConnected()) return;

    char params[96];
    // 拼出 OneNET 属性上报所需的 params 片段，由 publishPayload 包成完整 JSON
    snprintf(params, sizeof(params),
             "\"temperature\":{\"value\":%.1f},\"humidity\":{\"value\":%.1f}",
             g_sensors.temperature, g_sensors.humidity);
    onenet.publishPayload(params);
}

/** 返回 DHT 驱动对象，供主循环统一采样 */
DHT* getDHTSensor() {
    return dhtSensor;
}
