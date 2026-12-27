/**
 * MQ2.h —— MQ2 烟雾传感器接口
 */

#ifndef MQ2_H
#define MQ2_H

#include <Arduino.h>

void initMQ2(int pin);      // 初始化 ADC 引脚
int getSmokePercent();      // 读取并换算烟雾浓度百分比（0~100）
void mq2OLED();             // 把缓存里的烟雾浓度写到 OLED
void uploadMQ2ToCloud();    // 把缓存里的烟雾浓度上报到 OneNET

#endif
