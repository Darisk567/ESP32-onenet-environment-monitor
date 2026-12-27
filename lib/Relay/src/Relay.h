/**
 * Relay.h —— 报警继电器控制（带迟滞，防止临界点抖动）
 */

#ifndef RELAY_H
#define RELAY_H

#include <Arduino.h>

class Relay {
public:
    explicit Relay(int pin);  // 绑定继电器控制引脚
    void begin();             // 初始化引脚并默认断开
    void RelayControl();      // 主循环调用，每 500ms 按缓存判断一次阈值

private:
    int _relayPin;
    bool _active = false;         // 当前继电器是否吸合
    uint32_t _lastCheck = 0;      // 上次判断时刻，用于节流
};

#endif
