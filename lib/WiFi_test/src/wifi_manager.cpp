/**
 * wifi_manager.cpp —— WiFi 连接封装
 *
 * 只在上电时发起一次 WiFi.begin()，之后交给 ESP32 的 setAutoReconnect(true)
 * 自动恢复连接；避免在主循环里反复 WiFi.begin() 打断正在进行的连接。
 */

#include "wifi_manager.h"
#include <Arduino.h>

WiFiManager::WiFiManager(const char* ssid, const char* pass)
    : _ssid(ssid), _pass(pass) {}

/** 进入 STA 模式、启用断线自动重连并发起首次连接 */
void WiFiManager::beginConnect() {
    WiFi.mode(WIFI_STA);
    WiFi.setAutoReconnect(true);
    WiFi.begin(_ssid, _pass);
    Serial.printf("[WiFi] 发起连接: %s\n", _ssid);
}

/** 查询 WiFi 连接状态 */
bool WiFiManager::isConnected() {
    return WiFi.status() == WL_CONNECTED;
}
