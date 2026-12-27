/**
 * PIR.h —— HC-SR501 人体感应与延时关灯控制接口
 */

#ifndef PIR_H
#define PIR_H

#include <Arduino.h>
#include "OLED.h"

void initPIR(int pin);                        // 初始化人体感应输入引脚
bool getPIRStatus();                          // 读取当前是否有人
void pirOLED();                               // 把缓存里的感应状态写到 OLED
void uploadPIRToCloud();                      // 把缓存里的感应状态上报到 OneNET
void setupLightControl(unsigned long delaySeconds);  // 初始化灯光引脚与无人延时关灯时间
void handleLightControl();                    // 主循环调用，实时控制灯开关

#endif
