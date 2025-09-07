#ifndef __DEMO_H
#define __DEMO_H	 

#include "sys.h"


#define READ	0x03
#define WRITE	0X06
#define WRITE_MULTI 0x10



extern u8 auto_slave;

//extern uint16_t light_high;
//extern uint16_t light_low;

//extern uint16_t soilHumi_high;
//extern uint16_t soilHumi_low;


//extern uint16_t co2_high;
//extern uint16_t co2_low;

//extern float airTemp_high;
//extern float airTemp_low;

//extern uint16_t airHumi_high;
//extern uint16_t airHumi_low;


void TestOpr(void);
void read_work(void);

static int auto_issue_one_cmd_slave1(u16 *R);
static int auto_issue_one_cmd_slave2(u16 *R);
void RS485_Scheduler_Task(void);

//手动模式时，在接收云端指令或按键事件里调用：
//RS485_ManualCmd(0x01, REG_LED, CMD_ON);（示例）
uint8_t RS485_ManualCmd(uint8_t slave_addr, uint16_t reg, uint16_t val);
		 				    
#endif
