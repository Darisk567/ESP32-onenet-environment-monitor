/**
 * sensor_cache.h —— 统一采样快照
 *
 * 主循环每 2 秒把各传感器读一次写进 g_sensors，
 * OLED 显示、云端上报、继电器判断都只读这份快照，
 * 保证同一轮里三处看到的数据一致，也避免重复读取硬件。
 */

#ifndef SENSOR_CACHE_H
#define SENSOR_CACHE_H

#include <Arduino.h>

struct SensorSnapshot {
    float temperature;         // 温度（℃），dhtValid 为 false 时无效
    float humidity;            // 湿度（%），dhtValid 为 false 时无效
    int smokePercent;          // MQ2 烟雾浓度百分比（0~100）
    unsigned long irCount;     // 红外遮挡累计次数
    bool pirDetected;          // PIR 当前是否检测到人
    bool dhtValid;             // 本次 DHT11 读数是否有效
};

extern SensorSnapshot g_sensors;  // 定义在 main.cpp

#endif
