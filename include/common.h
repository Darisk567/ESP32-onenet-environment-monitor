/**
 * common.h —— 共享的周期常量与全局对象声明
 */

#ifndef COMMON_H
#define COMMON_H

#include <Arduino.h>
#include "OneNET_MQTT.h"

// main.cpp 中定义的全局 MQTT 客户端，各模块上报函数通过它发布数据
extern OneNET_MQTT onenet;

/* ================= 周期常量（毫秒） ================= */
constexpr uint32_t SAMPLE_INTERVAL = 2000;  // 传感器统一采样周期：2 秒
constexpr uint32_t OLED_INTERVAL   = 500;   // OLED 本地刷新周期：0.5 秒
constexpr uint32_t UPLOAD_INTERVAL = 2000;  // OneNET 云端上报周期：2 秒

#endif
