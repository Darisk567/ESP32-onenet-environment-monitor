/**
 * IRCounter.cpp —— 对射式红外计数、防抖、显示与上报
 *
 * 计数在中断里累加，使用 std::atomic 保证中断与主循环之间的读写安全
 * （volatile 不保证原子性，且新编译器会对 volatile++ 报警告）。
 * 200ms 防抖锁避免物体遮挡边沿抖动导致一次遮挡被计多次。
 */

#include "IRCounter.h"
#include "OLED.h"
#include "OneNET_MQTT.h"
#include "common.h"
#include "sensor_cache.h"
#include <atomic>
#include <stdio.h>

static std::atomic<unsigned long> irCount{0};  // 中断与主循环共享的计数值
static int irPin = 0;
static volatile bool isLocked = false;         // 防抖锁：为真时忽略新的下降沿
static volatile unsigned long lockStartTime = 0;
static const unsigned long LOCK_TIME = 200;    // 防抖锁定最短时间（毫秒）

/**
 * 红外下降沿中断服务函数（IRAM_ATTR 保证放在 RAM 中执行，响应更快）
 * 锁定期间直接返回；否则计数加一并上锁
 */
void IRAM_ATTR irInterruptHandler() {
    if (isLocked) return;
    irCount.fetch_add(1);
    isLocked = true;
    lockStartTime = millis();
}

/** 初始化引脚为内部上拉，并绑定下降沿中断 */
void initIRCounter(int pin) {
    irPin = pin;
    pinMode(irPin, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(irPin), irInterruptHandler, FALLING);
    Serial.printf("[IR] 对射式红外计数器初始化完成，引脚: %d\n", irPin);
}

/**
 * 返回当前累计计数
 * 锁满 200ms 且引脚已恢复高电平（物体离开）时才解锁，
 * 防止遮挡期间信号反复抖动被重复计数
 */
unsigned long getIRCount() {
    if (isLocked && (millis() - lockStartTime >= LOCK_TIME)) {
        if (digitalRead(irPin) == HIGH) {
            isLocked = false;
        }
    }
    return irCount.load();
}

/** 清零计数值 */
void resetIRCount() {
    irCount.store(0);
}

/** 在 OLED 第 0 行右侧显示累计计数值 */
void irOLED() {
    OLED_ClearArea(94, 0, 34, 16);
    char buf[12];
    snprintf(buf, sizeof(buf), "%lu", g_sensors.irCount);
    OLED_ShowString(94, 0, buf, 8);
}

/** 上报累计计数到 OneNET；MQTT 离线时跳过 */
void uploadIRCountToCloud() {
    if (!onenet.isConnected()) return;

    char params[48];
    snprintf(params, sizeof(params), "\"ir_count\":{\"value\":%lu}", g_sensors.irCount);
    onenet.publishPayload(params);
}
