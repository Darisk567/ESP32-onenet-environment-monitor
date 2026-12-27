/**
 * head.h —— 功能模块的统一头文件汇总
 * 由 main.cpp 引入，避免主程序逐个列出所有库头文件
 */

#ifndef HEAD_H
#define HEAD_H

#include <config.h>       // 引脚、密钥、阈值配置
#include <Arduino.h>

#include "wifi_manager.h" // WiFi 连接管理
#include "DHT11.h"        // 温湿度传感器
#include "MQ2.h"          // 烟雾传感器
#include "IRCounter.h"    // 红外计数器
#include "PIR.h"          // 人体感应与灯光控制
#include "OLED.h"         // OLED 显示屏驱动
#include "OneNET_MQTT.h"  // OneNET MQTT 客户端
#include "Relay.h"        // 报警继电器

#endif
