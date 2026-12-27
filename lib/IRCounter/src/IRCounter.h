/**
 * IRCounter.h —— 对射式红外计数器接口
 */

#ifndef IRCOUNTER_H
#define IRCOUNTER_H

#include <Arduino.h>

void initIRCounter(int pin);       // 配置输入引脚并绑定下降沿中断
unsigned long getIRCount();        // 读取累计计数（同时处理防抖解锁）
void resetIRCount();               // 清零计数
void irOLED();                     // 把缓存里的计数值写到 OLED
void uploadIRCountToCloud();       // 把缓存里的计数值上报到 OneNET

#endif
