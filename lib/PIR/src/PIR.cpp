/**
 * PIR.cpp —— 人体感应检测、OLED 显示、上云与延时关灯
 *
 * 两条路径分工：
 *   - 显示/上云读 g_sensors.pirDetected（每 2 秒采样的快照）；
 *   - 灯光直接读 PIR 引脚，保证有人经过时立刻亮灯，不受采样周期限制。
 */

#include "PIR.h"
#include "OneNET_MQTT.h"
#include "common.h"
#include "sensor_cache.h"
#include "config.h"

static int pirPin = 0;
static int lightPin = -1;                 // -1 表示尚未初始化灯光控制
static unsigned long delayTimeMs = 0;     // 无人后延时关灯时长
static unsigned long lastActiveTime = 0;  // 最近一次检测到人的时刻
static bool isLightOn = false;            // 当前灯是否点亮

/** 初始化 PIR 输入引脚 */
void initPIR(int pin) {
    pirPin = pin;
    pinMode(pirPin, INPUT);
    Serial.printf("[PIR] 人体红外传感器初始化完成，引脚: %d\n", pirPin);
}

/** 读取 PIR 输出电平：高电平表示检测到人 */
bool getPIRStatus() {
    return digitalRead(pirPin) == HIGH;
}

/** 在 OLED 第 1 行右侧显示 Yes / No，尾部空格用于清掉旧字符 */
void pirOLED() {
    OLED_ShowString(96, 16, g_sensors.pirDetected ? "Yes " : "No  ", OLED_8X16);
}

/** 上报人体感应布尔值到 OneNET；MQTT 离线时跳过 */
void uploadPIRToCloud() {
    if (!onenet.isConnected()) return;
    onenet.publishPayload(g_sensors.pirDetected
                              ? "\"pir\":{\"value\":true}"
                              : "\"pir\":{\"value\":false}");
}

/**
 * 初始化灯光控制：引脚取自 config.h 的 LIGHT_CONTROL_PIN，
 * 初始输出关灯电平（与 LIGHT_ON_LEVEL 相反）
 */
void setupLightControl(unsigned long delaySeconds) {
    lightPin = LIGHT_CONTROL_PIN;
    delayTimeMs = delaySeconds * 1000UL;
    pinMode(lightPin, OUTPUT);
    digitalWrite(lightPin, !LIGHT_ON_LEVEL);
    Serial.printf("[PIR] 灯光控制初始化完成，引脚: %d, 延时: %lu秒\n", lightPin, delaySeconds);
}

/**
 * 实时灯光控制（主循环每轮调用，非阻塞）
 * 有人：刷新 lastActiveTime，灯没开就立即打开；
 * 无人：超过延时时间后关灯
 */
void handleLightControl() {
    if (lightPin == -1) return;

    unsigned long now = millis();
    if (getPIRStatus()) {
        lastActiveTime = now;
        if (!isLightOn) {
            digitalWrite(lightPin, LIGHT_ON_LEVEL);
            isLightOn = true;
            Serial.println("[PIR] 感应到人，灯已打开");
        }
    } else if (isLightOn && (now - lastActiveTime >= delayTimeMs)) {
        digitalWrite(lightPin, !LIGHT_ON_LEVEL);
        isLightOn = false;
        Serial.println("[PIR] 无人活动超时，灯已关闭");
    }
}
