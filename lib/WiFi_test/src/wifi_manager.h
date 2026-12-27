/**
 * wifi_manager.h —— WiFi STA 模式连接管理接口
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>

class WiFiManager {
public:
    WiFiManager(const char* ssid, const char* pass);
    void beginConnect();  // 仅在 setup() 调用一次，开启自动重连
    bool isConnected();   // 查询当前是否已连上 WiFi

private:
    const char* _ssid;
    const char* _pass;
};

#endif
