/**
 * OneNET_MQTT.h —— OneNET 旧版 MQTT 协议客户端封装
 */

#ifndef ONENET_MQTT_H
#define ONENET_MQTT_H

#include <PubSubClient.h>
#include <WiFi.h>
#include <config.h>

class OneNET_MQTT {
public:
    OneNET_MQTT(const char* product_id, const char* device_name, const char* access_key);

    void loop();                          // 主循环调用：保活与断线重连
    bool isConnected();                   // 查询 MQTT 是否已连接
    // paramsJson 为属性片段，形如 "\"temperature\":{\"value\":23.5}"
    bool publishPayload(const char* paramsJson);

private:
    const char* _product_id;
    const char* _device_name;
    const char* _access_key;

    WiFiClient _espClient;
    PubSubClient _mqttClient;

    unsigned long _lastReconnectTime = 0;                 // 上次重连尝试时刻
    static const unsigned long RECONNECT_INTERVAL = 3000; // 重连间隔 3 秒

    bool _reconnect();                    // 连接并订阅下行主题
};

#endif
