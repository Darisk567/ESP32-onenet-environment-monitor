/**
 * DHT11.h —— DHT11 温湿度传感器接口
 */

#ifndef DHT11_H
#define DHT11_H

#include <Arduino.h>
#include <DHT.h>

void initDHT11(int pin);       // 初始化 DHT11（只创建一次对象）
void dht11OLED();              // 把缓存里的温湿度写到 OLED 对应区域
void uploadDHT11ToCloud();     // 把缓存里的温湿度上报到 OneNET
DHT* getDHTSensor();           // 返回 DHT 对象，供主循环统一采样调用

#endif
