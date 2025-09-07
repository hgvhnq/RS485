#ifndef __All_module_H
#define	__All_module_H

#include "led.h"//光照（之后加上照明）
#include "LDR.h"//光敏
#include "TS.h"//土壤湿度
#include "ds18b20.h"//土壤温度
#include "CO2.h"	//二氧化碳浓度
#include "bump.h"//水泵
#include "dht11.h"//空气温湿度
#include "fan.h"//风扇
#include "usart.h"



void Sensor_Init(void);
void SensorData(void);
void PrintSensorData_temp(void);
void printSensorData(void);

#endif
