/**
 * Relay.cpp —— 烟雾/温度/湿度超限报警继电器
 *
 * 只读取 g_sensors 缓存，不直接访问传感器；
 * 采用「触发阈值 + 关闭回差」的迟滞策略，避免数值在阈值附近来回抖动时继电器频繁吸合释放。
 * 整个过程不依赖 WiFi/MQTT，离线同样能报警。
 */

#include "Relay.h"
#include "sensor_cache.h"
#include "config.h"

Relay::Relay(int pin) : _relayPin(pin) {}

/** 初始化为输出并默认断开继电器 */
void Relay::begin() {
    pinMode(_relayPin, OUTPUT);
    digitalWrite(_relayPin, LOW);
    _active = false;
}

/**
 * 判断是否需要开启报警：任一指标超过触发阈值即开启
 * DHT11 读数无效时跳过温湿度判断，仅按烟雾判断
 */
static bool exceedsThreshold() {
    if (g_sensors.smokePercent > SMOKE_THRESHOLD) return true;
    if (g_sensors.dhtValid &&
        (g_sensors.temperature > TEMP_THRESHOLD ||
         g_sensors.humidity > HUMIDITY_THRESHOLD)) {
        return true;
    }
    return false;
}

/**
 * 判断是否可以关闭报警：三项指标全部低于「阈值 - 回差」才返回 true
 * 只要还有一项停留在回差区间内，就继续保持报警状态
 */
static bool belowHysteresis() {
    if (g_sensors.smokePercent > SMOKE_THRESHOLD - SMOKE_HYSTERESIS) return false;
    if (g_sensors.dhtValid &&
        (g_sensors.temperature > TEMP_THRESHOLD - TEMP_HYSTERESIS ||
         g_sensors.humidity > HUMIDITY_THRESHOLD - HUMIDITY_HYSTERESIS)) {
        return false;
    }
    return true;
}

/**
 * 继电器状态机：每 500ms 判断一次（采样周期 2 秒，无需更高频率）
 * 未报警且超限 → 开；已报警且全部回落到回差以下 → 关
 */
void Relay::RelayControl() {
    uint32_t now = millis();
    if (now - _lastCheck < 500) return;
    _lastCheck = now;

    if (!_active && exceedsThreshold()) {
        digitalWrite(_relayPin, HIGH);
        _active = true;
        Serial.println("[Relay] 条件触发，继电器已开启");
    } else if (_active && belowHysteresis()) {
        digitalWrite(_relayPin, LOW);
        _active = false;
        Serial.println("[Relay] 环境恢复正常，继电器已关闭");
    }
}
