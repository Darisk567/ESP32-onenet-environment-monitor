/**
 * OneNET_MQTT.cpp —— OneNET 属性上报与自动重连
 *
 * 主题格式遵循 OneNET 旧版 MQTT 协议：
 *   上报：$sys/<产品ID>/<设备名>/thing/property/post
 *   接收：$sys/<产品ID>/<设备名>/thing/property/set
 * 用 snprintf 拼 JSON，替代 ArduinoJson，减少 Flash 占用与堆分配。
 */

#include "OneNET_MQTT.h"
#include <Arduino.h>
#include <stdio.h>

/** 构造客户端并设置 OneNET 服务器地址与端口 */
OneNET_MQTT::OneNET_MQTT(const char* product_id, const char* device_name, const char* access_key)
  : _product_id(product_id), _device_name(device_name), _access_key(access_key), _mqttClient(_espClient) {
    _mqttClient.setServer(ONENET_SERVER, ONENET_PORT);
}

/**
 * 主循环调用：
 *   WiFi 未连接 → 直接返回；
 *   MQTT 已连接 → 调用 loop() 维持心跳和收发；
 *   MQTT 断开 → 每 RECONNECT_INTERVAL 毫秒尝试重连一次
 */
void OneNET_MQTT::loop() {
    if (WiFi.status() != WL_CONNECTED) return;

    if (_mqttClient.connected()) {
        _mqttClient.loop();
        return;
    }

    unsigned long now = millis();
    if (now - _lastReconnectTime >= RECONNECT_INTERVAL) {
        _lastReconnectTime = now;
        _reconnect();
    }
}

/** 用设备名/产品ID/APIKey 登录 MQTT，成功后订阅下发命令与上报回执主题 */
bool OneNET_MQTT::_reconnect() {
    if (_mqttClient.connected()) return true;

    Serial.print("[OneNET] 尝试连接MQTT...");
    if (_mqttClient.connect(_device_name, _product_id, _access_key)) {
        Serial.println(" [OK]");
        char topic[128];
        // 订阅平台下发指令主题
        int n = snprintf(topic, sizeof(topic), "$sys/%s/%s/thing/property/set",
                         _product_id, _device_name);
        if (n > 0 && n < (int)sizeof(topic)) _mqttClient.subscribe(topic);

        // 订阅属性上报回执主题
        n = snprintf(topic, sizeof(topic), "$sys/%s/%s/thing/property/post/reply",
                     _product_id, _device_name);
        if (n > 0 && n < (int)sizeof(topic)) _mqttClient.subscribe(topic);
        return true;
    }

    Serial.printf(" [FAIL] rc=%d\n", _mqttClient.state());
    return false;
}

/** 查询 MQTT 连接状态 */
bool OneNET_MQTT::isConnected() {
    return _mqttClient.connected();
}

/**
 * 统一上报入口：把各模块提供的 params 片段包成 OneNET 标准 JSON 并发布
 * 发布失败时主动断开连接，让下一轮 loop() 触发重连，避免静默丢数据
 */
bool OneNET_MQTT::publishPayload(const char* paramsJson) {
    if (!_mqttClient.connected() || paramsJson == nullptr) return false;

    char topic[128];
    int n = snprintf(topic, sizeof(topic), "$sys/%s/%s/thing/property/post",
                     _product_id, _device_name);
    if (n <= 0 || n >= (int)sizeof(topic)) return false;

    char payload[192];
    n = snprintf(payload, sizeof(payload),
                 "{\"id\":\"1\",\"version\":\"1.0\",\"params\":{%s}}", paramsJson);
    if (n <= 0 || n >= (int)sizeof(payload)) return false;

    if (!_mqttClient.publish(topic, payload)) {
        _mqttClient.disconnect();  // 触发下一轮自动重连
        return false;
    }
    return true;
}
