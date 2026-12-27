/**
 * MQ2.cpp —— MQ2 烟雾浓度换算、显示与上报
 *
 * getSmokePercent() 只在主循环统一采样时调用；
 * 显示和上报使用 g_sensors.smokePercent，不重复读 ADC。
 */

#include "MQ2.h"
#include "OLED.h"
#include "OneNET_MQTT.h"
#include "common.h"
#include "sensor_cache.h"
#include <stdio.h>

// 标定参数：洁净空气 ADC 基准值，以及 100% 浓度对应的 ADC 上限
#define CLEAN_AIR_VALUE 246   // 洁净空气基准 ADC 值
#define MAX_GAS_VALUE 2000    // 100% 浓度对应的 ADC 值

static int mq2Pin = 0;

/** 初始化 MQ2 所在 ADC 引脚 */
void initMQ2(int pin) {
    mq2Pin = pin;
    pinMode(mq2Pin, INPUT);
    Serial.printf("[MQ2] 传感器初始化完成，引脚: %d\n", mq2Pin);
}

/**
 * 把 ADC 读数线性换算成 0~100 的百分比
 * 低于洁净空气基准按 0 处理，高于上限截断为 100
 */
int getSmokePercent() {
    int effective = analogRead(mq2Pin) - CLEAN_AIR_VALUE;
    if (effective <= 0) return 0;
    int percent = (int)(effective * 100L / (MAX_GAS_VALUE - CLEAN_AIR_VALUE));
    return percent > 100 ? 100 : percent;
}

/** 在 OLED 第 2 行显示烟雾百分比 */
void mq2OLED() {
    OLED_ClearArea(23, 32, 40, 16);
    char buf[8];
    snprintf(buf, sizeof(buf), "%d%%", g_sensors.smokePercent);
    OLED_ShowString(23, 32, buf, 8);
}

/** 上报烟雾浓度到 OneNET；MQTT 离线时跳过 */
void uploadMQ2ToCloud() {
    if (!onenet.isConnected()) return;

    char params[48];
    snprintf(params, sizeof(params), "\"smoke\":{\"value\":%d}", g_sensors.smokePercent);
    onenet.publishPayload(params);
}
