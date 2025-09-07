#ifndef _ONENET_H_
#define _ONENET_H_
#include "stm32f10x.h"



extern volatile int8_t led1_pending;
extern volatile int8_t led2_pending;
extern volatile int8_t bump1_pending;
extern volatile int8_t bump2_pending;
extern volatile int8_t fan1_pending;
extern volatile int8_t fan2_pending;


// —— 投递API：仅设置闩锁，由调度器在 WRITE_* 阶段真正发帧 ——
void RS485_PostLedCmd (uint8_t slave, uint8_t on);
void RS485_PostBumpCmd(uint8_t slave, uint8_t on);
void RS485_PostFanCmd (uint8_t slave, uint8_t on);


//_Bool Led_Status(void);
_Bool OneNet_DevLink(void);

void ParseSensorData(uint16_t *buf);//解码数据

void OneNet_SendData_slave1(void);
void OneNet_SendData_slave2(void);
void OneNet_SendData_limit(void);


void OneNet_RevPro(unsigned char *cmd);
void OneNET_Subscribe(void);
uint8_t onenet_state(void);
#endif
